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

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

// Stats module fixture — shared accessor and helpers for the Stats API tests.
APITEST_FIXTURE(Stats)
{
protected:
    Firebolt::Stats::IStats& api()
    {
        return Firebolt::IFireboltAccessor::Instance().StatsInterface();
    }

    // Bytes as "123.4 MiB", for readable messages.
    static std::string mib(uint64_t bytes)
    {
        std::ostringstream os;
        os << std::fixed << std::setprecision(1)
           << static_cast<double>(bytes) / (1024.0 * 1024.0) << " MiB";
        return os.str();
    }

    // System memory in bytes, read from /proc/meminfo (the same source as `free`).
    struct SystemMemory
    {
        uint64_t total = 0;
        uint64_t free = 0;
        uint64_t available = 0;
    };

    // Returns false if /proc/meminfo cannot be read.
    static bool readSystemMemory(SystemMemory& out)
    {
        std::ifstream f("/proc/meminfo");
        if (!f)
        {
            return false;
        }
        bool haveTotal = false;
        bool haveFree = false;
        std::string line;
        while (std::getline(f, line))
        {
            std::istringstream is(line);
            std::string key;
            uint64_t kb = 0;
            if (!(is >> key >> kb))
            {
                continue;
            }
            if (key == "MemTotal:")
            {
                out.total = kb * 1024u;
                haveTotal = true;
            }
            else if (key == "MemFree:")
            {
                out.free = kb * 1024u;
                haveFree = true;
            }
            else if (key == "MemAvailable:")
            {
                out.available = kb * 1024u;
            }
        }
        return haveTotal && haveFree;
    }

    // used as a whole-number percentage of limit, e.g. "24%".
    static std::string percent(uint64_t used, uint64_t limit)
    {
        if (limit == 0u)
        {
            return "n/a";
        }
        return std::to_string(
                   static_cast<unsigned long long>(100.0 * static_cast<double>(used) /
                                                   static_cast<double>(limit))) +
               "%";
    }
};
