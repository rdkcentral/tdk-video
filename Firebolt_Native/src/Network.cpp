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
// Live-device test for the Firebolt Network interface.
//
// L1 (one test per API): connected, onConnectedChanged
//
// A device can be online or offline, so the getter is checked for a valid,
// stable value rather than a fixed one. The subscribe tests check that the
// listener registers and unregisters; they do not toggle the network.
// -----------------------------------------------------------------------------

#include "Network.h"

#include <string>

// -----------------------------------------------------------------------------
// connected — whether the device has a usable network connection.
// -----------------------------------------------------------------------------
API_TEST(Network, connected)
{
    // Step 1 : Call Network.connected() and make sure the call succeeded
    auto result = api().connected();
    REQUIRE_SUCCESS("call", "Network.connected()", result);

    // Step 2 : Report the connection state
    PRINT_INFO("connected", yesNo(*result));

    // Step 3 : The test device is expected to be online
    CHECK_TRUE_MSG("is-connected", *result,
                   *result ? std::string("device is connected")
                           : std::string("expected connected, but device is not connected"));

    // Step 4 : Verify a second read returns the same value
    auto second = api().connected();
    const bool stable = static_cast<bool>(second) && *second == *result;
    CHECK_TRUE_MSG("stable", stable,
                   stable ? "same value (" + yesNo(*result) + ") on second read"
                          : std::string("second read differs or failed"));
}

// -----------------------------------------------------------------------------
// onConnectedChanged — subscribe must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(Network, onConnectedChanged)
{
    auto& n = api();

    // Step 1 : Subscribe with a no-op listener and make sure it registers
    auto sub = n.subscribeOnConnectedChanged([](bool) { /* no-op listener */ });
    REQUIRE_SUCCESS("subscribe", "Network.subscribeOnConnectedChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);

    // Step 2 : Unsubscribe again
    auto un = n.unsubscribe(*sub);
    CHECK_SUCCESS("unsubscribe", "Network.unsubscribe(onConnectedChanged)", un);
}
