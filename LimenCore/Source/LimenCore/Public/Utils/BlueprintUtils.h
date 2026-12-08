// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Scalability.h"
#include "BlueprintUtils.generated.h"


/** @brief Value types supported by dynamic parameters. */
UENUM()
enum class EDynamicParameterType : uint8
{
	/** @brief Floating point value. */
	Float,
	/** @brief Integer value. */
	Int,
	/** @brief Textual value. */
	String,
};

/**
 * @brief Describes a single dynamic parameter exposed to users (e.g. in settings UI).
 */
USTRUCT(BlueprintType)
struct LIMENCORE_API FLimenDynamicParameter
{
	GENERATED_BODY()

	/** @brief Unique identifier of the parameter. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FName Id;
	/** @brief Human-readable name shown to users. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText DisplayName;
	/** @brief Value type of the parameter. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	EDynamicParameterType Type = EDynamicParameterType::String;
	/** @brief Default value stored as a string. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FString DefaultValue;
};


/** @brief Scalability quality presets mirroring the engine's quality levels. */
UENUM()
enum class EBPQualityLevel : uint8
{
	/** @brief Lowest quality preset. */
	Low			= 0,
	/** @brief Medium quality preset. */
	Medium		= 1,
	/** @brief High quality preset. */
	High		= 2,
	/** @brief Epic quality preset. */
	Epic		= 3,
	/** @brief Highest quality preset. */
	Cinematic	= 4,
};


/** @brief Editable snapshot of all engine scalability quality settings. */
USTRUCT(DisplayName="Quality Levels")
struct FBPQualityLevels
{
	GENERATED_BODY()
	
	/** @brief Initializes every quality setting to zero. */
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

	/** @brief Screen percentage resolution quality. */
	UPROPERTY(EditAnywhere)
	float ResolutionQuality;
	/** @brief View distance quality level. */
	UPROPERTY(EditAnywhere)
	int32 ViewDistanceQuality;
	/** @brief Anti-aliasing quality level. */
	UPROPERTY(EditAnywhere)
	int32 AntiAliasingQuality;
	/** @brief Shadow quality level. */
	UPROPERTY(EditAnywhere)
	int32 ShadowQuality;
	/** @brief Global illumination quality level. */
	UPROPERTY(EditAnywhere)
	int32 GlobalIlluminationQuality;
	/** @brief Reflection quality level. */
	UPROPERTY(EditAnywhere)
	int32 ReflectionQuality;
	/** @brief Post process quality level. */
	UPROPERTY(EditAnywhere)
	int32 PostProcessQuality;
	/** @brief Texture quality level. */
	UPROPERTY(EditAnywhere)
	int32 TextureQuality;
	/** @brief Effects quality level. */
	UPROPERTY(EditAnywhere)
	int32 EffectsQuality;
	/** @brief Foliage quality level. */
	UPROPERTY(EditAnywhere)
	int32 FoliageQuality;
	/** @brief Shading quality level. */
	UPROPERTY(EditAnywhere)
	int32 ShadingQuality;
	/** @brief Landscape quality level. */
	UPROPERTY(EditAnywhere)
	int32 LandscapeQuality;

	/**
	 * @brief Builds quality levels from a single engine quality preset.
	 * @param Level The preset to apply to all settings.
	 * @return The resulting quality levels.
	 */
	static FBPQualityLevels MakeFromQualityLevel(const EBPQualityLevel Level)
	{
		Scalability::FQualityLevels Quality;
		Quality.SetFromSingleQualityLevel(static_cast<int32>(Level));
		return FromRawStruct(Quality);
	}
	/** @brief Converts these settings into the engine's Scalability::FQualityLevels struct. */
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
	/**
	 * @brief Builds quality levels from the engine's Scalability::FQualityLevels struct.
	 * @param RawStruct The engine struct to copy settings from.
	 * @return The resulting quality levels.
	 */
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


/** @brief Kind of value stored by a material parameter. */
UENUM(DisplayName="EMaterialParameterType", BlueprintType)
enum class ELimenMaterialParameterType : uint8
{
	Invalid UMETA(Hidden),
	/** @brief Floating point scalar value. */
	Scalar,
	/** @brief Vector/color value stored as FLinearColor. */
	Vector,
	/** @brief Texture reference. */
	Texture
};

/**
 * @brief Type-safe material parameter storing a scalar, vector or texture value.
 */
USTRUCT(DisplayName="FMaterialParameter", BlueprintType)
struct LIMENCORE_API FLimenMaterialParameter
{
	GENERATED_BODY()
	
	/** @brief Helper trait that is always false; used to trigger static_assert on unsupported types. */
	template <typename T>
	struct TAlwaysFalse : std::false_type {};
	
