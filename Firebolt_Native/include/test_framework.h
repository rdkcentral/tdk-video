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

// =============================================================================
// test_framework.h — a tiny, generic live-API test framework on top of
// GoogleTest. It is NOT Firebolt-specific: the core only knows about "modules",
// "tests", and a pluggable connection "backend".
//
// -----------------------------------------------------------------------------
// PROJECT LAYOUT
// -----------------------------------------------------------------------------
//   include/<Module>.h   — the module's fixture (shared accessor/helpers)
//   src/<Module>.cpp     — the module's API tests
//   src/main.cpp         — one ADD_MODULE(<Module>) line per module + run()
//
// -----------------------------------------------------------------------------
// HOW TO ADD A MODULE  (the "specific format" every author follows)
// -----------------------------------------------------------------------------
// 1) include/Network.h — declare the fixture (put shared helpers in the body):
//
//      #pragma once
//      #include "test_framework.h"
//      #include "firebolt/firebolt.h"
//
//      APITEST_FIXTURE(Network)
//      {
//      protected:
//          Firebolt::Network::INetwork& api()
//          {
//              return Firebolt::IFireboltAccessor::Instance().NetworkInterface();
//          }
//      };
//
// 2) src/Network.cpp — one test per API/event. The test NAME must equal the
//    API/event name exactly (e.g. state, onStateChanged) so results self-document:
//
//      #include "Network.h"
//
//      API_TEST(Network, state)
//      {
//          auto r = api().state();
//          ASSERT_TRUE(r) << apitest::errMsg("Network.state()", r);
//          apitest::record("state", static_cast<int>(*r));
//      }
//
// 3) src/main.cpp — add one line so the module is listed and selectable:
//
//      #include "Network.h"
//      ...
//      ADD_MODULE(Network);
//
// Run it:
//   ./firebolt-native              # interactive menu: pick a suite, then an API
//   ./firebolt-native --list       # list the added modules
//   ./firebolt-native --module=Network           # run a whole module
//   ./firebolt-native --module=Network --test=state   # run one API
//
// -----------------------------------------------------------------------------
// HOW TO ADD A NEW BACKEND (non-Firebolt)
// -----------------------------------------------------------------------------
// Implement apitest::IBackend (initialize()/terminate()/name()), create one static
// instance, and register it with APITEST_BACKEND(&myBackend). See firebolt_backend.cpp.
// =============================================================================

#pragma once

