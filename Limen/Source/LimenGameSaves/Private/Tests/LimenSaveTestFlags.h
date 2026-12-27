// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"

/** Application context mask, whose symbol changed in UE 5.5. */
#if UE_VERSION_OLDER_THAN(5, 5, 0)
#define LIMEN_SAVES_APPLICATION_CONTEXT_MASK EAutomationTestFlags::ApplicationContextMask
#else
#define LIMEN_SAVES_APPLICATION_CONTEXT_MASK EAutomationTestFlags_ApplicationContextMask
#endif
