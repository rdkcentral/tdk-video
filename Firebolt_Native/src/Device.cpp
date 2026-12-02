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
// Live-device GoogleTest for the Firebolt Device interface.
//
// Every test hits the REAL Firebolt API through the real transport (the shared
// IFireboltAccessor connected in main.cpp using FIREBOLT_ENDPOINT). Each API is
// covered by its own TEST_F so a failure points at the exact method.
//
// Covered Device APIs:
//   uid, deviceClass, uptime, timeInActiveState, chipsetId, hdr,
//   subscribeOnHdrChanged ("onHdrChanged"),
//   dolbyAtmosExperienceAvailable,
//   subscribeOnDolbyAtmosExperienceAvailableChanged
//       ("onDolbyAtmosExperienceAvailableChanged"),
//   osName, osVersion, firmware
//
// Expected values come from the yaml config, section "deviceDetails":
//   deviceClass, chipsetId, hdr10, hdr10Plus, dolbyVision, hlg,
//   dolbyAtmosExperienceAvailable, osName, osVersion
// A key that is not set in the yaml is not a failure: the test logs an INFO line
// and skips that comparison. firmware is compared with the imagename in
// /version.txt on the device instead. uid, uptime and timeInActiveState have no fixed
// expected value (they differ per app / change every second), so they are not
// compared with the config.
//
// Note: brandName / modelId are NOT part of this device.h and are therefore not
//       tested here.
// -----------------------------------------------------------------------------

#include "Device.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
// Build a descriptive failure message from any Result<T> / Result<void>.
template <typename R>
std::string errMsg(const char* what, const R& r)
{
    std::ostringstream os;
    os << what << " failed: error=" << static_cast<int>(r.error())
       << " code=" << r.errorInfo().error()
       << " msg='" << r.errorInfo().message() << "'";
    return os.str();
}

const char* toString(Firebolt::Device::DeviceClass c)
{
    switch (c)
    {
    case Firebolt::Device::DeviceClass::STB:
        return "STB";
    case Firebolt::Device::DeviceClass::OTT:
        return "OTT";
    case Firebolt::Device::DeviceClass::TV:
        return "TV";
    }
    return "UNKNOWN";
}

// -----------------------------------------------------------------------------
// Comparison with the yaml config, section "deviceDetails".
// -----------------------------------------------------------------------------

// Result of one comparison with the config.
struct ConfigCheck
{
    bool configured = false; // the key is set in the yaml
    bool ok = false;         // actual value matches the yaml value
    std::string msg;         // message for the report
};

std::string lowerCase(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string notConfiguredMsg(const char* key)
{
    return std::string("deviceDetails.") + key + " not set in yaml, comparison skipped";
}

// Compares a string value with deviceDetails.<key>.
ConfigCheck compareStringConfig(const char* key, const std::string& actual,
                                bool ignoreCase = false)
{
    ConfigCheck c;
    const std::string expected = apitest::config("deviceDetails", key);
    if (expected.empty())
    {
        c.msg = notConfiguredMsg(key);
        return c;
    }
    c.configured = true;
    c.ok = ignoreCase ? lowerCase(actual) == lowerCase(expected) : actual == expected;
    c.msg = c.ok ? std::string(key) + " '" + actual + "' matches config"
                 : "expected '" + expected + "', got '" + actual + "'";
    return c;
}

// Compares a bool value with deviceDetails.<key> (true/false, yes/no, 1/0).
ConfigCheck compareBoolConfig(const char* key, bool actual)
{
    ConfigCheck c;
    const std::string raw = apitest::config("deviceDetails", key);
    if (raw.empty())
    {
        c.msg = notConfiguredMsg(key);
        return c;
    }
    c.configured = true;

    const std::string v = lowerCase(raw);
    bool expected = false;
    if (v == "true" || v == "yes" || v == "1")
    {
        expected = true;
    }
    else if (v == "false" || v == "no" || v == "0")
    {
        expected = false;
    }
    else
    {
        c.ok = false;
        c.msg = std::string("deviceDetails.") + key + " has invalid value '" + raw +
                "' in yaml, use true or false";
        return c;
    }

    c.ok = actual == expected;
    c.msg = c.ok ? std::string(key) + " " + (actual ? "true" : "false") + " matches config"
                 : std::string("expected ") + (expected ? "true" : "false") + ", got " +
                       (actual ? "true" : "false");
    return c;
}

// Reads the image name from /version.txt on the device, the same as:
//   grep imagename /version.txt   ->   imagename:<name>
bool readImageName(std::string& out)
{
    std::ifstream f("/version.txt");
    if (!f)
    {
        return false;
    }
    const std::string key = "imagename:";
    std::string line;
    while (std::getline(f, line))
    {
        if (line.compare(0, key.size(), key) != 0)
        {
            continue;
        }
        const std::string v = line.substr(key.size());
        const auto b = v.find_first_not_of(" \t\r\n");
        const auto e = v.find_last_not_of(" \t\r\n");
        if (b == std::string::npos)
        {
            continue;
        }
        out = v.substr(b, e - b + 1);
        return true;
    }
    return false;
}
} // namespace

