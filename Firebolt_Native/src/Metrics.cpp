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
// Live-device test for the Firebolt Metrics interface.
//
// Every Metrics API only reports an event to the platform and returns no value,
// so each test checks that the platform ACCEPTS the call (an ok Result) for the
// plain call, for the optional parameters, and for every age policy.
//
// Covered Metrics APIs:
//   ready, signIn, signOut, startContent, stopContent, page, error,
//   mediaLoadStart, mediaPlay, mediaPlaying, mediaPause, mediaWaiting,
//   mediaSeeking, mediaSeeked, mediaRateChanged, mediaRenditionChanged,
//   mediaEnded, event, appInfo
// -----------------------------------------------------------------------------

#include "Metrics.h"

#include <map>
#include <string>

namespace
{
// Schema and data sent by Metrics.event(). The platform may reject a schema it
// does not know, so change these if your device expects a specific one.
constexpr const char* kEventSchema = "https://example.com/schemas/metrics-test-event/v1";
constexpr const char* kEventData = "{\"source\":\"metrics-test\"}";

// Build string sent by Metrics.appInfo().
constexpr const char* kAppBuild = "1.0.0-metrics-test";
} // namespace

// One named check for a Metrics call: PASS when the platform accepted it, FAIL
// with the error details when it did not.
#define CHECK_METRICS(name, what, result)                                        \
    do                                                                           \
    {                                                                            \
        const bool metricsOk = static_cast<bool>(result);                        \
        CHECK_TRUE_MSG(name, metricsOk,                                            \
                     metricsOk ? std::string(what) + " accepted"                 \
                               : std::string(what) + " failed: " + failText(result)); \
    } while (0)

// -----------------------------------------------------------------------------
// ready — the app is minimally usable.
// -----------------------------------------------------------------------------
API_TEST(Metrics, ready)
{
    // Step 1 : Call Metrics.ready() and make sure the platform accepted it
    auto result = api().ready();
    REQUIRE_SUCCESS("call", "Metrics.ready()", result);
}

// -----------------------------------------------------------------------------
// signIn — the user signed in.
// -----------------------------------------------------------------------------
API_TEST(Metrics, signIn)
{
    // Step 1 : Call Metrics.signIn() and make sure the platform accepted it
    auto result = api().signIn();
    REQUIRE_SUCCESS("call", "Metrics.signIn()", result);
}

// -----------------------------------------------------------------------------
// signOut — the user signed out.
// -----------------------------------------------------------------------------
API_TEST(Metrics, signOut)
{
    // Step 1 : Call Metrics.signOut() and make sure the platform accepted it
    auto result = api().signOut();
    REQUIRE_SUCCESS("call", "Metrics.signOut()", result);
}

