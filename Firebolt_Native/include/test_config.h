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
// test_config.h — optional per-platform settings for tests, loaded from a small
// YAML file given on the command line:
//
//     firebolt-native --config platform.yaml
//
// File format (a YAML subset: sections of "key: value" entries, optionally as
// "- key: value" list items; '#' starts a comment; values may be quoted):
//
//     devicedetails:
//         - platform : broadcom
//     videooutput:
//         - resolution : 1920x1080
//
// Inside any API_TEST:
//
//     std::string p = CONFIG(devicedetails, platform);        // "broadcom"
//     std::string r = apitest::config("videooutput", "resolution", "1920x1080");
//     if (apitest::hasConfig("videooutput", "resolution")) { ... }
//
// Section and key names are case-insensitive. A missing file entry (or no
// --config at all) yields the fallback, "" by default, so tests can skip or fall
// back to a generic check when a value is not provided.
// -----------------------------------------------------------------------------

#pragma once

#include <string>

namespace apitest
{
// Parse 'path' and make it the active configuration. Returns false and fills
// 'error' ("<file>:<line>: <reason>") if it cannot be read or is malformed.
bool loadConfig(const std::string& path, std::string& error);

// Path passed to the last successful loadConfig(); empty if none was loaded.
const std::string& configPath();

// True if section/key exists in the loaded configuration.
bool hasConfig(const std::string& section, const std::string& key);

// Value of section/key, or 'fallback' if it is not present.
std::string config(const std::string& section, const std::string& key,
                   const std::string& fallback = "");

} // namespace apitest

// Unquoted form: CONFIG(devicedetails, platform) == config("devicedetails", "platform").
#define CONFIG(section, key) ::apitest::config(#section, #key)
