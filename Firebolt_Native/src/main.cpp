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
// Application entry point.
//
// Everything here is just the module list: one ADD_MODULE(<Fixture>) line per
// module you want exposed. The framework (apitest::run) handles argument
// parsing, the interactive menu, the connection backend, and running the tests.
//
// To add a module: create include/<Module>.h + src/<Module>.cpp (see
// test_framework.h), then add its header include and one ADD_MODULE line below.
//
//   export FIREBOLT_ENDPOINT='ws://127.0.0.1:3473/?session=<live>'
//   ./firebolt-native                       # interactive menu (pick suite, API)
//   ./firebolt-native --all                 # run every module (no menu, for CI)
//   ./firebolt-native --list                # list the modules added below
//   ./firebolt-native --module=VideoOutput  # run a whole module
//   ./firebolt-native --module=VideoOutput --test=resolution   # run one API
//
// The menu is the default. It needs an interactive terminal — over SSH use a
// TTY (ssh -t ...). For non-interactive/scripted runs use --all or --module=.
// -----------------------------------------------------------------------------

#include "test_framework.h"

#include "Device.h"
#include "TextToSpeech.h"
#include "VideoOutput.h"
#include "Display.h"
#include "Stats.h"
#include "Metrics.h"
#include "Accessibility.h"
#include "Actions.h"
#include "Advertising.h"
#include "Discovery.h"
#include "Network.h"
#include "Presentation.h"
#include "Localization.h"
#include "Lifecycle2.h"
#include "SpeechSynthesis.h"

int main(int argc, char** argv)
{
    ADD_MODULE(Device);
    ADD_MODULE(VideoOutput);
    ADD_MODULE(TextToSpeech);
    ADD_MODULE(Display);
    ADD_MODULE(Stats);
    ADD_MODULE(Metrics);
    ADD_MODULE(Accessibility);
    ADD_MODULE(Actions);
    ADD_MODULE(Advertising);
    ADD_MODULE(Discovery);
    ADD_MODULE(Network);
    ADD_MODULE(Presentation);
    ADD_MODULE(Localization);
    ADD_MODULE(Lifecycle2);
    ADD_MODULE(SpeechSynthesis);

    return apitest::run(argc, argv);
}
