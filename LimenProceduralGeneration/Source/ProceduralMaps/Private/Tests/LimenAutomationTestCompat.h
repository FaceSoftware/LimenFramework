// Copyright Face Software. All Rights Reserved.

// Engine version compatibility shims shared by the module's automation tests.

#pragma once

#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"

#if UE_VERSION_OLDER_THAN(5, 5, 0)
/** @brief UE 5.5 introduced this global; earlier versions only expose the enumerator. */
constexpr uint32 EAutomationTestFlags_ApplicationContextMask = EAutomationTestFlags::ApplicationContextMask;
#endif
