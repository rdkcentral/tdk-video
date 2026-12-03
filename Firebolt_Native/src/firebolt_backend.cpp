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
// firebolt_backend.cpp — the Firebolt lifecycle backend for the test framework.
//
// This is the only Firebolt-specific part of the runner. It implements
// apitest::IBackend by initializing the shared IFireboltAccessor with the
// endpoint in FIREBOLT_ENDPOINT before tests, and terminating it afterwards.
// Swap this file
// for a different IBackend to drive a non-Firebolt API with the same framework.
// -----------------------------------------------------------------------------

#include "test_framework.h"

#include "firebolt/firebolt.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <unistd.h>

namespace
{
std::atomic_bool gConnected{false};
std::vector<std::string> gInitializeDetails;

void connectionChanged(const bool connected, const Firebolt::Error /*error*/)
{
    // Status is reported by the framework's sanity box; just track state.
    gConnected = connected;
}

bool waitOnConnectionReady()
{
    uint32_t waiting = 10000; // ms budget
    static constexpr uint32_t kSlotMs = 100;
    while (waiting > 0 && !gConnected)
    {
        const uint32_t slot = (waiting > kSlotMs) ? kSlotMs : waiting;
        usleep(slot * 1000);
        waiting -= slot;
    }
    return gConnected;
}

struct AppInstance
{
    std::string appId;
    std::string instanceId;
};

// Asks AppManager for the loaded apps and returns the first app (or the app
// whose appId matches 'wantedApp', if non-empty).
AppInstance discoverAppInstance(const std::string& wantedApp)
{
    const char* cmd =
        "curl -s --max-time 5 -d '{ \"jsonrpc\": 2.0, \"id\": 7, \"method\": "
        "\"org.rdk.AppManager.getLoadedApps\", \"params\": { \"packageId\": "
        "\"com.rdkcentral.fb\", \"version\": \"0.1.0\", \"additionalMetadata\": "
        "[ {\"name\": \"type\", \"value\": \"native/dac-app\"} ], "
        "\"fileLocator\": \"/opt/CDL/package1001\" } }' "
        "http://127.0.0.1:9998/jsonrpc 2>/dev/null";

    FILE* pipe = popen(cmd, "r");
    if (pipe == nullptr)
    {
        return {};
    }
    std::string out;
    char buf[512];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), pipe)) > 0)
    {
        out.append(buf, n);
    }
    pclose(pipe);

    const auto stringField = [&out](const std::string& key, size_t from,
                                    size_t& end) {
        const std::string needle = "\"" + key + "\":\"";
        const size_t p = out.find(needle, from);
        if (p == std::string::npos)
        {
            return std::string();
        }
        const size_t b = p + needle.size();
        const size_t e = out.find('"', b);
        if (e == std::string::npos)
        {
            return std::string();
        }
        end = e;
        return out.substr(b, e - b);
    };

    size_t pos = 0;
    for (;;)
    {
        size_t end = 0;
        const std::string appId = stringField("appId", pos, end);
        if (appId.empty())
        {
            return {};
        }
        pos = end;
        const std::string instance = stringField("appInstanceId", pos, end);
        if (instance.empty())
        {
            return {};
        }
        pos = end;
        if (wantedApp.empty() || wantedApp == appId)
        {
            return {appId, instance};
        }
    }
}

// FIREBOLT_ENDPOINT wins when set; otherwise build it from the first loaded
// app's instance id and the port in the config (firebolt: port, default 3473).
std::string resolveEndpoint()
{
    gInitializeDetails.clear();
    const char* env = std::getenv("FIREBOLT_ENDPOINT");
    if (env != nullptr && env[0] != '\0')
    {
        const std::string endpoint(env);
        const std::string sessionKey = "session=";
        const size_t sessionPos = endpoint.find(sessionKey);
        const std::string session =
            sessionPos == std::string::npos
                ? ""
                : endpoint.substr(sessionPos + sessionKey.size());
        gInitializeDetails.push_back(
            "APP INSTANCE - from FIREBOLT_ENDPOINT environment variable" +
            (session.empty() ? std::string() : " (session=" + session + ")"));
        gInitializeDetails.push_back("FIREBOLT ENDPOINT - " + endpoint);
        return env;
    }

    const AppInstance app =
        discoverAppInstance(apitest::config("firebolt", "app"));
    if (app.instanceId.empty())
    {
        std::cerr << "  FIREBOLT_ENDPOINT is not set and no loaded app was "
                     "found via AppManager (127.0.0.1:9998).\n";
        return "";
    }
    const std::string port = apitest::config("firebolt", "port", "3473");
    const std::string endpoint =
        "ws://127.0.0.1:" + port + "/?session=" + app.instanceId;
    gInitializeDetails.push_back("APP INSTANCE - " + app.appId + " (" +
                                 app.instanceId + ")");
    gInitializeDetails.push_back("FIREBOLT ENDPOINT - " + endpoint);
    return endpoint;
}

bool firebolt_initialize()
{
    const std::string endpoint = resolveEndpoint();
    if (endpoint.empty())
    {
        return false;
    }

    gConnected = false;
    Firebolt::Config config;
    config.wsUrl = endpoint;
    config.waitTime_ms = 1000;
    config.log.level = Firebolt::LogLevel::Error;

    Firebolt::IFireboltAccessor::Instance().Connect(config, connectionChanged);
    std::this_thread::sleep_for(std::chrono::seconds(1));
    if (!waitOnConnectionReady())
    {
        std::cerr << "  Firebolt endpoint is not connecting.\n";
        return false;
    }
    return true;
}

bool firebolt_term()
{
    const auto error = Firebolt::IFireboltAccessor::Instance().Disconnect();
    gConnected = false;
    return error == Firebolt::Error::None;
}

class FireboltBackend : public apitest::IBackend
{
public:
    const char* name() const override { return "firebolt"; }
    const char* testModule() const override { return "Firebolt Native"; }
    const char* initializeStepName() const override
    {
        return "Connecting to Firebolt Endpoint";
    }
    const char* terminateStepName() const override
    {
        return "Disconnecting from Firebolt Endpoint";
    }

    std::vector<std::string> initializeDetails() const override
    {
        return gInitializeDetails;
    }

    bool initialize() override { return firebolt_initialize(); }
    bool terminate() override { return firebolt_term(); }
};

FireboltBackend gFireboltBackend;
} // namespace

APITEST_BACKEND(&gFireboltBackend);
