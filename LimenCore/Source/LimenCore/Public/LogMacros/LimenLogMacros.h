// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** @brief Log category for LimenCore module messages. */
DECLARE_LOG_CATEGORY_EXTERN(LogLimenCore, Log, All);
inline DEFINE_LOG_CATEGORY(LogLimenCore);
/** @brief General log category shared across the Limen framework. */
DECLARE_LOG_CATEGORY_EXTERN(LogLimen, Log, All);
inline DEFINE_LOG_CATEGORY(LogLimen);


/**
 * @brief Logs a message on behalf of a UObject instance with the given verbosity.
 * Output style: "Instance <Name>(<Class>): <message>".
 * @param CategoryName Log category to log through (e.g. LogLimenCore).
 * @param Verbosity Logging verbosity (Log, Warning, Error, ...).
 * @param CallingObject UObject whose name and class are prefixed to the message.
 * @param FormatString Printf-style format string for the message.
 * @param ... Optional arguments for FormatString.
 */
#define LIMEN_LOG(CategoryName, Verbosity, CallingObject, FormatString , ...) \
	UE_LOG(CategoryName, Verbosity, TEXT("Instance %s(%s): %s"), \
	*CallingObject->GetName(), \
	*CallingObject->GetClass()->GetName(), \
	*FString::Printf(FormatString, ##__VA_ARGS__ ) ) \


/**
 * @brief Logs a message from static (non-UObject) context with the given verbosity.
 * Output style: "Static Log (<function>): <message>".
 * @param CategoryName Log category to log through (e.g. LogLimenCore).
 * @param Verbosity Logging verbosity (Log, Warning, Error, ...).
 * @param CallingFunctionString Name of the calling function used as a prefix.
 * @param FormatString Printf-style format string for the message.
 * @param ... Optional arguments for FormatString.
 */
#define STATIC_LIMEN_LOG(CategoryName, Verbosity, CallingFunctionString, FormatString , ...) \
	UE_LOG(CategoryName, Verbosity, TEXT("Static Log (%s): %s"), \
	*CallingFunctionString, \
	*FString::Printf(FormatString, ##__VA_ARGS__ ) ) \
