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
#include "firebolt/speechsynthesis.h"

#include <string>

// SpeechSynthesis module fixture — shared accessor and helpers.
APITEST_FIXTURE(SpeechSynthesis)
{
protected:
    Firebolt::SpeechSynthesis::ISpeechSynthesis& api()
    {
        return Firebolt::IFireboltAccessor::Instance().SpeechSynthesisInterface();
    }

    static std::string toString(Firebolt::SpeechSynthesis::UtteranceEventEnum e)
    {
        using E = Firebolt::SpeechSynthesis::UtteranceEventEnum;
        switch (e)
        {
        case E::synthesisStarting: return "synthesisStarting";
        case E::playbackStarting:  return "playbackStarting";
        case E::paused:            return "paused";
        case E::resumed:           return "resumed";
        case E::completed:         return "completed";
        case E::interrupted:       return "interrupted";
        case E::networkFailed:     return "networkFailed";
        case E::synthesisFailed:   return "synthesisFailed";
        case E::playbackFailed:    return "playbackFailed";
        }
        return "unknown";
    }
};
