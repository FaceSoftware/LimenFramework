// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Scalability.h"
#include "BlueprintUtils.generated.h"


UENUM()
enum class EDynamicParameterType : uint8
{
	Float,
	Int,
	String,
};

/**
 * 
 */
USTRUCT(BlueprintType)
struct LIMENCORE_API FLimenDynamicParameter
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FName Id;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText DisplayName;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	EDynamicParameterType Type = EDynamicParameterType::String;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FString DefaultValue;
};


UENUM()
enum class EBPQualityLevel : uint8
{
	Low			= 0,
	Medium		= 1,
	High		= 2,
	Epic		= 3,
	Cinematic	= 4,
};


USTRUCT(DisplayName="Quality Levels")
struct FBPQualityLevels
{
	GENERATED_BODY()
	
	FBPQualityLevels() : ResolutionQuality(0.f), ViewDistanceQuality(0), AntiAliasingQuality(0), ShadowQuality(0),
	                     GlobalIlluminationQuality(0),
	                     ReflectionQuality(0),
	                     PostProcessQuality(0),
	                     TextureQuality(0),
	                     EffectsQuality(0),
	                     FoliageQuality(0),
	                     ShadingQuality(0), LandscapeQuality(0)
	{
	}

	UPROPERTY(EditAnywhere)
	float ResolutionQuality;
	UPROPERTY(EditAnywhere)
	int32 ViewDistanceQuality;
	UPROPERTY(EditAnywhere)
	int32 AntiAliasingQuality;
	UPROPERTY(EditAnywhere)
	int32 ShadowQuality;
	UPROPERTY(EditAnywhere)
	int32 GlobalIlluminationQuality;
	UPROPERTY(EditAnywhere)
	int32 ReflectionQuality;
	UPROPERTY(EditAnywhere)
	int32 PostProcessQuality;
	UPROPERTY(EditAnywhere)
	int32 TextureQuality;
	UPROPERTY(EditAnywhere)
	int32 EffectsQuality;
	UPROPERTY(EditAnywhere)
	int32 FoliageQuality;
	UPROPERTY(EditAnywhere)
	int32 ShadingQuality;
	UPROPERTY(EditAnywhere)
	int32 LandscapeQuality;

	static FBPQualityLevels MakeFromQualityLevel(const EBPQualityLevel Level)
	{
		Scalability::FQualityLevels Quality;
		Quality.SetFromSingleQualityLevel(static_cast<int32>(Level));
		return FromRawStruct(Quality);
	}
	Scalability::FQualityLevels ToRawStruct() const
	{
		Scalability::FQualityLevels Out;
		Out.ResolutionQuality			= ResolutionQuality;
		Out.ViewDistanceQuality			= ViewDistanceQuality;
		Out.AntiAliasingQuality			= AntiAliasingQuality;
		Out.ShadowQuality				= ShadowQuality;
		Out.GlobalIlluminationQuality	= GlobalIlluminationQuality;
		Out.ReflectionQuality			= ReflectionQuality;
		Out.PostProcessQuality			= PostProcessQuality;
		Out.TextureQuality				= TextureQuality;
		Out.EffectsQuality				= EffectsQuality;
		Out.FoliageQuality				= FoliageQuality;
		Out.ShadingQuality				= ShadingQuality;
		Out.LandscapeQuality			= LandscapeQuality;
		return Out;
	}
	static FBPQualityLevels FromRawStruct(const Scalability::FQualityLevels& RawStruct)
	{
		FBPQualityLevels Out;
		Out.ResolutionQuality			= RawStruct.ResolutionQuality;
		Out.ViewDistanceQuality			= RawStruct.ViewDistanceQuality;
		Out.AntiAliasingQuality			= RawStruct.AntiAliasingQuality;
		Out.ShadowQuality				= RawStruct.ShadowQuality;
		Out.GlobalIlluminationQuality	= RawStruct.GlobalIlluminationQuality;
		Out.ReflectionQuality			= RawStruct.ReflectionQuality;
		Out.PostProcessQuality			= RawStruct.PostProcessQuality;
		Out.TextureQuality				= RawStruct.TextureQuality;
		Out.EffectsQuality				= RawStruct.EffectsQuality;
		Out.FoliageQuality				= RawStruct.FoliageQuality;
		Out.ShadingQuality				= RawStruct.ShadingQuality;
		Out.LandscapeQuality			= RawStruct.LandscapeQuality;
		return Out;
	}
};


UENUM(DisplayName="EMaterialParameterType", BlueprintType)
enum class ELimenMaterialParameterType : uint8
{
	Invalid UMETA(Hidden),
	Scalar,
	Vector,
	Texture
};

USTRUCT(DisplayName="FMaterialParameter", BlueprintType)
struct LIMENCORE_API FLimenMaterialParameter
{
	GENERATED_BODY()
	
	template <typename T>
	struct TAlwaysFalse : std::false_type {};
	
