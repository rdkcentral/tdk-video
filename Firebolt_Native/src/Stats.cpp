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
// Live-device test for the Firebolt Stats interface.
//
// Covered Stats APIs:
//   memoryUsage
// -----------------------------------------------------------------------------

#include "Stats.h"

#include <string>

// -----------------------------------------------------------------------------
// memoryUsage — memory used by the app container and its limit, in bytes, for
// both user memory and GPU memory.
// -----------------------------------------------------------------------------
API_TEST(Stats, memoryUsage)
{
    // Step 1 : Call Stats.memoryUsage() and make sure the call succeeded
    auto result = api().memoryUsage();
    REQUIRE_SUCCESS("call", "Stats.memoryUsage()", result);

    // Step 2 : Report the user and GPU memory values
    const auto& m = *result;
    PRINT_INFO("userMemory",
              mib(m.userMemoryUsed) + " used / " + mib(m.userMemoryLimit) + " limit");
    PRINT_INFO("gpuMemory",
              mib(m.gpuMemoryUsed) + " used / " + mib(m.gpuMemoryLimit) + " limit");

    // Step 3 : Verify the user memory limit is reported (greater than 0)
    const bool userLimitOk = m.userMemoryLimit > 0u;
    CHECK_TRUE_MSG("user-limit-positive", userLimitOk,
                 userLimitOk ? "userMemoryLimit " + std::to_string(m.userMemoryLimit) +
                                   " bytes (" + mib(m.userMemoryLimit) + ")"
                             : std::string("userMemoryLimit is 0, no limit reported"));

    // Step 4 : Verify the app is using some user memory (a running app cannot use 0)
    const bool userUsedOk = m.userMemoryUsed > 0u;
    CHECK_TRUE_MSG("user-used-positive", userUsedOk,
                 userUsedOk ? "userMemoryUsed " + std::to_string(m.userMemoryUsed) +
                                  " bytes (" + mib(m.userMemoryUsed) + ")"
                            : std::string("userMemoryUsed is 0 for a running app"));

    // Step 5 : Verify user memory used does not exceed its limit
    if (userLimitOk)
    {
        const bool userWithin = m.userMemoryUsed <= m.userMemoryLimit;
        CHECK_TRUE_MSG("user-within-limit", userWithin,
                     userWithin ? "using " + mib(m.userMemoryUsed) + " of " +
                                      mib(m.userMemoryLimit) + " (" +
                                      percent(m.userMemoryUsed, m.userMemoryLimit) + ")"
                                : "userMemoryUsed " + mib(m.userMemoryUsed) +
                                      " exceeds userMemoryLimit " + mib(m.userMemoryLimit));
    }

    // Step 6 : Verify GPU memory used does not exceed its limit
    //          (a platform may report no GPU limit, so only check when one is given)
    if (m.gpuMemoryLimit > 0u)
    {
        const bool gpuWithin = m.gpuMemoryUsed <= m.gpuMemoryLimit;
        CHECK_TRUE_MSG("gpu-within-limit", gpuWithin,
                     gpuWithin ? "using " + mib(m.gpuMemoryUsed) + " of " +
                                     mib(m.gpuMemoryLimit) + " (" +
                                     percent(m.gpuMemoryUsed, m.gpuMemoryLimit) + ")"
                               : "gpuMemoryUsed " + mib(m.gpuMemoryUsed) +
                                     " exceeds gpuMemoryLimit " + mib(m.gpuMemoryLimit));
    }
    else
    {
        PRINT_INFO("gpu-limit", std::string("not reported (0), gpu-within-limit skipped"));
    }

    // Step 7 : Cross-check against the system memory the device reports
    //          (/proc/meminfo, the same source as `free`). Firebolt reports the app
    //          container's memory, so it will not equal the system numbers, but it
    //          can never be larger than them.
    SystemMemory sys;
    if (!readSystemMemory(sys))
    {
        PRINT_INFO("system-memory", std::string("/proc/meminfo not readable, cross-check skipped"));
        return;
    }
    const uint64_t sysInUse = sys.total - sys.free; // `used` + `buff/cache` in free
    PRINT_INFO("system-memory",
              "total " + mib(sys.total) + ", free " + mib(sys.free) +
                  ", in use (incl. cache) " + mib(sysInUse));

    const bool limitFits = m.userMemoryLimit <= sys.total;
    CHECK_TRUE_MSG("user-limit-within-system", limitFits,
                 limitFits ? "userMemoryLimit " + mib(m.userMemoryLimit) +
                                 " fits in system RAM " + mib(sys.total)
                           : "userMemoryLimit " + mib(m.userMemoryLimit) +
                                 " is larger than system RAM " + mib(sys.total));

    const bool usedFits = m.userMemoryUsed <= sysInUse;
    CHECK_TRUE_MSG("user-used-within-system", usedFits,
                 usedFits ? "userMemoryUsed " + mib(m.userMemoryUsed) +
                                " is within system memory in use " + mib(sysInUse)
                          : "userMemoryUsed " + mib(m.userMemoryUsed) +
                                " exceeds system memory in use " + mib(sysInUse));
}