#include "test_config.h"
#include "test_log.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace apitest
{
// ---------------------------------------------------------------------------
// Module registry: the ordered list of modules the app exposes. Populated by
// ADD_MODULE(<Fixture>) calls in main(), so main.cpp is the single place that
// decides which modules are listed and selectable. A module's name is its
// GoogleTest suite / fixture name (e.g. "VideoOutput").
// ---------------------------------------------------------------------------
class Registry
{
public:
    static Registry& instance()
    {
        static Registry r;
        return r;
    }

    // Register a module by name (idempotent, insertion order preserved).
    void add(const std::string& module)
    {
        if (std::find(modules_.begin(), modules_.end(), module) == modules_.end())
        {
            modules_.push_back(module);
        }
    }

    const std::vector<std::string>& modules() const { return modules_; }

    bool has(const std::string& module) const
    {
        return std::find(modules_.begin(), modules_.end(), module) !=
               modules_.end();
    }

private:
    std::vector<std::string> modules_;
};

// Base fixture for every module. It is a plain gtest fixture today; keeping all
// modules on this type gives us a single place to add shared behaviour later.
class ModuleTest : public ::testing::Test
{
};

// The names of the tests registered under a GoogleTest suite, in declaration
// order. Used by --list and the interactive menu. Valid after InitGoogleTest().
std::vector<std::string> testsOfSuite(const std::string& suite);

// Framework entry point: parse args, drive the interactive menu or a direct
// --module/--test selection, initialize the backend, run, and terminate it.
// main() just does ADD_MODULE(...) lines and returns apitest::run(argc, argv).
int run(int argc, char** argv);


// ---------------------------------------------------------------------------
// Pluggable lifecycle backend. The runner is backend-agnostic: it initializes
// the selected backend before the tests and terminates it afterwards.
// ---------------------------------------------------------------------------
class IBackend
{
public:
    virtual ~IBackend() = default;

    // Human-readable backend name (e.g. "firebolt"), for logging.
    virtual const char* name() const = 0;

    // Prepare everything the tests need. Return true once ready to run.
    virtual bool initialize() = 0;

    // Release backend resources. Return true when teardown succeeded.
    virtual bool terminate() = 0;

    // Display name of the module under test, shown in the sanity test box.
    virtual const char* testModule() const { return name(); }

    // Human-readable lifecycle step names for the sanity test box.
    virtual const char* initializeStepName() const { return "Initializing"; }
    virtual const char* terminateStepName() const { return "Terminating"; }

    // Optional backend-specific context captured during initialize().
    virtual std::vector<std::string> initializeDetails() const { return {}; }
};

// Single active backend slot. inline => one shared instance across all TUs.
inline IBackend*& backendRef()
{
    static IBackend* active = nullptr;
    return active;
}

inline void setBackend(IBackend* b) { backendRef() = b; }
inline IBackend* backend() { return backendRef(); }

// Static-init helper: constructing one installs the active backend.
struct BackendRegistrar
{
    explicit BackendRegistrar(IBackend* b) { setBackend(b); }
};

// ---------------------------------------------------------------------------
// errMsg — uniform failure text for any Result<T>/Result<void>-like type that
// exposes error()/errorInfo().error()/errorInfo().message(). Lives here so every
// module uses the same format instead of redefining it per file.
// ---------------------------------------------------------------------------
template <typename R>
std::string errMsg(const char* what, const R& r)
{
    std::ostringstream os;
    os << what << " failed: error=" << static_cast<int>(r.error())
       << " code=" << r.errorInfo().error()
       << " msg='" << r.errorInfo().message() << "'";
    return os.str();
}
} // namespace apitest

// ---------------------------------------------------------------------------
// Authoring macros (the "specific format").
// ---------------------------------------------------------------------------

// Declare a module's fixture in its header, then open the class body:
//   APITEST_FIXTURE(VideoOutput) { protected: ... helpers ... };
#define APITEST_FIXTURE(Fixture) class Fixture : public ::apitest::ModuleTest

// One API/event test inside a module fixture. Thin alias over TEST_F so the
// format reads as "a test for this API in this module".
#define API_TEST(Fixture, api) TEST_F(Fixture, api)

