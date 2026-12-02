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
// Live-device test for the Firebolt Presentation interface.
//
// L1 (one test per API): focused, onFocusedChanged
//
// Whether the app has focus depends on the device, so the getter is checked
// for a valid, stable value rather than a fixed one. The subscribe tests check
// that the listener registers and unregisters; they do not move focus.
// -----------------------------------------------------------------------------

#include "Presentation.h"

#include <string>

// -----------------------------------------------------------------------------
// focused — whether the app is receiving key presses.
// -----------------------------------------------------------------------------
API_TEST(Presentation, focused)
{
    // Step 1 : Call Presentation.focused() and make sure the call succeeded
    auto result = api().focused();
    REQUIRE_SUCCESS("call", "Presentation.focused()", result);

    // Step 2 : Report the focus state
    PRINT_INFO("focused", focusText(*result));

    // Step 3 : Verify a second read returns the same value
    auto second = api().focused();
    const bool stable = static_cast<bool>(second) && *second == *result;
    CHECK_TRUE_MSG("stable", stable,
                   stable ? "same value (" + focusText(*result) + ") on second read"
                          : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// onFocusedChanged — subscribe must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(Presentation, onFocusedChanged)
{
    auto& p = api();

    // Step 1 : Subscribe with a no-op listener and make sure it registers
    auto sub = p.subscribeOnFocusedChanged([](bool) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Presentation.subscribeOnFocusedChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);

    // Step 2 : Unsubscribe again
    auto un = p.unsubscribe(*sub);
    CHECK_SUCCESS("unsubscribe", "Presentation.unsubscribe(onFocusedChanged)", un);
}
