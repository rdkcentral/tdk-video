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

// -----------------------------------------------------------------------------
// Live-device test for the Firebolt Advertising interface.
//
// Covered Advertising APIs:
//   advertisingId
//
// Optional expected values from the yaml, section "advertising" (a key that is
// not set is not a failure: an INFO line is logged and the comparison skipped):
//   advertising:
//     ifa: "<uuid>"
//     ifaType: "dpid"        # dpid / sspid / sessionid
//     lmt: "0"               # "0" = limit ad tracking off, "1" = on
// -----------------------------------------------------------------------------

#include "Advertising.h"

#include <string>

// -----------------------------------------------------------------------------
// advertisingId — advertising identifier (IFA), its type, and the limit ad
// tracking flag.
// -----------------------------------------------------------------------------
API_TEST(Advertising, advertisingId)
{
    // Step 1 : Call Advertising.advertisingId() and make sure the call succeeded
    auto result = api().advertisingId();
    const bool callOk = static_cast<bool>(result);
    CHECK_TRUE_MSG("call", callOk,
                   callOk ? std::string("ok")
                          : "Advertising.advertisingId() failed: error=" +
                                std::to_string(static_cast<int>(result.error())));
    if (!callOk)
    {
        return;
    }

    // Step 2 : Report the identifier, its type and the tracking flag
    const auto& i = *result;
    PRINT_INFO("ifa", i.ifa);
    PRINT_INFO("ifa_type", i.ifa_type);
    PRINT_INFO("lmt", i.lmt);

    // Step 3 : Verify the identifier is a UUID
    const bool uuidOk = looksLikeUuid(i.ifa);
    CHECK_TRUE_MSG("ifa-valid-uuid", uuidOk,
                   uuidOk ? "ifa " + i.ifa + " is a valid UUID"
                          : "ifa '" + i.ifa + "' is not an 8-4-4-4-12 UUID");

    // Step 4 : Verify the identifier type is one of the defined values
    const bool typeOk = i.ifa_type == "dpid" || i.ifa_type == "sspid" || i.ifa_type == "sessionid";
    CHECK_TRUE_MSG("ifa_type-known", typeOk,
                   typeOk ? "ifa_type '" + i.ifa_type + "'"
                          : "ifa_type '" + i.ifa_type + "' is not one of dpid, sspid, sessionid");

    // Step 5 : Verify limit ad tracking is "0" (disabled) or "1" (enabled)
    const bool lmtOk = i.lmt == "0" || i.lmt == "1";
    CHECK_TRUE_MSG("lmt-known", lmtOk,
                   lmtOk ? "lmt '" + i.lmt + "' (" +
                               (i.lmt == "1" ? "limit ad tracking enabled" : "limit ad tracking disabled") + ")"
                         : "lmt '" + i.lmt + "' is not \"0\" or \"1\"");

    // Step 6 : Verify a second read returns the same values
    auto second = api().advertisingId();
    const bool stable = static_cast<bool>(second) && second->ifa == i.ifa &&
                        second->ifa_type == i.ifa_type && second->lmt == i.lmt;
    CHECK_TRUE_MSG("stable", stable,
                   stable ? std::string("same ifa, ifa_type and lmt on second read")
                          : std::string("second read differs or failed"));

    // Step 7 : Compare each value with the yaml, section "advertising"
    struct Field
    {
        const char* key;
        const std::string& actual;
    };
    const Field fields[] = {{"ifaType", i.ifa_type}, {"lmt", i.lmt}};
    for (const Field& f : fields)
    {
        const std::string name = std::string(f.key) + "-matches-config";
        const std::string expected = apitest::config("advertising", f.key);
        if (expected.empty())
        {
            PRINT_INFO(name, "advertising." + std::string(f.key) + " not set in yaml, comparison skipped");
            continue;
        }
        const bool match = f.actual == expected;
        CHECK_TRUE_MSG(name, match,
                       match ? std::string(f.key) + " '" + f.actual + "' matches config"
                             : "expected '" + expected + "', got '" + f.actual + "'");
    }
}