// Add a module to the app (call once per module in main()). It registers the
// module so --list and the menu show it; the (void)sizeof check makes a typo'd
// or not-included fixture a compile error instead of a silent miss.
#define ADD_MODULE(Fixture)                                                    \
    do                                                                         \
    {                                                                          \
        (void)sizeof(Fixture);                                                 \
        ::apitest::Registry::instance().add(#Fixture);                         \
    } while (0)

// Install a connection backend (one static instance pointer).
#define APITEST_BACKEND(instancePtr)                                           \
    static const ::apitest::BackendRegistrar apitest_backend_registrar_        \
    {                                                                          \
        instancePtr                                                            \
    }

// ---------------------------------------------------------------------------
// Sub-check macros: report several named checks within one test, shown as a
// tree under the test row. CHECK_* are non-fatal (all run); REQUIRE_* abort the
// test on failure so remaining planned checks show as "not run". Declare the
// intended order first with CHECK_PLAN so aborted checks can be listed.
//   CHECK_PLAN("hdr10", "hdr10Plus", "dolbyVision", "hlg");
//   CHECK_EQ("hdr10", h.hdr10, false);            // non-fatal
//   REQUIRE_EQ("hdr10Plus", h.hdr10Plus, true);   // fatal: aborts on mismatch
//   PRINT_INFO("dolbyVision", h.dolbyVision);      // informational (always ✓)
//
// Macro guide:
//   CHECK_TRUE / REQUIRE_TRUE          pass if cond is true
//   CHECK_EQ / REQUIRE_EQ              pass if actual == expected (shows both)
//   CHECK_SUCCESS / REQUIRE_SUCCESS    pass if an API Result succeeded (shows
//                                      the error text if it did not)
//   CHECK_TRUE_MSG                     like CHECK_TRUE with your own detail text
//   PRINT_INFO                         print a value in the tree; never fails
//   CHECK_PLAN                         declare check order for "not run" rows
// ---------------------------------------------------------------------------
#define CHECK_PLAN(...) ::apitest::planChecks({__VA_ARGS__})

// Print a named value as an [INFO] row. Not counted as pass/fail.
#define PRINT_INFO(name, value) ::apitest::checkVal((name), (value))

// Record a named check with a custom detail string (shown in the tree); the
// test fails if cond is false. Non-fatal (the sweep keeps going).
#define CHECK_TRUE_MSG(name, cond, detail)                                     \
    do                                                                         \
    {                                                                          \
        const bool apitest_ok_ = (cond);                                       \
        ::apitest::recordCheck((name), apitest_ok_, (detail), "", "",           \
                               __FILE__, __LINE__, false);                     \
        if (!apitest_ok_)                                                      \
            ADD_FAILURE();                                                     \
    } while (0)

#define CHECK_EQ(name, actual, expected)                                       \
    do                                                                         \
    {                                                                          \
        if (!::apitest::checkEq((name), (actual), (expected), __FILE__,        \
                                __LINE__, false))                              \
            ADD_FAILURE();                                                     \
    } while (0)

#define REQUIRE_EQ(name, actual, expected)                                     \
    do                                                                         \
    {                                                                          \
        if (!::apitest::checkEq((name), (actual), (expected), __FILE__,        \
                                __LINE__, true))                               \
            FAIL();                                                            \
    } while (0)

#define CHECK_TRUE(name, cond)                                                 \
    do                                                                         \
    {                                                                          \
        if (!::apitest::checkBool((name), (cond), __FILE__, __LINE__, false))  \
            ADD_FAILURE();                                                     \
    } while (0)

#define REQUIRE_TRUE(name, cond)                                               \
    do                                                                         \
    {                                                                          \
        if (!::apitest::checkBool((name), (cond), __FILE__, __LINE__, true))   \
            FAIL();                                                            \
    } while (0)

#define CHECK_SUCCESS(name, what, result)                                      \
    do                                                                         \
    {                                                                          \
        const auto& apitest_result_ = (result);                                \
        const bool apitest_ok_ = static_cast<bool>(apitest_result_);           \
        ::apitest::recordCheck(                                                \
            (name), apitest_ok_,                                               \
            apitest_ok_ ? "ok" : ::apitest::errMsg((what), apitest_result_),   \
            "success", apitest_ok_ ? "success" : "error", __FILE__, __LINE__, \
            false);                                                            \
        if (!apitest_ok_)                                                      \
            ADD_FAILURE();                                                     \
    } while (0)

#define REQUIRE_SUCCESS(name, what, result)                                    \
    do                                                                         \
    {                                                                          \
        const auto& apitest_result_ = (result);                                \
        const bool apitest_ok_ = static_cast<bool>(apitest_result_);           \
        ::apitest::recordCheck(                                                \
            (name), apitest_ok_,                                               \
            apitest_ok_ ? "ok" : ::apitest::errMsg((what), apitest_result_),   \
            "success", apitest_ok_ ? "success" : "error", __FILE__, __LINE__, \
            true);                                                             \
        if (!apitest_ok_)                                                      \
            FAIL();                                                            \
    } while (0)

#define REQUIRE_FAILURE(name, what, result)                                    \
    do                                                                         \
    {                                                                          \
        const auto& apitest_result_ = (result);                                \
        const bool apitest_ok_ = !static_cast<bool>(apitest_result_);          \
        ::apitest::recordCheck(                                                \
            (name), apitest_ok_,                                               \
            apitest_ok_ ? "expected failure" : "unexpected success",          \
            "failure", apitest_ok_ ? "success" : "error", __FILE__, __LINE__, \
            true);                                                             \
        if (!apitest_ok_)                                                      \
            FAIL();                                                            \
    } while (0)

// Previous names, kept so existing tests still compile. Prefer the names above.
#define CHECK_VAL PRINT_INFO
#define CHECK_DETAIL CHECK_TRUE_MSG
#define CHECK_RESULT CHECK_SUCCESS
#define REQUIRE_RESULT REQUIRE_SUCCESS
