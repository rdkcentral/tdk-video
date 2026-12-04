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

#include <cctype>
#include <string>

// Device module fixture — shared accessor/helpers for the Device API tests.
APITEST_FIXTURE(Device)
{
protected:
    Firebolt::Device::IDevice& api()
    {
        return Firebolt::IFireboltAccessor::Instance().DeviceInterface();
    }

    static bool looksLikeUuid(const std::string& value)
    {
        // Canonical UUID: 8-4-4-4-12 hex digits separated by hyphens.
        static constexpr size_t kUuidLength = 36;
        if (value.size() != kUuidLength)
        {
            return false;
        }
        for (size_t i = 0; i < value.size(); ++i)
        {
            const char c = value[i];
            if (i == 8 || i == 13 || i == 18 || i == 23)
            {
                if (c != '-')
                {
                    return false;
                }
            }
            else if (std::isxdigit(static_cast<unsigned char>(c)) == 0)
            {
                return false;
            }
        }
        return true;
    }
};
