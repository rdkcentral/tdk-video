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
// Live-device test for the Firebolt Localization interface.
//
// L1 (one test per API):
//   country, preferredAudioLanguages, presentationLanguage, timeZone,
//   onCountryChanged, onPreferredAudioLanguagesChanged,
//   onPresentationLanguageChanged, onTimeZoneChanged
//
// Settings differ per device, so the getters are checked for a well-formed,
// stable value instead of a fixed one. The subscribe tests check that the
// listener registers and unregisters; they do not change a setting.
// -----------------------------------------------------------------------------

#include "Localization.h"

#include <string>
#include <vector>

// -----------------------------------------------------------------------------
// country — ISO 3166-1 alpha-2 code of the device location.
// -----------------------------------------------------------------------------
API_TEST(Localization, country)
{
    // Step 1 : Call Localization.country() and make sure the call succeeded
    auto result = api().country();
    REQUIRE_SUCCESS("call", "Localization.country()", result);

    // Step 2 : Report the country
    PRINT_INFO("country", *result);

    // Step 3 : Verify it is a two-letter upper-case code
    const bool valid = isCountryCode(*result);
    CHECK_TRUE_MSG("alpha-2", valid,
                   valid ? "'" + *result + "' is a two-letter upper-case code"
                         : "'" + *result + "' is not a two-letter upper-case ISO 3166-1 code");

    // Step 4 : Verify a second read returns the same value
    auto second = api().country();
    const bool stable = static_cast<bool>(second) && *second == *result;
    CHECK_TRUE_MSG("stable", stable,
                   stable ? "same value on second read" : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// preferredAudioLanguages — zero or more languages, most preferred first.
// -----------------------------------------------------------------------------
API_TEST(Localization, preferredAudioLanguages)
{
    // Step 1 : Call Localization.preferredAudioLanguages() and make sure the call succeeded
    auto result = api().preferredAudioLanguages();
    REQUIRE_SUCCESS("call", "Localization.preferredAudioLanguages()", result);

    // Step 2 : Report the languages
    PRINT_INFO("preferredAudioLanguages", joinList(*result));

    // Step 3 : Verify no entry is empty
    size_t emptyAt = result->size();
    for (size_t i = 0; i < result->size(); ++i)
    {
        if ((*result)[i].empty())
        {
            emptyAt = i;
            break;
        }
    }
    const bool noneEmpty = emptyAt == result->size();
    CHECK_TRUE_MSG("languages-non-empty", noneEmpty,
                   noneEmpty ? std::to_string(result->size()) + " language(s), none empty"
                             : "language #" + std::to_string(emptyAt + 1) + " is an empty string");

    // Step 4 : Verify a second read returns the same list
    auto second = api().preferredAudioLanguages();
    const bool stable = static_cast<bool>(second) && *second == *result;
    CHECK_TRUE_MSG("stable", stable,
                   stable ? "same list on second read" : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// presentationLanguage — device UI language as a BCP 47 tag, e.g. en-US.
// -----------------------------------------------------------------------------
API_TEST(Localization, presentationLanguage)
{
    // Step 1 : Call Localization.presentationLanguage() and make sure the call succeeded
    auto result = api().presentationLanguage();
    REQUIRE_SUCCESS("call", "Localization.presentationLanguage()", result);

    // Step 2 : Report the language
    PRINT_INFO("presentationLanguage", *result);

    // Step 3 : Verify it looks like a BCP 47 tag
    const bool valid = isLanguageTag(*result);
    CHECK_TRUE_MSG("bcp47", valid,
                   valid ? "'" + *result + "' is a well-formed language tag"
                         : "'" + *result + "' is not a well-formed BCP 47 tag (expected e.g. en-US)");

    // Step 4 : Verify a second read returns the same value
    auto second = api().presentationLanguage();
    const bool stable = static_cast<bool>(second) && *second == *result;
    CHECK_TRUE_MSG("stable", stable,
                   stable ? "same value on second read" : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// timeZone — IANA time zone of the device.
// -----------------------------------------------------------------------------
API_TEST(Localization, timeZone)
{
    // Step 1 : Call Localization.timeZone() and make sure the call succeeded
    auto result = api().timeZone();
    REQUIRE_SUCCESS("call", "Localization.timeZone()", result);

    // Step 2 : Report the time zone
    PRINT_INFO("timeZone", *result);

    // Step 3 : Verify it is a non-empty zone name without spaces
    const bool valid = isTimeZoneName(*result);
    CHECK_TRUE_MSG("zone-name", valid,
                   valid ? "'" + *result + "' is a valid zone name"
                         : "'" + *result + "' is empty or has characters not allowed in an IANA zone name");

    // Step 4 : Verify a second read returns the same value
    auto second = api().timeZone();
    const bool stable = static_cast<bool>(second) && *second == *result;
    CHECK_TRUE_MSG("stable", stable,
                   stable ? "same value on second read" : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// Event subscriptions — each must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(Localization, onCountryChanged)
{
    auto& l = api();
    auto sub = l.subscribeOnCountryChanged([](const std::string&) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Localization.subscribeOnCountryChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);
    CHECK_SUCCESS("unsubscribe", "Localization.unsubscribe(onCountryChanged)", l.unsubscribe(*sub));
}

API_TEST(Localization, onPreferredAudioLanguagesChanged)
{
    auto& l = api();
    auto sub = l.subscribeOnPreferredAudioLanguagesChanged(
        [](const std::vector<std::string>&) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Localization.subscribeOnPreferredAudioLanguagesChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);
    CHECK_SUCCESS("unsubscribe", "Localization.unsubscribe(onPreferredAudioLanguagesChanged)",
                  l.unsubscribe(*sub));
}

API_TEST(Localization, onPresentationLanguageChanged)
{
    auto& l = api();
    auto sub = l.subscribeOnPresentationLanguageChanged([](const std::string&) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Localization.subscribeOnPresentationLanguageChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);
    CHECK_SUCCESS("unsubscribe", "Localization.unsubscribe(onPresentationLanguageChanged)",
                  l.unsubscribe(*sub));
}

API_TEST(Localization, onTimeZoneChanged)
{
    auto& l = api();
    auto sub = l.subscribeOnTimeZoneChanged([](const std::string&) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Localization.subscribeOnTimeZoneChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);
    CHECK_SUCCESS("unsubscribe", "Localization.unsubscribe(onTimeZoneChanged)", l.unsubscribe(*sub));
}
