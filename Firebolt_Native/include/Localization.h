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
#include <vector>

// Localization module fixture — shared accessor and validators for the Localization API tests.
APITEST_FIXTURE(Localization)
{
protected:
    Firebolt::Localization::ILocalization& api()
    {
        return Firebolt::IFireboltAccessor::Instance().LocalizationInterface();
    }

    // {"eng", "spa"} -> "eng, spa"; an empty list -> "(none)".
    static std::string joinList(const std::vector<std::string>& items)
    {
        if (items.empty())
        {
            return "(none)";
        }
        std::string out;
        for (const std::string& s : items)
        {
            out += (out.empty() ? "" : ", ");
            out += s;
        }
        return out;
    }

    // ISO 3166-1 alpha-2: exactly two upper-case letters.
    static bool isCountryCode(const std::string& s)
    {
        return s.size() == 2 && std::isupper(static_cast<unsigned char>(s[0])) &&
               std::isupper(static_cast<unsigned char>(s[1]));
    }

    // BCP 47 shape: a 2-3 letter language, then '-' separated alphanumeric subtags (en, en-US, zh-Hant-TW).
    static bool isLanguageTag(const std::string& s)
    {
        size_t i = 0;
        size_t langLen = 0;
        while (i < s.size() && std::isalpha(static_cast<unsigned char>(s[i])))
        {
            ++i;
            ++langLen;
        }
        if (langLen < 2 || langLen > 3)
        {
            return false;
        }
        while (i < s.size())
        {
            if (s[i] != '-')
            {
                return false;
            }
            ++i;
            size_t subLen = 0;
            while (i < s.size() && std::isalnum(static_cast<unsigned char>(s[i])))
            {
                ++i;
                ++subLen;
            }
            if (subLen == 0 || subLen > 8)
            {
                return false;
            }
        }
        return true;
    }

    // IANA zone names (Area/Location, UTC, Etc/GMT+1): no whitespace, only name characters.
    static bool isTimeZoneName(const std::string& s)
    {
        if (s.empty())
        {
            return false;
        }
        for (char c : s)
        {
            const unsigned char u = static_cast<unsigned char>(c);
            if (!(std::isalnum(u) || c == '/' || c == '_' || c == '-' || c == '+'))
            {
                return false;
            }
        }
        return true;
    }
};
