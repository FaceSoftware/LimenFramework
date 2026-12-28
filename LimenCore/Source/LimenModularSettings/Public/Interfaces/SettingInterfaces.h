// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"


class ULimenSetting;

namespace Limen::ModularSettings
{
	/** @brief Common operations and notifications exposed by modular settings. */
	class FLimenSettingInterface
	{
	public:
		/** @brief Notification emitted when a setting changes. */
		DECLARE_MULTICAST_DELEGATE_OneParam(FSettingUpdated, const ULimenSetting* /* UpdatedSetting */);
		
		/** @brief Console variable priority used when applying user settings. */
		static constexpr EConsoleVariableFlags ConsoleVariableUserSettingFlag = EConsoleVariableFlags::ECVF_SetByGameOverride;
		
		/** @brief Virtual destructor for interface implementations. */
		virtual ~FLimenSettingInterface() = default;
		
		/** @brief Returns the possible-values update delegate. */
		virtual FSettingUpdated& GetOnSettingPossibleValuesUpdated() & = 0;
		/** @brief Returns the value update delegate. */
		virtual FSettingUpdated& GetOnSettingUpdated() & = 0;
		/** @brief Returns the setting-applied delegate. */
		virtual FSettingUpdated& GetOnSettingApplied() & = 0;
		/** @brief Returns the editability-change delegate. */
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
		/** @brief Whether the setting currently has unapplied changes. */
		virtual bool IsApplied() const = 0;
		/**
		 * @brief Initialize default variable values of the setting, such as possible states, default value, etc.
		 */
		virtual void SetDefaults() = 0;
		/** @brief Resets the setting's current value to its configured default. */
		virtual void SetDefaultValue() = 0;
	};


	template<typename SettingType>
	/** @brief Typed operations for reading and changing a setting value. */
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
	
	/** @brief Base interface for a setting that applies console variable values. */
	struct FConsoleSetting
	{
		/** @brief Constructs an empty console setting descriptor. */
		FConsoleSetting() = default;
		/** @brief Copies a console setting descriptor. */
		FConsoleSetting(const FConsoleSetting& Other) = default;
		/** @brief Moves a console setting descriptor. */
		FConsoleSetting(FConsoleSetting&& Other) = default;
		/** @brief Virtual destructor for console setting implementations. */
		virtual ~FConsoleSetting() = default;

		/** @brief Returns the name assigned to this setting. */
		virtual FString GetName() const = 0;
		/** @brief Assigns the setting name. */
		virtual void SetName(const FString& InName) = 0;

		/** @brief Applies the stored console variable values. */
		virtual void ApplyCVars() = 0;
		/** @brief Removes all stored console variable values. */
		virtual void ResetCVars() = 0;
	};

	template<typename SettingValue>
	/** @brief Console-setting implementation that stores values for one value type. */
	struct TConsoleSetting : FConsoleSetting
	{
		/** @brief Constructs an unnamed console setting. */
		TConsoleSetting() = default;
		/** @brief Constructs a console setting with the specified name. */
		explicit TConsoleSetting(const FString& InName) : FConsoleSetting(), Name(InName) { }

		/** @brief Returns the setting name. */
		virtual FString GetName() const override { return Name; }
		/** @brief Assigns the setting name. */
		virtual void SetName(const FString& InName) override { Name = InName; }

		/** @brief Adds or replaces a console variable value by name. */
		virtual void AddCVar(const FString& InCVarName, const SettingValue InCVarValue)
		{
			CVars.Add(InCVarName, InCVarValue);
		}
		/** @brief Adds or replaces the console variable represented by a pair. */
		virtual void AddCVar(TPair<const FString, const SettingValue> InCVar)
		{
			CVars.Add(InCVar);
		}
		/** @brief Adds or replaces all entries from a console variable map. */
		virtual void AddCVars(const TMap<FString, SettingValue>& InCVars)
		{
			CVars.Append(InCVars);
		}

		/** @brief Applies stored values to matching console variables. */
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

		/** @brief Clears all stored console variable values. */
		virtual void ResetCVars() override
		{
			CVars.Empty();
		}

	protected:
		/** @brief Name identifying this console setting. */
		FString Name;
		/** @brief Console variable names and their values to apply. */
		TMap<FString, SettingValue> CVars;
	};
	
	typedef TSharedPtr<FConsoleSetting> FConsoleSettingPtr;
	
	template<typename SettingValue>
	struct TConsoleSettingPtr : TSharedPtr<TConsoleSetting<SettingValue>>
	{
	public:
		/** @brief Constructs an empty typed console-setting pointer. */
		TConsoleSettingPtr() = default;
		/** @brief Constructs a typed pointer from a shared console setting. */
		explicit TConsoleSettingPtr(const TSharedPtr<TConsoleSetting<SettingValue>>& Other) : TSharedPtr<TConsoleSetting<SettingValue>>(Other) { }
		/** @brief Destroys the typed console-setting pointer. */
		virtual ~TConsoleSettingPtr() = default;
	};

	/** @brief Creates a shared console setting with the supplied name. */
	template<typename SettingValue>
	[[nodiscard]] FORCEINLINE static TConsoleSettingPtr<SettingValue> MakeConsoleSetting(const FString& InName)
	{
		return TConsoleSettingPtr<SettingValue>(MakeShared<TConsoleSetting<SettingValue>>(InName));
	}
}