	FLimenMaterialParameter() : Name(NAME_None), Type(ELimenMaterialParameterType::Scalar), Scalar(0.f),
	                                     Vector(FLinearColor::Transparent), Texture(nullptr)
	{
	}
	explicit FLimenMaterialParameter(const FName& InName,
	                                 const ELimenMaterialParameterType InType = ELimenMaterialParameterType::Scalar) :
		Name(InName), Type(InType), Scalar(0.f), Vector(FLinearColor::Transparent), Texture(nullptr)
	{
	}
	template<typename T>
	explicit FLimenMaterialParameter(const FName& InName,
	                                 const ELimenMaterialParameterType InType = ELimenMaterialParameterType::Scalar,
	                                 T Value = T(0)) : Name(InName), Type(InType), Scalar(0.f),
	                                                   Vector(FLinearColor::Transparent), Texture(nullptr)
	{
		Set(Value);
	}
	FLimenMaterialParameter(const FLimenMaterialParameter& Other) : Name(Other.Name), Type(Other.Type),
	                                                                         Scalar(Other.Scalar), Vector(Other.Vector),
	                                                                         Texture(Other.Texture.Get())
	{
	}
	template<typename T>
	explicit FLimenMaterialParameter(const FName& InName, const T& Value) : Name(InName), Type(GetParameterType<T>()),
	                                                                        Scalar(0.f),
	                                                                        Vector(FLinearColor::Transparent),
	                                                                        Texture(nullptr)
	{
		Set(Value);
	}
	template<typename T>
	explicit FLimenMaterialParameter(FName&& InName, T Value) : Name(MoveTemp(InName)), Type(GetParameterType<T>()),
	                                                            Scalar(0.f), Vector(FLinearColor::Transparent),
	                                                            Texture(nullptr)
	{
		Set(Value);
	}
	
	bool operator==(const FLimenMaterialParameter& Other) const
	{
		return Name == Other.Name;
	}
	bool operator!=(const FLimenMaterialParameter& Other) const
	{
		return Name != Other.Name;
	}
	
	template<typename T>
	static consteval ELimenMaterialParameterType GetParameterType()
	{
		using DecayedT = std::decay_t<T>;
		
		if constexpr (TIsFloatingPoint<DecayedT>::Value)
		{
			return ELimenMaterialParameterType::Scalar;
		}
		else if constexpr (std::is_same_v<DecayedT, FLinearColor>	||
						   std::is_same_v<DecayedT, FColor>			||
						   std::is_same_v<DecayedT, FVector>		||
						   std::is_same_v<DecayedT, FVector4>		)
		{
			return ELimenMaterialParameterType::Vector;
		}
		else if constexpr (std::is_same_v<DecayedT, UTexture*>)
		{
			return ELimenMaterialParameterType::Texture;
		}
		else
		{
			static_assert(TAlwaysFalse<T>::value, "Unhandled type!");
			return ELimenMaterialParameterType::Invalid;
		}
	}
	