	/** @brief Default constructor; creates an invalid scalar parameter named NAME_None. */
	FLimenMaterialParameter() : Name(NAME_None), Type(ELimenMaterialParameterType::Scalar), Scalar(0.f),
	                                     Vector(FLinearColor::Transparent), Texture(nullptr)
	{
	}
	/**
	 * @brief Creates a parameter with the given name and type.
	 * @param InName Parameter name used when applying to materials.
	 * @param InType Kind of value stored; defaults to Scalar.
	 */
	explicit FLimenMaterialParameter(const FName& InName,
	                                 const ELimenMaterialParameterType InType = ELimenMaterialParameterType::Scalar) :
		Name(InName), Type(InType), Scalar(0.f), Vector(FLinearColor::Transparent), Texture(nullptr)
	{
	}
	/**
	 * @brief Creates a parameter of the given type and stores an initial value.
	 * @tparam T Value type; must match InType.
	 * @param InName Parameter name.
	 * @param InType Kind of value stored.
	 * @param Value Initial value.
	 */
	template<typename T>
	explicit FLimenMaterialParameter(const FName& InName,
	                                 const ELimenMaterialParameterType InType = ELimenMaterialParameterType::Scalar,
	                                 T Value = T(0)) : Name(InName), Type(InType), Scalar(0.f),
	                                                   Vector(FLinearColor::Transparent), Texture(nullptr)
	{
		Set(Value);
	}
	/** @brief Copy constructor; copies the name, type and stored value. */
	FLimenMaterialParameter(const FLimenMaterialParameter& Other) : Name(Other.Name), Type(Other.Type),
	                                                                         Scalar(Other.Scalar), Vector(Other.Vector),
	                                                                         Texture(Other.Texture.Get())
	{
	}
	/**
	 * @brief Creates a parameter whose type is deduced from the value.
	 * @tparam T Value type (floating point, vector-like or UTexture*).
	 * @param InName Parameter name.
	 * @param Value Initial value; determines the parameter type.
	 */
	template<typename T>
	explicit FLimenMaterialParameter(const FName& InName, const T& Value) : Name(InName), Type(GetParameterType<T>()),
	                                                                        Scalar(0.f),
	                                                                        Vector(FLinearColor::Transparent),
	                                                                        Texture(nullptr)
	{
		Set(Value);
	}
	/**
	 * @brief Creates a parameter whose type is deduced from the value, moving the name.
	 * @tparam T Value type (floating point, vector-like or UTexture*).
	 * @param InName Parameter name (moved from).
	 * @param Value Initial value; determines the parameter type.
	 */
	template<typename T>
	explicit FLimenMaterialParameter(FName&& InName, T Value) : Name(MoveTemp(InName)), Type(GetParameterType<T>()),
	                                                            Scalar(0.f), Vector(FLinearColor::Transparent),
	                                                            Texture(nullptr)
	{
		Set(Value);
	}
	
	/** @brief Compares parameters by name only. */
	bool operator==(const FLimenMaterialParameter& Other) const
	{
		return Name == Other.Name;
	}
	/** @brief Inverse of operator==. */
	bool operator!=(const FLimenMaterialParameter& Other) const
	{
		return Name != Other.Name;
	}
	
	/**
	 * @brief Deduces the material parameter type from a C++ value type at compile time.
	 * @tparam T Value type to inspect.
	 * @return Scalar, Vector or Texture; triggers a static_assert for unsupported types.
	 */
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
	
	/**
	 * @brief Stores a value of a supported type into the matching storage slot.
	 * @tparam T Value type (floating point, FLinearColor, FColor, FVector, FVector4 or UTexture*).
	 * @param Value Value to store; must match the current Type.
	 */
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
	
	/**
	 * @brief Assigns a value of a supported type, updating the matching storage slot.
	 * @tparam T Value type (floating point, FLinearColor, FColor, FVector, FVector4 or UTexture*).
	 * @param Value Value to store.
	 * @return Reference to this parameter for chaining.
	 */
	template<typename T>
	FLimenMaterialParameter& operator=(T Value)
	{
		Set(Value);
		return *this;
	}
	/** @brief Copy assignment; copies name, type and stored value. */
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
	
	/**
	 * @brief Reads the stored value as the requested type.
	 * @tparam T Value type (floating point, FLinearColor, FVector, FVector4 or UTexture*).
	 * @return The stored value converted to T; must match the current Type.
	 */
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
	/**
	 * @brief Applies this parameter to a dynamic material instance.
	 * @param Material Target material; null is ignored.
	 */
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

