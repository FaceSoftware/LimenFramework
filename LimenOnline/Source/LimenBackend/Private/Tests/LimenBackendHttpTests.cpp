#if WITH_DEV_AUTOMATION_TESTS

#include "BackendBridges/LimenJsonBackendBridge.h"

#include "Dom/JsonObject.h"
#include "HAL/PlatformTime.h"
#include "IPAddress.h"
#include "Misc/AutomationTest.h"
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
		if (!bValid || !Listener->SetNonBlocking(true) || !Listener->Bind(*Address) || !Listener->Listen(1)) return false;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBackendRealHttpTest,
	"Limen.Online.Backend.RealHttpLoopback",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenBackendRealHttpTest::RunTest(const FString& Parameters)
{
	AddExpectedError(TEXT("Network connection failed or timed out."), EAutomationExpectedErrorFlags::Contains, 3);
	ADD_LATENT_AUTOMATION_COMMAND(LimenBackendHttpTests::FExerciseHttp(this));
	return true;
}

#endif