// -----------------------------------------------------------------------------
// startContent — the user started content (entityId and agePolicy are optional).
// -----------------------------------------------------------------------------
API_TEST(Metrics, startContent)
{
    // Step 1 : Call with an entity id and no age policy
    auto result = api().startContent(std::string(kEntityId), std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.startContent(entityId)", result);

    // Step 2 : Call with neither entity id nor age policy (both are optional)
    auto bare = api().startContent(std::nullopt, std::nullopt);
    CHECK_METRICS("Testing no parameters", "Metrics.startContent()", bare);

    // Step 3 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().startContent(std::string(kEntityId), policy);
        CHECK_METRICS(name,
                      std::string("Metrics.startContent(entityId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// stopContent — the user stopped content (entityId and agePolicy are optional).
// -----------------------------------------------------------------------------
API_TEST(Metrics, stopContent)
{
    // Step 1 : Call with an entity id and no age policy
    auto result = api().stopContent(std::string(kEntityId), std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.stopContent(entityId)", result);

    // Step 2 : Call with neither entity id nor age policy (both are optional)
    auto bare = api().stopContent(std::nullopt, std::nullopt);
    CHECK_METRICS("Testing no parameters", "Metrics.stopContent()", bare);

    // Step 3 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().stopContent(std::string(kEntityId), policy);
        CHECK_METRICS(name,
                      std::string("Metrics.stopContent(entityId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// page — the user navigated to a page or view.
// -----------------------------------------------------------------------------
API_TEST(Metrics, page)
{
    // Step 1 : Call with a page id and no age policy
    auto result = api().page("home", std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.page(pageId)", result);

    // Step 2 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().page("home", policy);
        CHECK_METRICS(name, std::string("Metrics.page(pageId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// error — an error occurred in the app.
// -----------------------------------------------------------------------------
API_TEST(Metrics, error)
{
    using Firebolt::Metrics::ErrorType;

    // Step 1 : Call with the required parameters only
    auto result = api().error(ErrorType::Other, "TEST-001", "metrics test error", true,
                              std::nullopt, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.error(type, code, description, visible)", result);

    // Step 2 : Call with every error type
    for (const ErrorType type : kErrorTypes)
    {
        const std::string name = std::string("Testing errorType ") + errorTypeName(type);
        auto r = api().error(type, "TEST-001", "metrics test error", true, std::nullopt, std::nullopt);
        CHECK_METRICS(name, std::string("Metrics.error(") + errorTypeName(type) + ")", r);
    }

    // Step 3 : Call with extra parameters and the error not visible to the user
    const std::map<std::string, std::string> extra = {{"source", "metrics-test"}, {"attempt", "1"}};
    auto withParams = api().error(ErrorType::Other, "TEST-002", "metrics test error with parameters",
                                  false, extra, std::nullopt);
    CHECK_METRICS("Testing parameters", "Metrics.error(parameters, visible=false)", withParams);

    // Step 4 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().error(ErrorType::Other, "TEST-001", "metrics test error", true,
                             std::nullopt, policy);
        CHECK_METRICS(name, std::string("Metrics.error(Other, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaLoadStart — the URL of a media asset was set (load time starts).
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaLoadStart)
{
    // Step 1 : Call with an entity id and no age policy
    auto result = api().mediaLoadStart(kEntityId, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaLoadStart(entityId)", result);

    // Step 2 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaLoadStart(kEntityId, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaLoadStart(entityId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaPlay — playback should start (autoplay, play, unpause).
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaPlay)
{
    // Step 1 : Call with an entity id and no age policy
    auto result = api().mediaPlay(kEntityId, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaPlay(entityId)", result);

    // Step 2 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaPlay(kEntityId, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaPlay(entityId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaPlaying — playback actually started.
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaPlaying)
{
    // Step 1 : Call with an entity id and no age policy
    auto result = api().mediaPlaying(kEntityId, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaPlaying(entityId)", result);

    // Step 2 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaPlaying(kEntityId, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaPlaying(entityId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaPause — playback will pause (intentional pause).
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaPause)
{
    // Step 1 : Call with an entity id and no age policy
    auto result = api().mediaPause(kEntityId, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaPause(entityId)", result);

    // Step 2 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaPause(kEntityId, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaPause(entityId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaWaiting — playback halted (network, buffer or other constraint).
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaWaiting)
{
    // Step 1 : Call with an entity id and no age policy
    auto result = api().mediaWaiting(kEntityId, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaWaiting(entityId)", result);

    // Step 2 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaWaiting(kEntityId, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaWaiting(entityId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaSeeking — a seek started. Target is a percentage (0 - 0.999) for content
// with a known duration, or whole seconds (0 - 86400) for an unknown duration.
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaSeeking)
{
    // Step 1 : Seek target as a percentage
    auto result = api().mediaSeeking(kEntityId, 0.5, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaSeeking(entityId, 0.5)", result);

    // Step 2 : Seek target in seconds
    auto seconds = api().mediaSeeking(kEntityId, 120.0, std::nullopt);
    CHECK_METRICS("Testing target 120 seconds", "Metrics.mediaSeeking(entityId, 120)", seconds);

    // Step 3 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaSeeking(kEntityId, 0.5, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaSeeking(entityId, 0.5, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaSeeked — a seek completed. Position uses the same units as mediaSeeking.
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaSeeked)
{
    // Step 1 : Resulting position as a percentage
    auto result = api().mediaSeeked(kEntityId, 0.5, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaSeeked(entityId, 0.5)", result);

    // Step 2 : Resulting position in seconds
    auto seconds = api().mediaSeeked(kEntityId, 120.0, std::nullopt);
    CHECK_METRICS("Testing position 120 seconds", "Metrics.mediaSeeked(entityId, 120)", seconds);

    // Step 3 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaSeeked(kEntityId, 0.5, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaSeeked(entityId, 0.5, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaRateChanged — the playback rate changed.
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaRateChanged)
{
    // Step 1 : Call with normal speed and no age policy
    auto result = api().mediaRateChanged(kEntityId, 1.0, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaRateChanged(entityId, 1.0)", result);

    // Step 2 : Call with several playback rates
    for (const double rate : {0.5, 1.5, 2.0, 4.0})
    {
        const std::string rateText = std::to_string(rate).substr(0, 3);
        auto r = api().mediaRateChanged(kEntityId, rate, std::nullopt);
        CHECK_METRICS("Testing rate " + rateText,
                      "Metrics.mediaRateChanged(entityId, " + rateText + ")", r);
    }

    // Step 3 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaRateChanged(kEntityId, 1.0, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaRateChanged(entityId, 1.0, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaRenditionChanged — the playback rendition (bitrate / size) changed.
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaRenditionChanged)
{
    // Step 1 : Call with bitrate and size, no profile and no age policy
    auto result = api().mediaRenditionChanged(kEntityId, 5000000u, 1920u, 1080u,
                                              std::nullopt, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaRenditionChanged(entityId, 5000000, 1920x1080)", result);

    // Step 2 : Call with a profile
    auto withProfile = api().mediaRenditionChanged(kEntityId, 15000000u, 3840u, 2160u,
                                                   std::string("HDR10"), std::nullopt);
    CHECK_METRICS("Testing profile", "Metrics.mediaRenditionChanged(entityId, 3840x2160, HDR10)",
                  withProfile);

    // Step 3 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaRenditionChanged(kEntityId, 5000000u, 1920u, 1080u, std::nullopt, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaRenditionChanged(entityId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// mediaEnded — playback reached the end.
// -----------------------------------------------------------------------------
API_TEST(Metrics, mediaEnded)
{
    // Step 1 : Call with an entity id and no age policy
    auto result = api().mediaEnded(kEntityId, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.mediaEnded(entityId)", result);

    // Step 2 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().mediaEnded(kEntityId, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.mediaEnded(entityId, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// event — a generic metrics event with a schema and data.
// -----------------------------------------------------------------------------
API_TEST(Metrics, event)
{
    // Step 1 : Call with a schema and data, no age policy
    auto result = api().event(kEventSchema, kEventData, std::nullopt);
    REQUIRE_SUCCESS("call", "Metrics.event(schema, data)", result);

    // Step 2 : Call with every age policy
    for (const Firebolt::AgePolicy policy : kAgePolicies)
    {
        const std::string name = std::string("Testing agePolicy ") + agePolicyName(policy);
        auto r = api().event(kEventSchema, kEventData, policy);
        CHECK_METRICS(name,
                      std::string("Metrics.event(schema, data, ") + agePolicyName(policy) + ")", r);
    }
}

// -----------------------------------------------------------------------------
// appInfo — the app build identifier.
// -----------------------------------------------------------------------------
API_TEST(Metrics, appInfo)
{
    // Step 1 : Call Metrics.appInfo(build) and make sure the platform accepted it
    auto result = api().appInfo(kAppBuild);
    REQUIRE_SUCCESS("call", "Metrics.appInfo(build)", result);
    PRINT_INFO("build", std::string(kAppBuild));
}