	/** @brief Parameter name used when applying to materials. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Name;
	/** @brief Kind of value stored by this parameter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ELimenMaterialParameterType Type;
	
	/** @brief Scalar storage; only valid when Type is Scalar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(EditConditionHides, EditCondition="Type == ELimenMaterialParameterType::Scalar"))
	float Scalar;
	/** @brief Vector/color storage; only valid when Type is Vector. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(EditConditionHides, EditCondition="Type == ELimenMaterialParameterType::Vector"))
	FLinearColor Vector;
	/** @brief Texture storage; only valid when Type is Texture. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(EditConditionHides, EditCondition="Type == ELimenMaterialParameterType::Texture"))
	TObjectPtr<UTexture> Texture;
};
/** @brief Hashes a material parameter by its name so it can be used in hashed containers. */
FORCEINLINE uint32 GetTypeHash(const FLimenMaterialParameter& Value)
{
	return GetTypeHash(Value.Name);
}

/** @brief Blueprint helper library for setting values on material parameters. */
UCLASS()
class ULimenMaterialParameterHelper : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** @brief Sets the parameter value as a scalar; returns the parameter for chaining. */
	UFUNCTION(BlueprintCallable, Category="Limen Material Parameter")
	static FLimenMaterialParameter& SetValueAsScalar(FLimenMaterialParameter& InParameter, float Value);
	/** @brief Sets the parameter value as a vector/color; returns the parameter for chaining. */
	UFUNCTION(BlueprintCallable, Category="Limen Material Parameter")
	static FLimenMaterialParameter& SetValueAsVector(FLimenMaterialParameter& InParameter, FLinearColor Value);
	/** @brief Sets the parameter value as a texture; returns the parameter for chaining. */
	UFUNCTION(BlueprintCallable, Category="Limen Material Parameter")
	static FLimenMaterialParameter& SetValueAsTexture(FLimenMaterialParameter& InParameter, UTexture* Value);
};

/** @brief Set of material parameters that can be applied to a dynamic material in one call. */
USTRUCT(DisplayName="FMaterialParameterList", BlueprintType)
struct LIMENCORE_API FLimenMaterialParameterList
{
	GENERATED_BODY()
	
	/** @brief The parameters contained in the list, keyed by parameter name. */
	UPROPERTY(EditAnywhere)
	TSet<FLimenMaterialParameter> Parameters;
	
	/** @brief Default constructor. */
	FLimenMaterialParameterList()
	{
	}
	/** @brief Copy constructor. */
	FLimenMaterialParameterList(const FLimenMaterialParameterList& Other)
	{
		Parameters = Other.Parameters;
	}
	/** @brief Move constructor. */
	FLimenMaterialParameterList(FLimenMaterialParameterList&& Other)
	{
		Parameters = MoveTemp(Other.Parameters);
	}
	
	/** @brief Constructs a list containing a single parameter (copied). */
	explicit FLimenMaterialParameterList(const FLimenMaterialParameter& Parameter)
	{
		Parameters.Add(Parameter);
	}
	/** @brief Constructs a list containing a single parameter (moved). */
	explicit FLimenMaterialParameterList(FLimenMaterialParameter&& Parameter)
	{
		Parameters.Add(MoveTemp(Parameter));
	}
	
	/** @brief Copy assignment. */
	FLimenMaterialParameterList& operator=(const FLimenMaterialParameterList& Other)
	{
		Parameters = Other.Parameters;
		return *this;
	}
	
	/** @brief Adds a parameter (copied) to the list. */
	FLimenMaterialParameterList& operator+=(const FLimenMaterialParameter& Parameter)
	{
		Parameters.Add(Parameter);
		return *this;
	}
	/** @brief Adds a parameter (moved) to the list. */
	FLimenMaterialParameterList& operator+=(FLimenMaterialParameter&& Parameter)
	{
		Parameters.Add(MoveTemp(Parameter));
		return *this;
	}
	
	/** @brief Removes a parameter from the list. */
	FLimenMaterialParameterList& operator-=(const FLimenMaterialParameter& Parameter)
	{
		Parameters.Remove(Parameter);
		return *this;
	}
	
	/** @brief Adds a parameter (copied) to the list, stream-style. */
	FLimenMaterialParameterList& operator<<(const FLimenMaterialParameter& Parameter)
	{
		Parameters.Add(Parameter);
		return *this;
	}
	/** @brief Adds a parameter (moved) to the list, stream-style. */
	FLimenMaterialParameterList& operator<<(FLimenMaterialParameter&& Parameter)
	{
		Parameters.Add(MoveTemp(Parameter));
		return *this;
	}
	
	/**
	 * @brief Applies every parameter in the list to a dynamic material instance.
	 * @param Material Target material; null is ignored.
	 */
	void ApplyTo(UMaterialInstanceDynamic* Material) const
	{
		if (!Material) { return; }
		for (const FLimenMaterialParameter& Param : Parameters)
		{
			Param.ApplyTo(Material);
		}
	}
};
