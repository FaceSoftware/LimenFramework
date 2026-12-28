#if WITH_DEV_AUTOMATION_TESTS

#include "BackendBridges/LimenJsonBackendBridge.h"

#include "Dom/JsonObject.h"
#include "HAL/PlatformTime.h"
#include "IPAddress.h"
#include "Misc/AES.h"
#include "Misc/AutomationTest.h"
#include "Misc/Base64.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "UObject/StrongObjectPtr.h"

namespace LimenBackendHttpTests
{
class FLoopbackServer
{
public:
	~FLoopbackServer()
	{
		Close(Client);
		Close(Listener);
	}

	bool Start()
	{
		Subsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
		if (!Subsystem) return false;
		Listener = Subsystem->CreateSocket(NAME_Stream, TEXT("Limen backend loopback test"), FNetworkProtocolTypes::IPv4);
		if (!Listener) return false;
		TSharedRef<FInternetAddr> Address = Subsystem->CreateInternetAddr();
		bool bValid = false;
		Address->SetIp(TEXT("127.0.0.1"), bValid);
		Address->SetPort(0);
		if (!bValid || !Listener->SetNonBlocking(true) || !Listener->Bind(*Address) || !Listener->Listen(64)) return false;
		Listener->GetAddress(*Address);
		Port = Address->GetPort();
		return Port > 0;
	}

	void ResetConnection()
	{
		Close(Client);
		Received.Reset();
		Response.Reset();
		Sent = 0;
		bComplete = false;
		Headers.Empty();
		Body.Empty();
	}

	bool Tick()
	{
		if (!Client && bComplete) { return true; }
		if (!Client)
		{
			bool bPending = false;
			if (!Listener->HasPendingConnection(bPending)) return false;
			if (bPending)
			{
				Client = Listener->Accept(TEXT("Limen backend test client"));
				if (!Client || !Client->SetNonBlocking(true)) return false;
			}
		}
		if (!Client) return true;
		uint32 Available = 0;
		while (!bComplete && Client->HasPendingData(Available) && Available > 0)
		{
			uint8 Buffer[4096];
			int32 Read = 0;
			if (!Client->Recv(Buffer, FMath::Min<int32>(Available, sizeof(Buffer)), Read) || Read <= 0) return false;
			Received.Append(Buffer, Read);
			if (Received.Num() > 65536) return false;
			const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Received.GetData()), Received.Num());
			const FString Request(Text.Length(), Text.Get());
			const int32 HeaderEnd = Request.Find(TEXT("\r\n\r\n"));
			if (HeaderEnd == INDEX_NONE) continue;
			Headers = Request.Left(HeaderEnd);
			int32 ContentLength = 0;
			TArray<FString> Lines;
			Headers.ParseIntoArrayLines(Lines);
			for (const FString& Line : Lines)
			{
				if (Line.StartsWith(TEXT("Content-Length:"), ESearchCase::IgnoreCase))
				{
					ContentLength = FCString::Atoi(*Line.Mid(15).TrimStartAndEnd());
				}
			}
			const FTCHARToUTF8 HeaderBytes(*Request.Left(HeaderEnd + 4));
			if (ContentLength < 0 || ContentLength > 65536) return false;
			if (Received.Num() >= HeaderBytes.Length() + ContentLength)
			{
				const FUTF8ToTCHAR BodyText(reinterpret_cast<const ANSICHAR*>(Received.GetData() + HeaderBytes.Length()), ContentLength);
				Body = FString(BodyText.Length(), BodyText.Get());
				bComplete = true;
			}
		}
		if (Sent < Response.Num())
		{
			int32 Written = 0;
			if (Client->Send(Response.GetData() + Sent, Response.Num() - Sent, Written)) Sent += Written;
			else if (Subsystem->GetLastErrorCode() != SE_EWOULDBLOCK) return false;
			if (Sent == Response.Num()) Close(Client);
		}
		return true;
	}

	void Reply(int32 Code, const FString& Text)
	{
		const FTCHARToUTF8 Payload(*Text);
		const FString Header = FString::Printf(TEXT("HTTP/1.1 %d Test\r\nContent-Type: application/json; charset=utf-8\r\nContent-Length: %d\r\nConnection: close\r\n\r\n"), Code, Payload.Length());
		const FTCHARToUTF8 HeaderBytes(*Header);
		Response.Append(reinterpret_cast<const uint8*>(HeaderBytes.Get()), HeaderBytes.Length());
		Response.Append(reinterpret_cast<const uint8*>(Payload.Get()), Payload.Length());
	}

	void DropConnection() { Close(Client); }

	int32 Port = 0;
	bool bComplete = false;
	FString Headers;
	FString Body;

