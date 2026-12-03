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
// Live-device test for the Firebolt Accessibility interface.
//
// Covered Accessibility APIs:
//   audioDescription, subscribeOnAudioDescriptionChanged,
//   closedCaptionsSettings, subscribeOnClosedCaptionsSettingsChanged,
//   highContrastUI, subscribeOnHighContrastUIChanged,
//   voiceGuidanceSettings, subscribeOnVoiceGuidanceSettingsChanged
//
// The settings can be on or off on a given device, so the getters are checked
// for a valid, stable value instead of a fixed one. The subscribe tests check
// that the listener registers and unregisters; they do not flip a setting to
// wait for an event.
// -----------------------------------------------------------------------------

#include "Accessibility.h"

#include <cmath>
#include <set>
#include <string>
#include <vector>

// -----------------------------------------------------------------------------
// audioDescription — audio description setting of the device.
// -----------------------------------------------------------------------------
API_TEST(Accessibility, audioDescription)
{
    // Step 1 : Call Accessibility.audioDescription() and make sure the call succeeded
    auto result = api().audioDescription();
    REQUIRE_SUCCESS("call", "Accessibility.audioDescription()", result);

    // Step 2 : Report the setting
    PRINT_INFO("audioDescription", onOff(*result));

    // Step 3 : Verify a second read returns the same value
    auto second = api().audioDescription();
    const bool stable = static_cast<bool>(second) && *second == *result;
    CHECK_TRUE_MSG("stable", stable,
                 stable ? "same value (" + onOff(*result) + ") on second read"
                        : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// onAudioDescriptionChanged — subscribe must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(Accessibility, onAudioDescriptionChanged)
{
    auto& a = api();

    // Step 1 : Subscribe with a no-op listener and make sure it registers
    auto sub = a.subscribeOnAudioDescriptionChanged([](bool) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Accessibility.subscribeOnAudioDescriptionChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);

    // Step 2 : Unsubscribe again
    auto un = a.unsubscribe(*sub);
    CHECK_SUCCESS("unsubscribe", "Accessibility.unsubscribe(onAudioDescriptionChanged)", un);
}

// -----------------------------------------------------------------------------
// closedCaptionsSettings — captions enabled, and the preferred languages in
// order of decreasing preference (zero or more).
// -----------------------------------------------------------------------------
API_TEST(Accessibility, closedCaptionsSettings)
{
    // Step 1 : Call Accessibility.closedCaptionsSettings() and make sure the call succeeded
    auto result = api().closedCaptionsSettings();
    REQUIRE_SUCCESS("call", "Accessibility.closedCaptionsSettings()", result);

    // Step 2 : Report the settings
    const auto& s = *result;
    PRINT_INFO("enabled", onOff(s.enabled));
    PRINT_INFO("preferredLanguages", joinLanguages(s.preferredLanguages));

    // Step 3 : Verify no preferred language is an empty string
    size_t emptyAt = s.preferredLanguages.size();
    for (size_t i = 0; i < s.preferredLanguages.size(); ++i)
    {
        if (s.preferredLanguages[i].empty())
        {
            emptyAt = i;
            break;
        }
    }
    const bool noneEmpty = emptyAt == s.preferredLanguages.size();
    CHECK_TRUE_MSG("languages-non-empty", noneEmpty,
                 noneEmpty ? std::to_string(s.preferredLanguages.size()) +
                                 " language(s), none empty"
                           : "language #" + std::to_string(emptyAt + 1) + " is an empty string");

    // Step 4 : Verify no language is listed twice
    const std::set<std::string> unique(s.preferredLanguages.begin(), s.preferredLanguages.end());
    const bool noDuplicates = unique.size() == s.preferredLanguages.size();
    CHECK_TRUE_MSG("languages-unique", noDuplicates,
                 noDuplicates ? std::string("no language listed twice")
                              : "a language is listed twice in " +
                                    joinLanguages(s.preferredLanguages));

    // Step 5 : Verify a second read returns the same settings
    auto second = api().closedCaptionsSettings();
    const bool stable = static_cast<bool>(second) && second->enabled == s.enabled &&
                        second->preferredLanguages == s.preferredLanguages;
    CHECK_TRUE_MSG("stable", stable,
                 stable ? std::string("same settings on second read")
                        : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// onClosedCaptionsSettingsChanged — subscribe must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(Accessibility, onClosedCaptionsSettingsChanged)
{
    auto& a = api();

    // Step 1 : Subscribe with a no-op listener and make sure it registers
    auto sub = a.subscribeOnClosedCaptionsSettingsChanged(
        [](const Firebolt::Accessibility::ClosedCaptionsSettings&) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Accessibility.subscribeOnClosedCaptionsSettingsChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);

    // Step 2 : Unsubscribe again
    auto un = a.unsubscribe(*sub);
    CHECK_SUCCESS("unsubscribe", "Accessibility.unsubscribe(onClosedCaptionsSettingsChanged)", un);
}

// -----------------------------------------------------------------------------
// highContrastUI — high contrast UI setting of the device.
// -----------------------------------------------------------------------------
API_TEST(Accessibility, highContrastUI)
{
    // Step 1 : Call Accessibility.highContrastUI() and make sure the call succeeded
    auto result = api().highContrastUI();
    REQUIRE_SUCCESS("call", "Accessibility.highContrastUI()", result);

    // Step 2 : Report the setting
    PRINT_INFO("highContrastUI", onOff(*result));

    // Step 3 : Verify a second read returns the same value
    auto second = api().highContrastUI();
    const bool stable = static_cast<bool>(second) && *second == *result;
    CHECK_TRUE_MSG("stable", stable,
                 stable ? "same value (" + onOff(*result) + ") on second read"
                        : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// onHighContrastUIChanged — subscribe must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(Accessibility, onHighContrastUIChanged)
{
    auto& a = api();

    // Step 1 : Subscribe with a no-op listener and make sure it registers
    auto sub = a.subscribeOnHighContrastUIChanged([](bool) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Accessibility.subscribeOnHighContrastUIChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);

    // Step 2 : Unsubscribe again
    auto un = a.unsubscribe(*sub);
    CHECK_SUCCESS("unsubscribe", "Accessibility.unsubscribe(onHighContrastUIChanged)", un);
}

// -----------------------------------------------------------------------------
// voiceGuidanceSettings — voice guidance enabled, speech rate, navigation hints.
// -----------------------------------------------------------------------------
API_TEST(Accessibility, voiceGuidanceSettings)
{
    // Step 1 : Call Accessibility.voiceGuidanceSettings() and make sure the call succeeded
    auto result = api().voiceGuidanceSettings();
    REQUIRE_SUCCESS("call", "Accessibility.voiceGuidanceSettings()", result);

    // Step 2 : Report the settings
    const auto& s = *result;
    PRINT_INFO("enabled", onOff(s.enabled));
    PRINT_INFO("rate", numText(s.rate));
    PRINT_INFO("navigationHints", onOff(s.navigationHints));

    // Step 3 : Verify the speech rate is a real, positive number
    const bool rateOk = std::isfinite(s.rate) && s.rate > 0.0 && s.rate < 10.0;
    CHECK_TRUE_MSG("rate-within-range", rateOk,
                 rateOk ? "rate " + numText(s.rate)
                        : "rate " + numText(s.rate) + " is not within range of 0.1 to 10.0");

    // Step 4 : Verify a second read returns the same settings
    auto second = api().voiceGuidanceSettings();
    const bool stable = static_cast<bool>(second) && second->enabled == s.enabled &&
                        std::fabs(second->rate - s.rate) < 1e-9 &&
                        second->navigationHints == s.navigationHints;
    CHECK_TRUE_MSG("stable", stable,
                 stable ? std::string("same settings on second read")
                        : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// onVoiceGuidanceSettingsChanged — subscribe must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(Accessibility, onVoiceGuidanceSettingsChanged)
{
    auto& a = api();

    // Step 1 : Subscribe with a no-op listener and make sure it registers
    auto sub = a.subscribeOnVoiceGuidanceSettingsChanged(
        [](const Firebolt::Accessibility::VoiceGuidanceSettings&) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Accessibility.subscribeOnVoiceGuidanceSettingsChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);

    // Step 2 : Unsubscribe again
    auto un = a.unsubscribe(*sub);
    CHECK_SUCCESS("unsubscribe", "Accessibility.unsubscribe(onVoiceGuidanceSettingsChanged)", un);
}
