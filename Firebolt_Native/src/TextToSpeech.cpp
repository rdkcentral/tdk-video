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

#include "TextToSpeech.h"

#include <optional>
#include <string>
#include <utility>

namespace
{
namespace TTS = Firebolt::TextToSpeech;

constexpr const char* kSpeechText =
    "Firebolt live API test. This sentence is intentionally long enough to "
    "allow pause, resume, state, and cancel operations.";

template <typename Subscribe>
void verifySubscription(TTS::ITextToSpeech& tts, Subscribe&& subscribe)
{
    auto subscription = std::forward<Subscribe>(subscribe)();
    if (!subscription)
    {
        ADD_FAILURE() << apitest::errMsg("TextToSpeech subscription",
                                         subscription);
        return;
    }

    PRINT_INFO("subscriptionId", *subscription);
    auto unsubscribe = tts.unsubscribe(*subscription);
    CHECK_TRUE("unsubscribe", static_cast<bool>(unsubscribe));
}

void recordStatus(const TTS::TTSStatusResponse& response)
{
    PRINT_INFO("ttsStatus", response.ttsStatus);
    CHECK_TRUE("success", response.success);
}
} // namespace

API_TEST(TextToSpeech, speak)
{
    auto result = api().speak(kSpeechText);
    REQUIRE_SUCCESS("call", "TextToSpeech.speak()", result);
    PRINT_INFO("speechId", result->speechId);
    PRINT_INFO("ttsStatus", result->ttsStatus);
    CHECK_TRUE("success", result->success);

    auto cleanup = api().cancel(result->speechId);
    CHECK_SUCCESS("cleanup", "TextToSpeech.cancel()", cleanup);
}

API_TEST(TextToSpeech, pause)
{
    auto speech = api().speak(kSpeechText);
    REQUIRE_SUCCESS("speak", "TextToSpeech.speak()", speech);

    auto result = api().pause(speech->speechId);
    CHECK_SUCCESS("pause", "TextToSpeech.pause()", result);
    if (result)
    {
        recordStatus(*result);
    }

    auto cleanup = api().cancel(speech->speechId);
    CHECK_SUCCESS("cleanup", "TextToSpeech.cancel()", cleanup);
}

API_TEST(TextToSpeech, resume)
{
    auto speech = api().speak(kSpeechText);
    REQUIRE_SUCCESS("speak", "TextToSpeech.speak()", speech);

    auto paused = api().pause(speech->speechId);
    CHECK_SUCCESS("pause", "TextToSpeech.pause()", paused);
    auto result = api().resume(speech->speechId);
    CHECK_SUCCESS("resume", "TextToSpeech.resume()", result);
    if (result)
    {
        recordStatus(*result);
    }

    auto cleanup = api().cancel(speech->speechId);
    CHECK_SUCCESS("cleanup", "TextToSpeech.cancel()", cleanup);
}

API_TEST(TextToSpeech, cancel)
{
    auto speech = api().speak(kSpeechText);
    REQUIRE_SUCCESS("speak", "TextToSpeech.speak()", speech);

    auto result = api().cancel(speech->speechId);
    REQUIRE_SUCCESS("cancel", "TextToSpeech.cancel()", result);
    recordStatus(*result);
}

API_TEST(TextToSpeech, getspeechstate)
{
    auto speech = api().speak(kSpeechText);
    REQUIRE_SUCCESS("speak", "TextToSpeech.speak()", speech);

    auto result = api().getSpeechState(speech->speechId);
    CHECK_SUCCESS("getspeechstate", "TextToSpeech.getSpeechState()", result);
    if (result)
    {
        PRINT_INFO("speechState", static_cast<int>(result->speechState));
        PRINT_INFO("ttsStatus", result->ttsStatus);
        CHECK_TRUE("success", result->success);
        CHECK_TRUE("known-state",
                   result->speechState == TTS::SpeechState::PENDING ||
                       result->speechState == TTS::SpeechState::IN_PROGRESS ||
                       result->speechState == TTS::SpeechState::PAUSED ||
                       result->speechState == TTS::SpeechState::NOT_FOUND);
    }
    auto cleanup = api().cancel(speech->speechId);
    CHECK_SUCCESS("cleanup", "TextToSpeech.cancel()", cleanup);
}

API_TEST(TextToSpeech, onWillspeak)
{
    auto& tts = api();
    verifySubscription(tts, [&tts] {
        return tts.subscribeOnWillSpeak([](const TTS::SpeechIdEvent&) {});
    });
}

API_TEST(TextToSpeech, onSpeechstart)
{
    auto& tts = api();
    verifySubscription(tts, [&tts] {
        return tts.subscribeOnSpeechStart([](const TTS::SpeechIdEvent&) {});
    });
}

API_TEST(TextToSpeech, onSpeechpause)
{
    auto& tts = api();
    verifySubscription(tts, [&tts] {
        return tts.subscribeOnSpeechPause([](const TTS::SpeechIdEvent&) {});
    });
}

API_TEST(TextToSpeech, onSpeechresume)
{
    auto& tts = api();
    verifySubscription(tts, [&tts] {
        return tts.subscribeOnSpeechResume([](const TTS::SpeechIdEvent&) {});
    });
}

API_TEST(TextToSpeech, onSpeechcomplete)
{
    auto& tts = api();
    verifySubscription(tts, [&tts] {
        return tts.subscribeOnSpeechComplete([](const TTS::SpeechIdEvent&) {});
    });
}

API_TEST(TextToSpeech, onSpeechinterrupted)
{
    auto& tts = api();
    verifySubscription(tts, [&tts] {
        return tts.subscribeOnSpeechInterrupted(
            [](const TTS::SpeechIdEvent&) {});
    });
}

API_TEST(TextToSpeech, onNetworkerror)
{
    auto& tts = api();
    verifySubscription(tts, [&tts] {
        return tts.subscribeOnNetworkError([](const TTS::SpeechIdEvent&) {});
    });
}

API_TEST(TextToSpeech, onPlaybackerror)
{
    auto& tts = api();
    verifySubscription(tts, [&tts] {
        return tts.subscribeOnPlaybackError([](const TTS::SpeechIdEvent&) {});
    });
}

API_TEST(TextToSpeech, listvoices)
{
    auto result = api().listVoices("en-US");
    REQUIRE_SUCCESS("call", "TextToSpeech.listVoices()", result);
    PRINT_INFO("ttsStatus", result->ttsStatus);
    PRINT_INFO("voice-count", result->voices.size());
    for (size_t i = 0; i < result->voices.size(); ++i)
    {
        PRINT_INFO("voice-" + std::to_string(i + 1), result->voices[i]);
    }
}
