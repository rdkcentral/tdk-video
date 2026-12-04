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

// Advertising module fixture — shared accessor and helpers for the Advertising API tests.
APITEST_FIXTURE(Advertising)
{
protected:
    Firebolt::Advertising::IAdvertising& api()
    {
        return Firebolt::IFireboltAccessor::Instance().AdvertisingInterface();
    }

    // True for the 8-4-4-4-12 hex form, e.g. 123e4567-e89b-12d3-a456-426614174000.
    static bool looksLikeUuid(const std::string& s)
    {
        if (s.size() != 36u)
        {
            return false;
        }
        for (size_t i = 0; i < s.size(); ++i)
        {
            const bool dashPosition = (i == 8u || i == 13u || i == 18u || i == 23u);
            if (dashPosition)
            {
                if (s[i] != '-')
                {
                    return false;
                }
            }
            else if (!std::isxdigit(static_cast<unsigned char>(s[i])))
            {
                return false;
            }
        }
        return true;
    }
};