// Reports a ConfigCheck: PASS/FAIL when the key is set in the yaml, INFO when not.
#define CHECK_CONFIG(name, c)                \
    do                                       \
    {                                        \
        if ((c).configured)                  \
        {                                    \
            CHECK_TRUE_MSG(name, (c).ok, (c).msg); \
        }                                    \
        else                                 \
        {                                    \
            PRINT_INFO(name, (c).msg);        \
        }                                    \
    } while (0)

// -----------------------------------------------------------------------------
// uid — persistent unique UUID for the current app/device.
// -----------------------------------------------------------------------------
API_TEST(Device, uid)
{
    auto& device = api();
    auto result = device.uid();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    PRINT_INFO("uid", *result);
    CHECK_TRUE("non-empty", !result->empty());
    CHECK_TRUE("valid-uuid", looksLikeUuid(*result));
    auto second = device.uid();
    CHECK_TRUE("stable", static_cast<bool>(second) && *result == *second);
}

// -----------------------------------------------------------------------------
// deviceClass — STB / OTT / TV.
// -----------------------------------------------------------------------------
API_TEST(Device, deviceClass)
{
    auto result = api().deviceClass();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    const auto value = *result;
    PRINT_INFO("deviceClass", toString(value));
    CHECK_TRUE("known-enum", value == Firebolt::Device::DeviceClass::STB ||
                                 value == Firebolt::Device::DeviceClass::OTT ||
                                 value == Firebolt::Device::DeviceClass::TV);

    // Compare with deviceDetails.deviceClass (STB / OTT / TV, any case)
    const ConfigCheck cfg = compareStringConfig("deviceClass", toString(value), true);
    CHECK_CONFIG("matches-config", cfg);
}

// -----------------------------------------------------------------------------
// uptime — seconds since most recent boot.
// -----------------------------------------------------------------------------
API_TEST(Device, uptime)
{
    auto result = api().uptime();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    PRINT_INFO("uptime", std::to_string(*result) + " s");
    CHECK_TRUE("positive", *result > 0u);
}

// -----------------------------------------------------------------------------
// timeInActiveState — seconds in the active state since boot.
// -----------------------------------------------------------------------------
API_TEST(Device, timeInActiveState)
{
    auto result = api().timeInActiveState();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    // A freshly booted device may report 0, so only the call + value matter.
    PRINT_INFO("timeInActiveState", std::to_string(*result) + " s");
}

// -----------------------------------------------------------------------------
// chipsetId — printable chipset identifier string.
// -----------------------------------------------------------------------------
API_TEST(Device, chipsetId)
{
    auto result = api().chipsetId();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    PRINT_INFO("chipsetId", *result);
    CHECK_TRUE("non-empty", !result->empty());

    // Compare with deviceDetails.chipsetId
    const ConfigCheck cfg = compareStringConfig("chipsetId", *result);
    CHECK_CONFIG("matches-config", cfg);
}

// -----------------------------------------------------------------------------
// hdr — supported HDR formats of the attached/integrated display.
// -----------------------------------------------------------------------------
API_TEST(Device, hdr)
{
    auto result = api().hdr();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    // Any combination of booleans is valid, so these are informational.
    const auto& h = *result;
    PRINT_INFO("hdr10", h.hdr10);
    PRINT_INFO("hdr10Plus", h.hdr10Plus);
    PRINT_INFO("dolbyVision", h.dolbyVision);
    PRINT_INFO("hlg", h.hlg);

    // Compare each format with deviceDetails.hdr10 / hdr10Plus / dolbyVision / hlg
    const ConfigCheck cfgHdr10 = compareBoolConfig("hdr10", h.hdr10);
    CHECK_CONFIG("hdr10-matches-config", cfgHdr10);
    const ConfigCheck cfgHdr10Plus = compareBoolConfig("hdr10Plus", h.hdr10Plus);
    CHECK_CONFIG("hdr10Plus-matches-config", cfgHdr10Plus);
    const ConfigCheck cfgDolbyVision = compareBoolConfig("dolbyVision", h.dolbyVision);
    CHECK_CONFIG("dolbyVision-matches-config", cfgDolbyVision);
    const ConfigCheck cfgHlg = compareBoolConfig("hlg", h.hlg);
    CHECK_CONFIG("hlg-matches-config", cfgHlg);
}