private:
	void Close(FSocket*& Socket)
	{
		if (!Socket) return;
		Socket->Close();
		Subsystem->DestroySocket(Socket);
		Socket = nullptr;
	}

	ISocketSubsystem* Subsystem = nullptr;
	FSocket* Listener = nullptr;
	FSocket* Client = nullptr;
	TArray<uint8> Received;
	TArray<uint8> Response;
	int32 Sent = 0;
};

struct FCallbackState
{
	int32 Calls = 0;
	int32 Code = -1;
	FString Body;
};

class FExerciseHttp : public IAutomationLatentCommand
{
public:
	explicit FExerciseHttp(FAutomationTestBase* InTest) : Test(InTest), Bridge(NewObject<ULimenJsonBackendBridge>()) {}

	virtual ~FExerciseHttp() override
	{
		if (Bridge.IsValid() && !Bridge->HasAnyFlags(RF_BeginDestroyed)) Bridge->ConditionalBeginDestroy();
	}

	virtual bool Update() override
	{
		const double Now = FPlatformTime::Seconds();
		if (!bStarted)
		{
			if (!Test->TestTrue(TEXT("Bind an ephemeral TCP port on IPv4 loopback only"), Server.Start())) return true;
			bStarted = true;
			StartCase(Now);
		}
		if (!Server.Tick())
		{
			Test->AddError(TEXT("Loopback socket operation failed"));
			return true;
		}
		if (Server.bComplete && !bRequestChecked)
		{
			CheckRequest();
			bRequestChecked = true;
			if (Case == 4) Server.DropConnection();
			else if (Case == 7)
			{
				Test->TestTrue(TEXT("In-flight request retains its client delegate"), CallbackLifetime.IsValid());
				Server.Reply(200, TEXT("{\"late\":true}"));
				if (!Server.Tick()) Test->AddError(TEXT("Could not send the late response before teardown"));
				Bridge->ConditionalBeginDestroy();
				Test->TestFalse(TEXT("Teardown immediately releases the retained client delegate"), CallbackLifetime.IsValid());
				Server.DropConnection();
				TeardownTime = Now;
			}
			else if (Case < 4) Server.Reply(Case == 1 ? 418 : 200, ResponseBody);
		}
		if (Case == 7 && TeardownTime > 0 && Now - TeardownTime > 0.75)
		{
			CheckPreviousCallbacks();
			Test->TestEqual(TEXT("Destroyed bridge never invokes the late callback"), State->Calls, 0);
			Test->TestFalse(TEXT("A bridge being destroyed rejects new requests"), Bridge->SendRequest(
				ILimenBackendInterface::EHttpVerb::GET, TEXT("/after-destroy"), nullptr, {}));
			return true;
		}
		if (Case != 7 && State->Calls > 0)
		{
			Test->TestTrue(TEXT("Server received the complete request before completion"), bRequestChecked);
			Test->TestEqual(TEXT("Exactly one completion per request"), State->Calls, 1);
			Test->TestFalse(TEXT("Completion releases the retained client delegate"), CallbackLifetime.IsValid());
			Test->TestEqual(TEXT("HTTP status or transport failure is forwarded"), State->Code, Case >= 4 ? 0 : (Case == 1 ? 418 : 200));
			Test->TestEqual(TEXT("Response body is forwarded verbatim"), State->Body,
				Case >= 4 ? FString(TEXT("{\"error\": \"Network failure\"}")) : ResponseBody);
			if (Case == 5 || Case == 6)
			{
				Test->TestTrue(TEXT("Timeout occurred after the configured wait"), Now - CaseStart >= 0.2);
				Test->TestTrue(TEXT("Timeout does not fall back to the ten-second default"), Now - CaseStart < 8.0);
			}
			PreviousStates.Add(State);
			CheckPreviousCallbacks();
			++Case;
			StartCase(Now);
		}
		if (Now - CaseStart > 12.0)
		{
			Test->AddError(FString::Printf(TEXT("Loopback case %d exceeded its 12-second watchdog"), Case));
			return true;
		}
		return false;
	}

private:
	void StartCase(double Now)
	{
		Server.ResetConnection();
		State = MakeShared<FCallbackState>();
		CaseStart = Now;
		bRequestChecked = false;
		if (Case == 4)
		{
			// Only the deliberate empty reply may emit this libcurl diagnostic sequence.
			const FString ExpectedWarnings[] = {
				TEXT("[0-9A-Fa-f]+: request failed, libcurl error: 52 \\(Server returned nothing \\(no headers, no data\\)\\)$"),
				TEXT("[0-9A-Fa-f]+: libcurl info message cache 0 \\(Hostname 127\\.0\\.0\\.1 was found in DNS cache\\)$"),
				FString::Printf(TEXT("[0-9A-Fa-f]+: libcurl info message cache 1 \\(  Trying 127\\.0\\.0\\.1:%d\\.\\.\\.\\)$"), Server.Port),
				FString::Printf(TEXT("[0-9A-Fa-f]+: libcurl info message cache 2 \\(Connected to 127\\.0\\.0\\.1 \\(127\\.0\\.0\\.1\\) port %d\\)$"), Server.Port),
				TEXT("[0-9A-Fa-f]+: libcurl info message cache 3 \\(using HTTP/1\\.x\\)$"),
				TEXT("[0-9A-Fa-f]+: libcurl info message cache 4 \\(Request completely sent off\\)$"),
				TEXT("[0-9A-Fa-f]+: libcurl info message cache 5 \\(Empty reply from server\\)$"),
				TEXT("[0-9A-Fa-f]+: libcurl info message cache 6 \\(shutting down connection #[0-9]+\\)$"),
				FString::Printf(TEXT("[0-9A-Fa-f]+ GET http://127\\.0\\.0\\.1:%d/loopback\\?value=1 completed with reason 'Other' after [0-9]+\\.[0-9]+s$"), Server.Port)
			};
			for (const FString& Warning : ExpectedWarnings)
			{
				Test->AddExpectedMessage(Warning, ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
			}
		}
		if (Case == 5)
		{
			Test->AddExpectedMessage(FString::Printf(TEXT("HTTP request timed out after 0\\.30 seconds URL=http://127\\.0\\.0\\.1:%d/loopback\\?value=1$"), Server.Port),
				ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
		}
		FBackendConfig Config;
		Config.TargetPort = Server.Port;
		Config.MaxPendingRequestsAllowed = 1;
		Config.DefaultRequestTimeout = Case == 5 ? 0.3f : 10.f;
		Bridge->InitializeBackend(Config);
		Bridge->SetGlobalHeader(TEXT("X-Limen-Test"), TEXT("old"));
		Bridge->SetGlobalHeader(TEXT("X-Limen-Test"), TEXT("loopback"));
		Bridge->SetGlobalHeader(TEXT("X-Limen-Removed"), TEXT("remove-me"));
		Bridge->SetGlobalHeader(TEXT("X-Limen-Removed"), TEXT(""));
		if (Case == 3) Bridge->ClearGlobalHeaders();
		if (Case == 5) Bridge->SetRequestTimeout(0.3f);
		ILimenBackendInterface::FOnBackendResponse Callback;
		TSharedPtr<int32> Lifetime = MakeShared<int32>(0);
		CallbackLifetime = Lifetime;
		Callback.BindLambda([CapturedState = State, Lifetime](int32 Code, const FString& Body)
		{
			++CapturedState->Calls;
			CapturedState->Code = Code;
			CapturedState->Body = Body;
		});
		TSharedPtr<FJsonObject> Payload;
		if (Case == 0)
		{
			Payload = MakeShared<FJsonObject>();
			Payload->SetStringField(TEXT("message"), TEXT("loopback \u00e9 \u4e16\u754c"));
		}
		const auto Verb = Case == 0 ? ILimenBackendInterface::EHttpVerb::POST :
			(Case == 2 ? ILimenBackendInterface::EHttpVerb::PUT :
			(Case == 3 ? ILimenBackendInterface::EHttpVerb::DEL : ILimenBackendInterface::EHttpVerb::GET));
		Test->TestTrue(TEXT("Request starts, including after previous completion restored capacity"),
			Bridge->SendRequest(Verb, TEXT("/loopback?value=1"), Payload, Callback, Case == 6 ? 0.3f : 0.f));
		Test->TestFalse(TEXT("In-flight request enforces the one-request capacity"),
			Bridge->SendRequest(Verb, TEXT("/must-not-start"), nullptr, Callback));
	}

	void CheckRequest()
	{
		const TCHAR* Verb = Case == 0 ? TEXT("POST") : (Case == 2 ? TEXT("PUT") : (Case == 3 ? TEXT("DELETE") : TEXT("GET")));
		Test->TestTrue(TEXT("Wire verb, endpoint and query match"),
			Server.Headers.StartsWith(FString::Printf(TEXT("%s /loopback?value=1 HTTP/1.1"), Verb)));
		Test->TestEqual(TEXT("Header replacement and clearing reach the wire"),
			Server.Headers.Contains(TEXT("X-Limen-Test: loopback"), ESearchCase::IgnoreCase), Case != 3);
		Test->TestFalse(TEXT("Removed header is absent on the wire"), Server.Headers.Contains(TEXT("X-Limen-Removed"), ESearchCase::IgnoreCase));
		if (Case == 0)
		{
			Test->TestTrue(TEXT("Default JSON content type is sent"), Server.Headers.Contains(TEXT("Content-Type: application/json"), ESearchCase::IgnoreCase));
			TSharedPtr<FJsonObject> Json;
			const bool bParsed = FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Server.Body), Json) && Json.IsValid();
			Test->TestTrue(TEXT("Empty encryption key sends plain JSON"), bParsed);
			FString Message;
			Test->TestTrue(TEXT("UTF-8 request payload survives the real HTTP transport"),
				bParsed && Json->TryGetStringField(TEXT("message"), Message) && Message == TEXT("loopback \u00e9 \u4e16\u754c"));
		}
		else Test->TestTrue(TEXT("Null payload sends no body"), Server.Body.IsEmpty());
	}

