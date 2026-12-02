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
// Live-device test for the Firebolt SpeechSynthesis interface.
//
// L1 (one test per API):
//   voices, onVoicesChanged, speak, pause, resume, cancel, onUtteranceEvent
//
// pause, resume and cancel need an utterance id, so each test first calls
// speak() with a long sentence and uses the returned id.
// -----------------------------------------------------------------------------

#include "SpeechSynthesis.h"

#include <string>

namespace
{
const char* const kLongText =
    "This is a Firebolt speech synthesis test. The sentence is long enough to "
    "still be speaking while the test pauses, resumes or cancels it.";
} // namespace

// -----------------------------------------------------------------------------
// voices — list of voices available for synthesis.
// -----------------------------------------------------------------------------
API_TEST(SpeechSynthesis, voices)
{
    // Step 1 : Call SpeechSynthesis.voices() and make sure the call succeeded
    auto result = api().voices();
    REQUIRE_SUCCESS("call", "SpeechSynthesis.voices()", result);

    // Step 2 : Report the voices
    PRINT_INFO("count", result->size());
    for (const auto& v : *result)
    {
        PRINT_INFO("voice", v.name + " (" + v.lang + (v._default ? ", default)" : ")"));
    }

    // Step 3 : At least one voice, and each must have a name and a language
    CHECK_TRUE_MSG("has-voices", !result->empty(), "voices() returned " + std::to_string(result->size()));
    bool wellFormed = true;
    for (const auto& v : *result)
    {
        wellFormed = wellFormed && !v.name.empty() && !v.lang.empty();
    }
    CHECK_TRUE_MSG("well-formed", wellFormed,
                   wellFormed ? std::string("every voice has a name and a language")
                              : std::string("a voice has an empty name or language"));
}

// -----------------------------------------------------------------------------
// onVoicesChanged — subscribe must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(SpeechSynthesis, onVoicesChanged)
{
    auto& s = api();

    // Step 1 : Subscribe with a no-op listener and make sure it registers
    auto sub = s.subscribeOnVoicesChanged([](const std::pmr::vector<Firebolt::SpeechSynthesis::Voice>&) {});
    REQUIRE_SUCCESS("subscribe", "SpeechSynthesis.subscribeOnVoicesChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);

    // Step 2 : Unsubscribe again
    CHECK_SUCCESS("unsubscribe", "SpeechSynthesis.unsubscribe(onVoicesChanged)", s.unsubscribe(*sub));
}

// -----------------------------------------------------------------------------
// speak — speak a sentence; the call must return an utterance id.
// -----------------------------------------------------------------------------
API_TEST(SpeechSynthesis, speak)
{
    // Step 1 : Call SpeechSynthesis.speak() and make sure the call succeeded
    auto result = api().speak("Hello from the Firebolt speech synthesis test.");
    REQUIRE_SUCCESS("call", "SpeechSynthesis.speak()", result);

    // Step 2 : Report the utterance id
    PRINT_INFO("utteranceId", *result);

    // Step 3 : Stop the speech again so it does not run into the next test
    CHECK_SUCCESS("cancel", "SpeechSynthesis.cancel()", api().cancel(*result));
}

// -----------------------------------------------------------------------------
// pause — pause an utterance that is being spoken.
// -----------------------------------------------------------------------------
API_TEST(SpeechSynthesis, pause)
{
    // Step 1 : Start an utterance
    auto id = api().speak(kLongText);
    REQUIRE_SUCCESS("speak", "SpeechSynthesis.speak()", id);
    PRINT_INFO("utteranceId", *id);

    // Step 2 : Pause it
    CHECK_SUCCESS("pause", "SpeechSynthesis.pause()", api().pause(*id));

    // Step 3 : Clean up
    CHECK_SUCCESS("cancel", "SpeechSynthesis.cancel()", api().cancel(*id));
}

// -----------------------------------------------------------------------------
// resume — resume an utterance that was paused.
// -----------------------------------------------------------------------------
API_TEST(SpeechSynthesis, resume)
{
    // Step 1 : Start an utterance and pause it
    auto id = api().speak(kLongText);
    REQUIRE_SUCCESS("speak", "SpeechSynthesis.speak()", id);
    PRINT_INFO("utteranceId", *id);
    CHECK_SUCCESS("pause", "SpeechSynthesis.pause()", api().pause(*id));

    // Step 2 : Resume it
    CHECK_SUCCESS("resume", "SpeechSynthesis.resume()", api().resume(*id));

    // Step 3 : Clean up
    CHECK_SUCCESS("cancel", "SpeechSynthesis.cancel()", api().cancel(*id));
}

// -----------------------------------------------------------------------------
// cancel — cancel an utterance that is being spoken.
// -----------------------------------------------------------------------------
API_TEST(SpeechSynthesis, cancel)
{
    // Step 1 : Start an utterance
    auto id = api().speak(kLongText);
    REQUIRE_SUCCESS("speak", "SpeechSynthesis.speak()", id);
    PRINT_INFO("utteranceId", *id);

    // Step 2 : Cancel it
    CHECK_SUCCESS("cancel", "SpeechSynthesis.cancel()", api().cancel(*id));
}

// -----------------------------------------------------------------------------
// onUtteranceEvent — subscribe must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(SpeechSynthesis, onUtteranceEvent)
{
    auto& s = api();

    // Step 1 : Subscribe with a no-op listener and make sure it registers
    auto sub = s.subscribeOnUtteranceEvent([](const Firebolt::SpeechSynthesis::UtteranceEvent&) {});
    REQUIRE_SUCCESS("subscribe", "SpeechSynthesis.subscribeOnUtteranceEvent()", sub);
    PRINT_INFO("subscriptionId", *sub);

    // Step 2 : Unsubscribe again
    CHECK_SUCCESS("unsubscribe", "SpeechSynthesis.unsubscribe(onUtteranceEvent)", s.unsubscribe(*sub));
}
