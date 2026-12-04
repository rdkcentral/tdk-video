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

#include <sstream>
#include <string>
#include <vector>

// Accessibility module fixture — shared accessor and helpers for the Accessibility API tests.
APITEST_FIXTURE(Accessibility)
{
protected:
    Firebolt::Accessibility::IAccessibility& api()
    {
        return Firebolt::IFireboltAccessor::Instance().AccessibilityInterface();
    }

    // A setting as "on" / "off" for readable messages.
    static std::string onOff(bool v)
    {
        return v ? "on" : "off";
    }

    // {"eng", "spa"} -> "eng, spa"; an empty list -> "(none)".
    static std::string joinLanguages(const std::vector<std::string>& languages)
    {
        if (languages.empty())
        {
            return "(none)";
        }
        std::string out;
        for (const std::string& l : languages)
        {
            out += (out.empty() ? "" : ", ");
            out += l;
        }
        return out;
    }

    // A number without trailing zeros: 1.5 -> "1.5", 1.0 -> "1".
    static std::string numText(double v)
    {
        std::ostringstream os;
        os << v;
        return os.str();
    }
};