// -----------------------------------------------------------------------------
// onHdrChanged — subscribeOnHdrChanged must register and return a valid id.
// -----------------------------------------------------------------------------
API_TEST(Device, onHdrChanged)
{
    auto& device = api();
    auto sub = device.subscribeOnHdrChanged(
        [](const Firebolt::Device::HDRFormat&) { /* no-op listener */ });
    REQUIRE_TRUE("subscribe", static_cast<bool>(sub));
    PRINT_INFO("subscriptionId", *sub);
    auto un = device.unsubscribe(*sub);
    CHECK_TRUE("unsubscribe", static_cast<bool>(un));
}

// -----------------------------------------------------------------------------
// dolbyAtmosExperienceAvailable — bool capability.
// -----------------------------------------------------------------------------
API_TEST(Device, dolbyAtmosExperienceAvailable)
{
    auto result = api().dolbyAtmosExperienceAvailable();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    PRINT_INFO("dolbyAtmosExperienceAvailable", *result);

    // Compare with deviceDetails.dolbyAtmosExperienceAvailable
    const ConfigCheck cfg = compareBoolConfig("dolbyAtmosExperienceAvailable", *result);
    CHECK_CONFIG("matches-config", cfg);
}

// -----------------------------------------------------------------------------
// onDolbyAtmosExperienceAvailableChanged — subscribe must register/return id.
// -----------------------------------------------------------------------------
API_TEST(Device, onDolbyAtmosExperienceAvailableChanged)
{
    auto& device = api();
    auto sub = device.subscribeOnDolbyAtmosExperienceAvailableChanged(
        [](bool) { /* no-op listener */ });
    REQUIRE_TRUE("subscribe", static_cast<bool>(sub));
    PRINT_INFO("subscriptionId", *sub);
    auto un = device.unsubscribe(*sub);
    CHECK_TRUE("unsubscribe", static_cast<bool>(un));
}

// -----------------------------------------------------------------------------
// osName — operating system name.
// -----------------------------------------------------------------------------
API_TEST(Device, osName)
{
    auto result = api().osName();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    PRINT_INFO("osName", *result);
    CHECK_TRUE("non-empty", !result->empty());

    // Compare with deviceDetails.osName
    const ConfigCheck cfg = compareStringConfig("osName", *result);
    CHECK_CONFIG("matches-config", cfg);
}

// -----------------------------------------------------------------------------
// osVersion — operating system version.
// -----------------------------------------------------------------------------
API_TEST(Device, osVersion)
{
    auto result = api().osVersion();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    PRINT_INFO("osVersion", *result);
    CHECK_TRUE("non-empty", !result->empty());

    // Compare with deviceDetails.osVersion
    const ConfigCheck cfg = compareStringConfig("osVersion", *result);
    CHECK_CONFIG("matches-config", cfg);
}

// -----------------------------------------------------------------------------
// firmware — firmware image identifier.
// -----------------------------------------------------------------------------
API_TEST(Device, firmware)
{
    auto result = api().firmware();
    REQUIRE_TRUE("call", static_cast<bool>(result));
    PRINT_INFO("firmware", *result);
    CHECK_TRUE("non-empty", !result->empty());

    // Compare with the image name the device itself reports in /version.txt
    std::string imageName;
    if (!readImageName(imageName))
    {
        PRINT_INFO("version-file",
                  std::string("imagename not found in /version.txt, comparison skipped"));
    }
    else
    {
        const bool match = *result == imageName;
        CHECK_TRUE_MSG("matches-version-file", match,
                     match ? "firmware '" + *result + "' matches imagename in /version.txt"
                           : "expected '" + imageName + "' from /version.txt, got '" +
                                 *result + "'");
    }
}
