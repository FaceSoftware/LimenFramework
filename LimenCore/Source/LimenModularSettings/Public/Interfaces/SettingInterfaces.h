// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"


class ULimenSetting;

namespace Limen::ModularSettings
{
	class FLimenSettingInterface
	{
	public:
		DECLARE_MULTICAST_DELEGATE_OneParam(FSettingUpdated, const ULimenSetting* /* UpdatedSetting */);
		
		static constexpr EConsoleVariableFlags ConsoleVariableUserSettingFlag = EConsoleVariableFlags::ECVF_SetByGameOverride;
		
		virtual ~FLimenSettingInterface() = default;
		
		virtual FSettingUpdated& GetOnSettingPossibleValuesUpdated() & = 0;
		virtual FSettingUpdated& GetOnSettingUpdated() & = 0;
		virtual FSettingUpdated& GetOnSettingApplied() & = 0;
		virtual FSettingUpdated& GetOnSettingEditableStateChanged() & = 0;
		
		/**
		 * @brief Defines the rules of editing this setting.
		 * Egg: "Does the system support the setting?", "Can the setting be changed in the current game state?", etc.
		 * @return True if it can be edited, false if not.
		 */
		virtual bool CanEdit() const = 0;
		/**
		 * @brief Determines whether the setting should be re-applied when there is a change in the PlayerController.
		 * @return True if the setting needs to be re-applied on player controller change, false otherwise.
		 */
		virtual bool ShouldReApplyOnPlayerControllerChange() const = 0;
		/**
		 * @brief Determines whether the setting should be re-applied when the Pawn changes.
		 * @return True if the setting needs to be re-applied on pawn change, false otherwise.
		 */
		virtual bool ShouldReApplyOnPawnChange() const = 0;
		/**
		 * @brief Applies the current value.
		 * @param bUserRequest Whether this was requested by a user event (button press) or through an internal game system.
		 */
		virtual void ApplySetting(bool bUserRequest = false) = 0;
		/**
		 * @brief Informs if the current value is the same as the applied value
		 * @return True if it is, false otherwise.
		 */
		virtual bool IsApplied() const = 0;
		/**
		 * @brief Initialize default variable values of the setting, such as possible states, default value, etc.
		 */
		virtual void SetDefaults() = 0;
		virtual void SetDefaultValue() = 0;
	};


	template<typename SettingType>
	class TLimenSettingInterface
	{
	public:
		virtual ~TLimenSettingInterface() = default;
		/**
		 * @brief Setter for the new valid. Returns a bool because it performs validation with CanEdit()
		 * and IsSelectionValid(). The function will fail if one of these also fails.
		 * @param NewValue The new value to set to.
		 * @return True if the value was successfully set, false if validation failed.
		 */
		virtual bool SetNewValue(const SettingType& NewValue) = 0;
		/**
		 * @brief Defines the rules for changing into a new selection. Does it exist? Is it valid? etc.
		 * @param Test The value to test against.
		 * @return True if it is valid, false if not.
		 */
		virtual bool IsValueValid(const SettingType& Test) = 0;
		/**
		 * @brief Getter for the available states
		 * @return The available states
		 */
		virtual const TArray<SettingType>& GetSettingValues() const & = 0;
		/**
		 * @brief Getter for the current selected value.
		 * @return The current selected value.
		 */
		virtual SettingType GetCurrentValue() const = 0;
		/**
		 * @brief Getter for the applied value.
		 * @return The applied value.
		 */
		virtual SettingType GetAppliedValue() const = 0;
	};
	
	struct FConsoleSetting
	{	
		FConsoleSetting() = default;
		FConsoleSetting(const FConsoleSetting& Other) = default;
		FConsoleSetting(FConsoleSetting&& Other) = default;
		virtual ~FConsoleSetting() = default;

		virtual FString GetName() const = 0;
		virtual void SetName(const FString& InName) = 0;

		virtual void ApplyCVars() = 0;
		virtual void ResetCVars() = 0;
	};

	template<typename SettingValue>
	struct TConsoleSetting : FConsoleSetting
	{	
		TConsoleSetting() = default;
		explicit TConsoleSetting(const FString& InName) : FConsoleSetting(), Name(InName) { }

		virtual FString GetName() const override { return Name; }
		virtual void SetName(const FString& InName) override { Name = InName; }

		virtual void AddCVar(const FString& InCVarName, const SettingValue InCVarValue)
		{
			CVars.Add(InCVarName, InCVarValue);
		}
		virtual void AddCVar(TPair<const FString, const SettingValue> InCVar)
		{
			CVars.Add(InCVar);
		}
		virtual void AddCVars(const TMap<FString, SettingValue>& InCVars)
		{
			CVars.Append(InCVars);
		}

		virtual void ApplyCVars() override
		{
			if (CVars.IsEmpty()) return;
			for (auto& Variable : CVars)
			{
				FString& VarName = Variable.Key;
				SettingValue& VarValue = Variable.Value;

				IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(*VarName);
				check(Var != nullptr);
				Var->Set(VarValue, FLimenSettingInterface::ConsoleVariableUserSettingFlag);
			}
		}

		virtual void ResetCVars() override
		{
			CVars.Empty();
		}

	protected:
		FString Name;
		TMap<FString, SettingValue> CVars;
	};
	
	typedef TSharedPtr<FConsoleSetting> FConsoleSettingPtr;
	
	template<typename SettingValue>
	struct TConsoleSettingPtr : TSharedPtr<TConsoleSetting<SettingValue>>
	{
	public:
		TConsoleSettingPtr() = default;
		explicit TConsoleSettingPtr(const TSharedPtr<TConsoleSetting<SettingValue>>& Other) : TSharedPtr<TConsoleSetting<SettingValue>>(Other) { }
		virtual ~TConsoleSettingPtr() = default;
	};
	
	template<typename SettingValue>
	[[nodiscard]] FORCEINLINE static TConsoleSettingPtr<SettingValue> MakeConsoleSetting(const FString& InName)
	{
		return TConsoleSettingPtr<SettingValue>(MakeShared<TConsoleSetting<SettingValue>>(InName));
	}
}

