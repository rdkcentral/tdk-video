/*
 * If not stated otherwise in this file or this component's Licenses.txt file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
*/

#pragma once

#include "test_framework.h"

#include "firebolt/firebolt.h"

#include <string>

// Lifecycle2 module fixture — shared accessor and helpers for the Lifecycle API tests
// (Firebolt::Lifecycle::ILifecycle).
APITEST_FIXTURE(Lifecycle2)
{
protected:
    Firebolt::Lifecycle::ILifecycle& api()
    {
        return Firebolt::IFireboltAccessor::Instance().LifecycleInterface();
    }

    static std::string toString(Firebolt::Lifecycle::LifecycleState s)
    {
        using S = Firebolt::Lifecycle::LifecycleState;
        switch (s)
        {
        case S::INITIALIZING: return "INITIALIZING";
        case S::ACTIVE:       return "ACTIVE";
        case S::PAUSED:       return "PAUSED";
        case S::SUSPENDED:    return "SUSPENDED";
        case S::HIBERNATED:   return "HIBERNATED";
        case S::TERMINATING:  return "TERMINATING";
        }
        return "UNKNOWN(" + std::to_string(static_cast<int>(s)) + ")";
    }

    static bool isKnownState(Firebolt::Lifecycle::LifecycleState s)
    {
        return toString(s).rfind("UNKNOWN", 0) != 0;
    }
};