	template<typename T>
	void Set(T Value)
	{
		using DecayedT = std::decay_t<T>;
		
		if constexpr (TIsFloatingPoint<DecayedT>::Value)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Scalar);
			Scalar = Value;
		}
		else if constexpr (std::is_same_v<DecayedT, FLinearColor>)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Vector);
			Vector = Value;
		}
		else if constexpr (std::is_same_v<DecayedT, FColor>)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Vector);

			const FColor& AsColor = Value;
			Vector = FLinearColor(AsColor);
		}
		else if constexpr (std::is_same_v<DecayedT, FVector>)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Vector);
			
			const FVector& AsVector = Value;
			Vector.R = AsVector.X;
			Vector.G = AsVector.Y;
			Vector.B = AsVector.Z;
			Vector.A = 0.f;
		}
		else if constexpr (std::is_same_v<DecayedT, FVector4>)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Vector);
			
			const FVector4& AsVectorFour = Value;
			Vector.R = AsVectorFour.X;
			Vector.G = AsVectorFour.Y;
			Vector.B = AsVectorFour.Z;
			Vector.A = AsVectorFour.W;
		}
		else if constexpr (std::is_same_v<DecayedT, UTexture*>)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Texture);
			
			UTexture*& AsTexture = Value;
			Texture = AsTexture;
		}
		else
		{
			static_assert(TAlwaysFalse<T>::value, "Unhandled type!");
		}
	}
	
	template<typename T>
	FLimenMaterialParameter& operator=(T Value)
	{
		Set(Value);
		return *this;
	}
	FLimenMaterialParameter& operator=(const FLimenMaterialParameter& Other)
	{
		if (&Other != this)
		{
			Name = Other.Name;
			Type = Other.Type;
			Scalar = Other.Scalar;
			Vector = Other.Vector;
			Texture = Other.Texture;
		}
		return *this;
	}
	
	template<typename T>
	T Get() const
	{
		using DecayedT = std::decay_t<T>;
		
		if constexpr (TIsFloatingPoint<DecayedT>::Value)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Scalar);
			return Scalar;
		}
		if constexpr (std::is_same_v<DecayedT, FLinearColor>)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Vector);
			return Vector;
		}
		if constexpr (std::is_same_v<DecayedT, FVector>)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Vector);
			
			FVector AsVector;
			AsVector.X = Vector.R;
			AsVector.Y = Vector.G;
			AsVector.Z = Vector.B;
			return AsVector;
		}
		if constexpr (std::is_same_v<DecayedT, FVector4>)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Vector);
			
			FVector4 AsVectorFour;
			AsVectorFour.X = Vector.R;
			AsVectorFour.Y = Vector.G;
			AsVectorFour.Z = Vector.B;
			AsVectorFour.W = Vector.A;
			return AsVectorFour;
		}
		if constexpr (std::is_same_v<DecayedT, UTexture*>)
		{
			ensureAlways(Type == ELimenMaterialParameterType::Texture);
			return Texture.Get();
		}
		
		static_assert(TAlwaysFalse<T>::value, "Unhandled type!");
		return T();
	}
	void ApplyTo(UMaterialInstanceDynamic* Material) const
	{
		if (!Material) { return; }
		
		switch (Type)
		{
		case ELimenMaterialParameterType::Scalar:
			Material->SetScalarParameterValue(Name, Scalar);
			break;
			
		case ELimenMaterialParameterType::Vector:
			Material->SetVectorParameterValue(Name, Vector);
			break;
			
		case ELimenMaterialParameterType::Texture:
			Material->SetTextureParameterValue(Name, Texture);
			break;
		
		default:
			checkNoEntry()
			break;
		}
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ELimenMaterialParameterType Type;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(EditConditionHides, EditCondition="Type == ELimenMaterialParameterType::Scalar"))
	float Scalar;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(EditConditionHides, EditCondition="Type == ELimenMaterialParameterType::Vector"))
	FLinearColor Vector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(EditConditionHides, EditCondition="Type == ELimenMaterialParameterType::Texture"))
	TObjectPtr<UTexture> Texture;
};
FORCEINLINE uint32 GetTypeHash(const FLimenMaterialParameter& Value)
{
	return GetTypeHash(Value.Name);
}

UCLASS()
class ULimenMaterialParameterHelper : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Limen Material Parameter")
	static FLimenMaterialParameter& SetValueAsScalar(FLimenMaterialParameter& InParameter, float Value);
	UFUNCTION(BlueprintCallable, Category="Limen Material Parameter")
	static FLimenMaterialParameter& SetValueAsVector(FLimenMaterialParameter& InParameter, FLinearColor Value);
	UFUNCTION(BlueprintCallable, Category="Limen Material Parameter")
	static FLimenMaterialParameter& SetValueAsTexture(FLimenMaterialParameter& InParameter, UTexture* Value);
};

USTRUCT(DisplayName="FMaterialParameterList", BlueprintType)
struct LIMENCORE_API FLimenMaterialParameterList
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere)
	TSet<FLimenMaterialParameter> Parameters;
	
	FLimenMaterialParameterList()
	{
	}
	FLimenMaterialParameterList(const FLimenMaterialParameterList& Other)
	{
		Parameters = Other.Parameters;
	}
	FLimenMaterialParameterList(FLimenMaterialParameterList&& Other)
	{
		Parameters = MoveTemp(Other.Parameters);
	}
	
	explicit FLimenMaterialParameterList(const FLimenMaterialParameter& Parameter)
	{
		Parameters.Add(Parameter);
	}
	explicit FLimenMaterialParameterList(FLimenMaterialParameter&& Parameter)
	{
		Parameters.Add(MoveTemp(Parameter));
	}
	
	FLimenMaterialParameterList& operator=(const FLimenMaterialParameterList& Other)
	{
		Parameters = Other.Parameters;
		return *this;
	}
	
	FLimenMaterialParameterList& operator+=(const FLimenMaterialParameter& Parameter)
	{
		Parameters.Add(Parameter);
		return *this;
	}
	FLimenMaterialParameterList& operator+=(FLimenMaterialParameter&& Parameter)
	{
		Parameters.Add(MoveTemp(Parameter));
		return *this;
	}
	
	FLimenMaterialParameterList& operator-=(const FLimenMaterialParameter& Parameter)
	{
		Parameters.Remove(Parameter);
		return *this;
	}
	
	FLimenMaterialParameterList& operator<<(const FLimenMaterialParameter& Parameter)
	{
		Parameters.Add(Parameter);
		return *this;
	}
	FLimenMaterialParameterList& operator<<(FLimenMaterialParameter&& Parameter)
	{
		Parameters.Add(MoveTemp(Parameter));
		return *this;
	}
	
	void ApplyTo(UMaterialInstanceDynamic* Material) const
	{
		if (!Material) { return; }
		for (const FLimenMaterialParameter& Param : Parameters)
		{
			Param.ApplyTo(Material);
		}
	}
};