	void CheckPreviousCallbacks()
	{
		for (const auto& Previous : PreviousStates)
		{
			Test->TestEqual(TEXT("Completed callbacks are not repeated by later HTTP ticks"), Previous->Calls, 1);
		}
	}

	FAutomationTestBase* Test;
	TStrongObjectPtr<ULimenJsonBackendBridge> Bridge;
	FLoopbackServer Server;
	TSharedPtr<FCallbackState> State;
	TArray<TSharedPtr<FCallbackState>> PreviousStates;
	TWeakPtr<int32> CallbackLifetime;
	const FString ResponseBody = TEXT("{\"message\":\"response \u00e9 \u4e16\u754c\"}");
	int32 Case = 0;
	double CaseStart = 0;
	double TeardownTime = 0;
	bool bStarted = false;
	bool bRequestChecked = false;
};
}

/** @brief Exercises HTTP requests against a local loopback server. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBackendRealHttpTest,
	"Limen.Online.Backend.RealHttpLoopback",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenBackendRealHttpTest::RunTest(const FString& Parameters)
{
	AddExpectedError(TEXT("Network connection failed or timed out."), EAutomationExpectedErrorFlags::Contains, 3);
	ADD_LATENT_AUTOMATION_COMMAND(LimenBackendHttpTests::FExerciseHttp(this));
	return true;
}

namespace LimenBackendHttpTests
{
class FHttpPerformanceCommand : public IAutomationLatentCommand
{
public:
	explicit FHttpPerformanceCommand(FAutomationTestBase* InTest) : Test(InTest) {}
	virtual ~FHttpPerformanceCommand() override { if (Bridge.IsValid()) { Bridge->ConditionalBeginDestroy(); } }
	virtual bool Update() override
	{
		const double Now = FPlatformTime::Seconds();
		if (!bStarted)
		{
			if (!Test->TestTrue(TEXT("Performance fixture binds only ephemeral loopback"), Server.Start())) { return true; }
			bStarted = true;
			StartRound(Now);
		}
		if (Now - RoundStart > 30) { Test->AddError(TEXT("HTTP performance fixture watchdog expired")); return true; }
		if (!Server.Tick()) { Test->AddError(TEXT("HTTP performance loopback socket failed")); return true; }
		if (Server.bComplete && Serving == INDEX_NONE)
		{
			const int32 Position = Server.Headers.Find(TEXT("id="));
			Serving = Position == INDEX_NONE ? INDEX_NONE : FCString::Atoi(*Server.Headers.Mid(Position + 3));
			if (Serving < 0 || Serving >= Submitted)
			{
				Test->AddError(TEXT("Unexpected assessment request identity")); return true;
			}
			SubmitToWire.Add((Now - SubmitTimes[Serving]) * 1000);
			TSharedPtr<FJsonObject> Json;
			FString Text;
			Test->TestTrue(TEXT("Growing payload survives real HTTP transport"),
				FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Server.Body), Json) && Json.IsValid() &&
				Json->TryGetStringField(TEXT("message"), Text) && Text == PayloadText);
			Server.Reply(200, TEXT("{\"ok\":true}"));
		}
		if (Serving != INDEX_NONE && States[Serving]->Calls > 0)
		{
			Test->TestEqual(TEXT("Completed response code"), States[Serving]->Code, 200);
			Test->TestEqual(TEXT("Completed response body"), States[Serving]->Body, FString(TEXT("{\"ok\":true}")));
			Test->TestFalse(TEXT("HTTP completion releases callback captures"), Lifetimes[Serving].IsValid());
			Server.ResetConnection();
			Serving = INDEX_NONE;
		}
		while (Submitted < 12 && Submitted - Completed < Window())
		{
			const int32 Index = Submitted++;
			States.Add(MakeShared<FCallbackState>());
			SubmitTimes.Add(FPlatformTime::Seconds());
			TSharedPtr<int32> Lifetime = MakeShared<int32>(Index);
			Lifetimes.Add(Lifetime);
			ILimenBackendInterface::FOnBackendResponse Callback;
			Callback.BindLambda([this, Index, State = States[Index], Lifetime](int32 Code, const FString& Body)
			{
				++State->Calls;
				State->Code = Code;
				State->Body = Body;
				++Completed;
				EndToEnd.Add((FPlatformTime::Seconds() - SubmitTimes[Index]) * 1000);
			});
			if (!Test->TestTrue(TEXT("HTTP request starts within configured capacity"), Bridge->SendRequest(
				ILimenBackendInterface::EHttpVerb::POST, FString::Printf(TEXT("/assessment?id=%d"), Index), Payload, Callback))) { return true; }
		}
		if (Submitted - Completed == Window())
		{
			Test->TestFalse(TEXT("Saturated bridge rejects overflow without queue growth"), Bridge->SendRequest(
				ILimenBackendInterface::EHttpVerb::GET, TEXT("/overflow-must-not-start"), nullptr, {}));
		}
		if (Completed < 12 || Serving != INDEX_NONE) { return false; }
		for (const auto& State : States) { Test->TestEqual(TEXT("Exactly one completion per request"), State->Calls, 1); }
		for (const auto& Weak : Lifetimes) { Test->TestFalse(TEXT("No callback capture retained after batch"), Weak.IsValid()); }
		SubmitToWire.Sort();
		EndToEnd.Sort();
		double Sum = 0;
		for (double Value : SubmitToWire) { Sum += Value; }
		Test->AddInfo(FString::Printf(TEXT("HTTP payload_chars=%d concurrency=%d requests=12 requests_s=%.3f submit_to_complete_wire_mean_ms=%.3f submit_to_complete_wire_p95_ms=%.3f end_to_end_p95_ms=%.3f"),
			PayloadText.Len(), Window(), 12 / FMath::Max(Now - RoundStart, 1.e-9), Sum / 12,
			SubmitToWire[FMath::CeilToInt(0.95 * SubmitToWire.Num()) - 1], EndToEnd[FMath::CeilToInt(0.95 * EndToEnd.Num()) - 1]));
		Bridge->ConditionalBeginDestroy();
		Bridge.Reset();
		if (++Round == 9) { return true; }
		StartRound(Now);
		return false;
	}
private:
	int32 Window() const { return 1 << (Round % 3); }
	void StartRound(double Now)
	{
		const int32 Sizes[] = {64, 1024, 16384};
		PayloadText = FString::ChrN(Sizes[Round / 3], TCHAR('x'));
		Payload = MakeShared<FJsonObject>();
		Payload->SetStringField(TEXT("message"), PayloadText);
		Bridge.Reset(NewObject<ULimenJsonBackendBridge>());
		FBackendConfig Config;
		Config.TargetPort = Server.Port;
		Config.MaxPendingRequestsAllowed = Window();
		Bridge->InitializeBackend(Config);
		States.Reset(); Lifetimes.Reset(); SubmitTimes.Reset(); SubmitToWire.Reset(); EndToEnd.Reset();
		Submitted = Completed = 0;
		Serving = INDEX_NONE;
		RoundStart = Now;
		Server.ResetConnection();
	}
	FAutomationTestBase* Test;
	FLoopbackServer Server;
	TStrongObjectPtr<ULimenJsonBackendBridge> Bridge;
	TSharedPtr<FJsonObject> Payload;
	FString PayloadText;
	TArray<TSharedPtr<FCallbackState>> States;
	TArray<TWeakPtr<int32>> Lifetimes;
	TArray<double> SubmitTimes, SubmitToWire, EndToEnd;
	int32 Round = 0, Submitted = 0, Completed = 0, Serving = INDEX_NONE;
	double RoundStart = 0;
	bool bStarted = false;
};

class FHttpStressCommand : public IAutomationLatentCommand
{
public:
	explicit FHttpStressCommand(FAutomationTestBase* InTest) : Test(InTest) {}
	virtual ~FHttpStressCommand() override
	{
		if (Bridge.IsValid() && !Bridge->HasAnyFlags(RF_BeginDestroyed)) { Bridge->ConditionalBeginDestroy(); }
	}
	virtual bool Update() override
	{
		const double Now = FPlatformTime::Seconds();
		if (!bStarted)
		{
			if (!Test->TestTrue(TEXT("Stress fixture binds ephemeral loopback"), Server.Start())) { return true; }
			bStarted = true;
			StartRound(Now);
		}
		if (Now - RoundStart > 15) { Test->AddError(TEXT("HTTP stress case watchdog expired")); return true; }
		if (!Server.Tick()) { Test->AddError(TEXT("HTTP stress loopback socket failed")); return true; }
		if (Server.bComplete && !bReceived)
		{
			bReceived = true;
			Test->TestTrue(TEXT("Stress request identity reaches wire"), Server.Headers.Contains(FString::Printf(TEXT("/stress?round=%d "), Round)));
			if (Round % 3 == 0) { Server.Reply(200, TEXT("{}")); }
			if (Round % 3 == 2)
			{
				Server.Reply(200, TEXT("{\"late\":true}"));
				Test->TestTrue(TEXT("Late response enters real transport before teardown"), Server.Tick());
				Bridge->ConditionalBeginDestroy();
				Test->TestFalse(TEXT("Cancel/teardown immediately releases delegate captures"), Lifetime.IsValid());
				Test->TestFalse(TEXT("Destroyed bridge rejects requests"), Bridge->SendRequest(ILimenBackendInterface::EHttpVerb::GET, TEXT("/after-destroy"), nullptr, {}));
				SettledAt = Now;
			}
		}
		if (Round % 3 != 2 && State->Calls > 0 && !SettledAt)
		{
			Test->TestEqual(TEXT("Success or configured timeout completes once"), State->Calls, 1);
			Test->TestEqual(TEXT("Timeout is a transport failure, success is HTTP 200"), State->Code, Round % 3 == 1 ? 0 : 200);
			Test->TestFalse(TEXT("Completed request releases its captures"), Lifetime.IsValid());
			FLoopbackServer CapacityServer;
			if (!Test->TestTrue(TEXT("Capacity probe gets a separate ephemeral listener"), CapacityServer.Start())) { return true; }
			Bridge->SetTargetPort(CapacityServer.Port);
			Test->TestTrue(TEXT("Capacity recovers after completion/timeout"), Bridge->SendRequest(
				ILimenBackendInterface::EHttpVerb::GET, TEXT("/capacity-recovered"), nullptr, {}));
			Bridge->ConditionalBeginDestroy();
			SettledAt = Now;
		}
		if (!SettledAt || Now - SettledAt < 0.75) { return false; }
		Test->TestTrue(TEXT("Request reached server before settlement"), bReceived);
		for (const auto& Entry : RetainedStates) { Test->TestEqual(TEXT("No callbacks repeat across subsequent HTTP ticks"), Entry.Key->Calls, Entry.Value); }
		const int32 Expected = Round % 3 == 2 ? 0 : 1;
		Test->TestEqual(TEXT("Late response suppressed after teardown"), State->Calls, Expected);
		RetainedStates.Emplace(State, Expected);
		Retired.Add(Bridge.Get());
		Bridge.Reset();
		if (Round % 4 == 3)
		{
			CollectGarbage(RF_NoFlags);
			for (const auto& Weak : Retired) { Test->TestFalse(TEXT("Torn-down bridge has no retention root"), Weak.IsValid()); }
			Retired.Reset();
		}
		if (++Round == 24)
		{
			Test->AddInfo(TEXT("HTTP stress: 24 rounds; 8 success, 8 configured timeout, 8 cancellation/teardown with late reply; 64 saturation attempts per round; GC every 4 bridges."));
			return true;
		}
		StartRound(Now);
		return false;
	}
private:
	void StartRound(double Now)
	{
		Server.ResetConnection();
		State = MakeShared<FCallbackState>();
		Bridge.Reset(NewObject<ULimenJsonBackendBridge>());
		FBackendConfig Config;
		Config.TargetPort = Server.Port;
		Config.MaxPendingRequestsAllowed = 1;
		Config.DefaultRequestTimeout = Round % 3 == 1 ? 0.2f : 10.f;
		Bridge->InitializeBackend(Config);
		if (Round % 3 == 1)
		{
			Test->AddExpectedMessage(FString::Printf(TEXT("HTTP request timed out after 0\\.20 seconds URL=http://127\\.0\\.0\\.1:%d/stress\\?round=%d$"), Server.Port, Round),
				ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
		}
		ILimenBackendInterface::FOnBackendResponse Callback;
		TSharedPtr<int32> Capture = MakeShared<int32>(Round);
		Lifetime = Capture;
		Callback.BindLambda([Captured = State, Capture](int32 Code, const FString& Body) { ++Captured->Calls; Captured->Code = Code; Captured->Body = Body; });
		Test->TestTrue(TEXT("Stress request starts"), Bridge->SendRequest(ILimenBackendInterface::EHttpVerb::GET,
			FString::Printf(TEXT("/stress?round=%d"), Round), nullptr, Callback));
		for (int32 Attempt = 0; Attempt < 64; ++Attempt)
		{
			Test->TestFalse(TEXT("Saturation is bounded and rejects without callbacks"), Bridge->SendRequest(
				ILimenBackendInterface::EHttpVerb::GET, TEXT("/must-not-start"), nullptr, Callback));
		}
		RoundStart = Now;
		SettledAt = 0;
		bReceived = false;
	}
	FAutomationTestBase* Test;
	FLoopbackServer Server;
	TStrongObjectPtr<ULimenJsonBackendBridge> Bridge;
	TSharedPtr<FCallbackState> State;
	TWeakPtr<int32> Lifetime;
	TArray<TPair<TSharedPtr<FCallbackState>, int32>> RetainedStates;
	TArray<TWeakObjectPtr<ULimenJsonBackendBridge>> Retired;
	int32 Round = 0;
	double RoundStart = 0, SettledAt = 0;
	bool bStarted = false, bReceived = false;
};
}

/** @brief Measures backend throughput and queued-request latency. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBackendPerformanceTest, "LimenPerformance.Online.Backend.ThroughputAndQueueLatency",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)
bool FLimenBackendPerformanceTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(LimenBackendHttpTests::FHttpPerformanceCommand(this));
	return true;
}

/** @brief Exercises timeout, cancellation, teardown, and capacity stress paths. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBackendStressTest, "LimenStress.Online.Backend.TimeoutCancelTeardownCapacity",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::StressFilter)
bool FLimenBackendStressTest::RunTest(const FString& Parameters)
{
	AddExpectedError(TEXT("Network connection failed or timed out."), EAutomationExpectedErrorFlags::Contains, 8);
	ADD_LATENT_AUTOMATION_COMMAND(LimenBackendHttpTests::FHttpStressCommand(this));
	return true;
}

namespace LimenBackendHttpTests
{
class FEncryptionKeyLengthCommand : public IAutomationLatentCommand
{
public:
	explicit FEncryptionKeyLengthCommand(FAutomationTestBase* InTest) : Test(InTest), Bridge(NewObject<ULimenJsonBackendBridge>()) {}
	virtual ~FEncryptionKeyLengthCommand() override { if (Bridge.IsValid()) { Bridge->ConditionalBeginDestroy(); } }
	virtual bool Update() override
	{
		const double Now = FPlatformTime::Seconds();
		if (!bStarted)
		{
			if (!Test->TestTrue(TEXT("Encryption fixture binds ephemeral loopback"), Server.Start())) { return true; }
			bStarted = true;
			StartCase(Now);
		}
		if (Now - CaseStart > 12.0) { Test->AddError(TEXT("Encryption loopback case watchdog expired")); return true; }
		if (!Server.Tick()) { Test->AddError(TEXT("Encryption loopback socket failed")); return true; }
		if (Server.bComplete && !bReplied)
		{
			bReplied = true;
			CheckCiphertext();
			Server.Reply(200, TEXT("{}"));
		}
		if (State->Calls == 0) { return false; }
		Test->TestEqual(TEXT("Encrypted request completes with HTTP 200"), State->Code, 200);
		if (++Case < CaseCount)
		{
			StartCase(Now);
			return false;
		}
		Test->TestFalse(TEXT("31-character key differs from the 32-character key"),
			Ciphertexts[0].Equals(Ciphertexts[1], ESearchCase::CaseSensitive));
		Test->TestTrue(TEXT("33-character key matches its 32-character prefix"),
			Ciphertexts[2].Equals(Ciphertexts[1], ESearchCase::CaseSensitive));
		Test->TestTrue(TEXT("64-character key matches its 32-character prefix"),
			Ciphertexts[3].Equals(Ciphertexts[1], ESearchCase::CaseSensitive));
		return true;
	}
private:
	FString Key() const
	{
		const int32 Lengths[CaseCount] = {31, 32, 33, 64};
		return FString(TEXT("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ+-")).Left(Lengths[Case]);
	}
	void StartCase(double Now)
	{
		Server.ResetConnection();
		State = MakeShared<FCallbackState>();
		CaseStart = Now;
		bReplied = false;
		FBackendConfig Config;
		Config.TargetPort = Server.Port;
		Config.EncryptionKey = Key();
		Bridge->InitializeBackend(Config);
		ILimenBackendInterface::FOnBackendResponse Callback;
		Callback.BindLambda([Captured = State](int32 Code, const FString&) { ++Captured->Calls; Captured->Code = Code; });
		TSharedPtr<FJsonObject> Payload = MakeShared<FJsonObject>();
		Payload->SetStringField(TEXT("message"), TEXT("encrypted"));
		Test->TestTrue(TEXT("Encrypted request starts"), Bridge->SendRequest(
			ILimenBackendInterface::EHttpVerb::POST, TEXT("/encrypted"), Payload, Callback));
	}
	void CheckCiphertext()
	{
		TSharedPtr<FJsonObject> Wrapper;
		FString Encoded;
		TArray<uint8> Data;
		if (!Test->TestTrue(TEXT("Body is a ciphertext wrapper of whole AES blocks"),
			FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Server.Body), Wrapper) && Wrapper.IsValid() &&
			Wrapper->TryGetStringField(TEXT("ciphertext"), Encoded) && FBase64::Decode(Encoded, Data) &&
			!Data.IsEmpty() && Data.Num() % 16 == 0))
		{
			return;
		}
		Ciphertexts[Case] = Encoded;

		const FString EffectiveKey = Key().Left(32);
		FAES::FAESKey AesKey;
		FMemory::Memcpy(AesKey.Key, TCHAR_TO_ANSI(*EffectiveKey), EffectiveKey.Len());
		FAES::DecryptData(Data.GetData(), Data.Num(), AesKey);
		Data.Add(0);
		const FString PlainText = UTF8_TO_TCHAR(reinterpret_cast<const ANSICHAR*>(Data.GetData()));
		TSharedPtr<FJsonObject> Plain;
		FString Message;
		Test->TestTrue(TEXT("Ciphertext decrypts with the zero-padded 32-byte key"),
			FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(PlainText), Plain) && Plain.IsValid() &&
			Plain->TryGetStringField(TEXT("message"), Message) && Message == TEXT("encrypted"));
	}

	static constexpr int32 CaseCount = 4;
	FAutomationTestBase* Test;
	TStrongObjectPtr<ULimenJsonBackendBridge> Bridge;
	FLoopbackServer Server;
	TSharedPtr<FCallbackState> State;
	FString Ciphertexts[CaseCount];
	int32 Case = 0;
	double CaseStart = 0;
	bool bStarted = false, bReplied = false;
};
}

/** @brief Sends encrypted payloads using keys around the 32-byte AES-256 boundary. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBackendEncryptionKeyLengthTest, "Limen.Online.Backend.EncryptionKeyLength",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FLimenBackendEncryptionKeyLengthTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(LimenBackendHttpTests::FEncryptionKeyLengthCommand(this));
	return true;
}

#endif