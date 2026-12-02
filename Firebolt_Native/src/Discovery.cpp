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
// Live-device test for the Firebolt Discovery interface.
//

#include "Discovery.h"

#include <string>

API_TEST(Discovery, watched)
{
    // Test input values
    std::string entityId = "test_entityId";
    double progress = 0.85;
    bool completed = true;
    std::string watchedOn = "2026-11-26T09:30:00.000Z";
    Firebolt::AgePolicy agePolicy = Firebolt::AgePolicy::ADULT;

    // Call Discovery.watched() with all valid parameters
    api().watched(
        entityId,
        progress,
        completed,
        watchedOn,
        agePolicy);

}
/*
API_TEST(Discovery, watched)
{
    // Test input values
    std::string entityId = "test_entityId";
    std::string invalidEntityId = "";

    std::vector<double> validVODProgress = {
        0.0, 0.25, 0.50, 0.75, 0.99
    };

    std::vector<double> invalidVODProgress = {
        -0.01, 1.0, 1.5
    };

    std::vector<double> validLiveProgress = {
        0.0, 1.0, 60.0, 3600.0
    };

    double invalidLiveProgress = -1.0;

    std::vector<bool> completedValues = {true, false};

    std::string watchedOn = "2026-11-26T09:30:00.000Z";

    std::vector<std::string> invalidTimestamps = {
        "invalid-date",
        "2026-13-26T09:30:00.000Z",
        "2026-11-26",
        ""
    };

    // AgePolicy is an enum in the SDK.
    std::optional<Firebolt::AgePolicy> agePolicy = ;

    // Step 1: Test with mandatory parameter only
    {
        auto result = api().watched(entityId, progress, completed, watchedOn, agePolicy);

        REQUIRE_SUCCESS("call", "watched() - Mandatory parameter", result);
    }

    // Step 2: Test valid VOD progress values
    for (const auto progress : validVODProgress)
    {
        auto result = api().watched(
            entityId, progress, std::nullopt,
            std::nullopt, std::nullopt);

        REQUIRE_SUCCESS("call", "watched() - Valid VOD progress", result);
    }

    // Step 3: Test invalid VOD progress values
    for (const auto progress : invalidVODProgress)
    {
        auto result = api().watched(
            entityId, progress, std::nullopt,
            std::nullopt, std::nullopt);

        REQUIRE_FAILURE("call", "watched() - Invalid VOD progress", result);
    }

    // Step 4: Test valid Live progress values
    for (const auto progress : validLiveProgress)
    {
        auto result = api().watched(
            entityId, progress, std::nullopt,
            std::nullopt, std::nullopt);

        REQUIRE_SUCCESS("call", "watched() - Valid Live progress", result);
    }

    // Step 5: Test invalid Live progress
    {
        auto result = api().watched(
            entityId, invalidLiveProgress, std::nullopt,
            std::nullopt, std::nullopt);

        REQUIRE_FAILURE("call", "watched() - Invalid Live progress", result);
    }

    // Step 6: Test completed parameter with true and false
    for (const auto completed : completedValues)
    {
        auto result = api().watched(
            entityId, std::nullopt, completed,
            std::nullopt, std::nullopt);

        REQUIRE_SUCCESS("call", "watched() - Completed parameter", result);
    }

    // Step 7: Test valid watchedOn timestamp
    {
        auto result = api().watched(
            entityId, std::nullopt, std::nullopt,
            watchedOn, std::nullopt);

        REQUIRE_SUCCESS("call", "watched() - Valid timestamp", result);
    }

    // Step 8: Test invalid watchedOn timestamps
    for (const auto& timestamp : invalidTimestamps)
    {
        auto result = api().watched(
            entityId, std::nullopt, std::nullopt,
            timestamp, std::nullopt);

        REQUIRE_FAILURE("call", "watched() - Invalid timestamp", result);
    }

    // Step 9: Test empty entity ID
    {
        auto result = api().watched(
            invalidEntityId, std::nullopt, std::nullopt,
            std::nullopt, std::nullopt);

        REQUIRE_FAILURE("call", "watched() - Empty entity ID", result);
    }

    // Step 10: Test all optional parameters together
    {
        double progress = 0.85;
        bool completed = true;

        auto result = api().watched(
            entityId, progress, completed,
            watchedOn, agePolicy);

        REQUIRE_SUCCESS("call", "watched() - All parameters", result);
    }
}*/
