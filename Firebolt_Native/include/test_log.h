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
// test_log.h — shared, uniform logging for the live-API test harness.
//
// Everything this harness prints goes through one format so it never looks like
// the Firebolt transport library or firebolt-test-app:
//
//     >>> FireboltNative | HH:MM:SS.mmm | <TAG> | <message>
//
// It also provides:
//   * apitest::record("api", value)  — called inside a test to capture the value
//     an API returned; the listener prints these in a final results table.
//   * apitest::Listener              — a GoogleTest event listener that replaces
//     the default "[ RUN ]/[ OK ]" output with harness-format lines and a summary.
// -----------------------------------------------------------------------------

#pragma once

#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <ctime>
#include <initializer_list>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <sys/ioctl.h>
#include <unistd.h>
#include <vector>

namespace apitest
{
// ---------------------------------------------------------------------------
// Timestamp + base logger.
// ---------------------------------------------------------------------------
inline std::string stamp()
{
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
    const std::time_t t = system_clock::to_time_t(now);
    std::tm tm{};
    localtime_r(&t, &tm);
    std::ostringstream os;
    os << std::put_time(&tm, "%H:%M:%S") << '.' << std::setw(3)
       << std::setfill('0') << ms.count();
    return os.str();
}

// Settable app/module tag for log lines (generic; set from the backend).
inline std::string& appTag()
{
    static std::string t = "apitest";
    return t;
}

inline void logln(const char* tag, const std::string& msg)
{
    std::cout << ">>> " << appTag() << " | " << stamp() << " | " << tag << " | "
              << msg << std::endl;
}

// ---------------------------------------------------------------------------
// Small TUI helpers, shared by the interactive menu and the results summary.
// ---------------------------------------------------------------------------
inline constexpr size_t kBoxWidth = 44;
inline constexpr size_t kRuleWidth = 60;
inline constexpr size_t kNameW = 26;

enum class TestStatus
{
    PASS,
    FAIL,
    SKIP
};

// Repeat a (possibly multi-byte) UTF-8 glyph n times.
inline std::string repeatU(const std::string& glyph, size_t n)
{
    std::string s;
    s.reserve(glyph.size() * n);
    for (size_t i = 0; i < n; ++i)
    {
        s += glyph;
    }
    return s;
}

// Visible column count of a UTF-8 string (code points, not bytes), so padding
// stays aligned when ●/✓/✗/○/›/❯/─ glyphs are present.
inline size_t visLen(const std::string& s)
{
    size_t n = 0;
    for (const unsigned char c : s)
    {
        if ((c & 0xC0) != 0x80)
        {
            ++n;
        }
    }
    return n;
}

// Draw a box sized to its widest content line; each line is caller-indented.
inline void drawBox(const std::vector<std::string>& lines)
{
    size_t cw = 0;
    for (const auto& c : lines)
    {
        cw = std::max(cw, visLen(c));
    }
    std::cout << "╭" << repeatU("─", cw + 2) << "╮\n";
    for (const auto& c : lines)
    {
        std::cout << "│ " << c << std::string(cw - visLen(c), ' ') << " │\n";
    }
    std::cout << "╰" << repeatU("─", cw + 2) << "╯\n";
}

// A generic pre/post phase box: TEST MODULE / STEP NAME / STEP RESULT rows.
inline void drawStepBox(const std::string& phase, const std::string& module,
                        const std::string& step, const std::string& result)
{
    drawBox({" " + phase,
             " TEST MODULE  - " + module,
             " STEP NAME    - " + step,
             " STEP RESULT  - " + result});
}

// True for event/subscription tests (named onXxx).
inline bool isEvent(const std::string& name)
{
    return name.size() > 2 && name[0] == 'o' && name[1] == 'n' &&
           std::isupper(static_cast<unsigned char>(name[2])) != 0;
}

// Breadcrumb for the results screen (e.g. "VideoOutput  ›  resolution"), set by
// the menu before each run. Empty => a generic title.
inline std::string& resultsTitle()
{
    static std::string t;
    return t;
}

// Format a millisecond duration as "<n> ms" (short) or "<x.y> s" (>= 1s).
inline std::string fmtDuration(long long ms)
{
    if (ms < 1000)
    {
        return std::to_string(ms) + " ms";
    }
    std::ostringstream os;
    os << std::fixed << std::setprecision(1) << (ms / 1000.0) << " s";
    return os.str();
}

// True when stdout is an interactive terminal.
inline bool isTty()
{
    static const bool t = isatty(STDOUT_FILENO) != 0;
    return t;
}

// Terminal width in columns (falls back to 100 when not a TTY).
inline size_t termWidth()
{
    struct winsize ws{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0)
    {
        return ws.ws_col;
    }
    return 100;
}

// Truncate a UTF-8 string to at most maxCols columns, adding an ellipsis.
inline std::string ellipsize(const std::string& s, size_t maxCols)
{
    if (maxCols == 0)
    {
        return {};
    }
    if (visLen(s) <= maxCols)
    {
        return s;
    }
    size_t cols = 0;
    size_t i = 0;
    while (i < s.size() && cols + 1 < maxCols)
    {
        const unsigned char c = s[i];
        size_t len = 1;
        if ((c & 0x80) != 0)
        {
            len = ((c >> 5) == 0x6) ? 2 : ((c >> 4) == 0xE) ? 3 : 4;
        }
        i += len;
        ++cols;
    }
    return s.substr(0, i) + "…";
}

// ---------------------------------------------------------------------------
// Per-test captured value. A test calls apitest::record("uid", *result) to make
// the value show up in the final results table. Keyed by the gtest full name
// (Suite.Test) of the currently running test.
// ---------------------------------------------------------------------------
inline std::map<std::string, std::string>& valueStore()
{
    static std::map<std::string, std::string> store;
    return store;
}

inline std::string currentTestKey()
{
    const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
    if (info == nullptr)
    {
        return {};
    }
    return std::string(info->test_suite_name()) + "." + info->name();
}

template <typename T>
void record(const std::string& api, const T& value)
{
    std::ostringstream os;
    os << std::boolalpha << value;
    valueStore()[currentTestKey()] = api + " = " + os.str();
}

// ---------------------------------------------------------------------------
// Sub-check support: a test can report several named checks. CHECK_* are
// non-fatal (all run); REQUIRE_* abort the test on failure, so any remaining
// planned checks show as "not run". Declare the order up front with CHECK_PLAN.
// ---------------------------------------------------------------------------
enum class CheckStatus
{
    NOT_RUN,
    PASS,
    FAIL
};

enum class CheckKind
{
    INFO,
    EXPECT,
    ASSERT
};

struct Check
{
    std::string name;
    CheckStatus status = CheckStatus::NOT_RUN;
    std::string detail;   // "= 0" or "expected true, got false"
    std::string expected;
    std::string actual;
    std::string file;
    int line = 0;
    CheckKind kind = CheckKind::EXPECT;
};

struct TestChecks
{
    std::vector<Check> checks;
    bool aborted = false;
};

inline std::map<std::string, TestChecks>& checkStore()
{
    static std::map<std::string, TestChecks> store;
    return store;
}

template <typename T>
std::string toStr(const T& v)
{
    std::ostringstream os;
    os << std::boolalpha << v;
    return os.str();
}

// Declare the ordered set of checks a test intends to run.
inline void planChecks(std::initializer_list<const char*> names)
{
    TestChecks tc;
    for (const auto* n : names)
    {
        Check c;
        c.name = n;
        tc.checks.push_back(c);
    }
    checkStore()[currentTestKey()] = tc;
}

inline void recordCheck(const std::string& name, bool ok, const std::string& detail,
                        const std::string& expected, const std::string& actual,
                        const char* file, int line, bool isAssert)
{
    auto& tc = checkStore()[currentTestKey()];
    Check* slot = nullptr;
    for (auto& c : tc.checks)
    {
        if (c.name == name)
        {
            slot = &c;
            break;
        }
    }
    if (slot == nullptr)
    {
        tc.checks.emplace_back();
        slot = &tc.checks.back();
        slot->name = name;
    }
    slot->status = ok ? CheckStatus::PASS : CheckStatus::FAIL;
    slot->detail = detail;
    slot->expected = expected;
    slot->actual = actual;
    slot->file = file ? file : "";
    slot->line = line;
    slot->kind = isAssert ? CheckKind::ASSERT : CheckKind::EXPECT;
    if (!ok && isAssert)
    {
        tc.aborted = true;
    }
}

template <typename A, typename E>
bool checkEq(const std::string& name, const A& actual, const E& expected,
             const char* file, int line, bool isAssert)
{
    const bool ok = (actual == expected);
    const std::string a = toStr(actual);
    const std::string e = toStr(expected);
    recordCheck(name, ok, ok ? ("= " + a) : ("expected " + e + ", got " + a), e, a,
                file, line, isAssert);
    return ok;
}

inline bool checkBool(const std::string& name, bool ok, const char* file, int line,
                      bool isAssert)
{
    recordCheck(name, ok, ok ? "ok" : "failed", "true", ok ? "true" : "false", file,
                line, isAssert);
    return ok;
}

// Record an informational value without treating it as an assertion.
template <typename T>
void checkVal(const std::string& name, const T& value)
{
    std::string rendered = toStr(value);
    if (rendered.empty())
    {
        rendered = "<empty>";
    }
    recordCheck(name, true, rendered, "", rendered, "", 0, false);
    auto& checks = checkStore()[currentTestKey()].checks;
    for (auto& check : checks)
    {
        if (check.name == name)
        {
            check.kind = CheckKind::INFO;
            break;
        }
    }
}

inline std::string baseName(const std::string& path)
{
    const auto p = path.find_last_of('/');
    return p == std::string::npos ? path : path.substr(p + 1);
}

// Status tags used in rows and the check tree (fixed 6-column width).
inline const char* statusTag(TestStatus s)
{
    return s == TestStatus::PASS   ? "[PASS]"
           : s == TestStatus::FAIL ? "[FAIL]"
                                   : "[SKIP]";
}

inline const char* checkTag(const Check& check)
{
    if (check.kind == CheckKind::INFO && check.status != CheckStatus::NOT_RUN)
    {
        return "[INFO]";
    }
    return check.status == CheckStatus::PASS   ? "[PASS]"
           : check.status == CheckStatus::FAIL ? "[FAIL]"
                                               : "[----]";
}

// Build a test's checks as tree lines. 'indent' aligns the tree under the test
// name's first letter (the name column in the row).
inline std::vector<std::string> buildCheckTree(const TestChecks& tc, size_t indent)
{
    std::vector<std::string> out;
    size_t nameW = 0;
    for (const auto& c : tc.checks)
    {
        nameW = std::max(nameW, visLen(c.name));
    }
    for (size_t i = 0; i < tc.checks.size(); ++i)
    {
        const auto& c = tc.checks[i];
        const char* conn = (i + 1 == tc.checks.size()) ? "└" : "├";
        std::ostringstream l;
	
        //l << std::string(indent, ' ') << conn << " " << checkTag(c) << "  "
        //  << c.name << std::string(nameW - visLen(c.name) + 2, ' ');
	l << " " << conn << " " << checkTag(c) << "  "
          << c.name << std::string(nameW - visLen(c.name) + 2, ' ');
        l << (c.status == CheckStatus::NOT_RUN ? "not run" : c.detail);
        if (c.status == CheckStatus::FAIL && !c.file.empty())
        {
            l << "    " << baseName(c.file) << ":" << c.line;
            if (c.kind == CheckKind::ASSERT)
            {
                l << "   ASSERT";
            }
        }
        out.push_back(l.str());
    }
    return out;
}

// Box pieces for a fixed inner content width (lines ellipsized/padded to fit).
// Split out so the results box can be streamed one line at a time.
inline void boxTop(size_t cw)
{
    std::cout << "╭" << repeatU("─", cw + 2) << "╮\n";
}

inline void boxBottom(size_t cw)
{
    std::cout << "╰" << repeatU("─", cw + 2) << "╯\n";
}

inline void boxLine(const std::string& c, size_t cw)
{
    const std::string s = ellipsize(c, cw);
    std::cout << "│ " << s << std::string(cw - visLen(s), ' ') << " │\n";
}

inline void drawBoxW(const std::vector<std::string>& lines, size_t cw)
{
    boxTop(cw);
    for (const auto& c : lines)
    {
        boxLine(c, cw);
    }
    boxBottom(cw);
}

// Width of the widest line, capped to the terminal.
inline size_t fitWidth(const std::vector<std::string>& lines)
{
    const size_t cap = termWidth() > 6 ? termWidth() - 4 : 72;
    size_t w = 0;
    for (const auto& s : lines)
    {
        w = std::max(w, visLen(s));
    }
    return w > cap ? cap : w;
}

// Width of the rule drawn between streamed test blocks: the terminal width,
// bounded so it stays readable on very wide terminals.
inline size_t streamBoxWidth()
{
    return std::min<size_t>(termWidth(), 110);
}

// Streamed results are plain lines (no side borders) with a rule after each
// test, so rows of any length never break a frame.
inline void streamLine(const std::string& line)
{
    std::cout << line << "\n";
}

inline void streamRule(size_t width)
{
    std::cout << repeatU("─", width) << "\n";
}

inline size_t indexWidth(size_t total)
{
    return std::to_string(total < 1 ? 1 : total).size();
}

// Column where a test's check tree starts: after " [n/N]  [TAG]  ".
inline size_t treeIndent(size_t total)
{
    return 14 + 2 * indexWidth(total);
}

// One result row: [ n/N]  [TAG]  name (event)  count  value
inline std::string formatRow(size_t index, size_t total, TestStatus status,
                             const std::string& name, const std::string& count,
                             const std::string& disp)
{
    const std::string nm = ellipsize(name, kNameW);
    std::ostringstream row;
    row << " [" << std::right << std::setw(static_cast<int>(indexWidth(total)))
        << index << "/" << total << "]  " << statusTag(status) << "  " << nm
        << std::string(kNameW - visLen(nm), ' ')
        << (isEvent(name) ? " (event)" : "        ") << "  " << std::left
        << std::setw(6) << count << " " << disp;
    return row.str();
}

// Failures-box lines for one failed test (each entry ends with a blank line).
inline std::vector<std::string> failureLinesFor(const std::string& name,
                                                const TestChecks* tc,
                                                const std::string& failFile,
                                                int failLine,
                                                const std::string& failMsg)
{
    std::vector<std::string> out;
    if (tc != nullptr)
    {
        for (const auto& c : tc->checks)
        {
            if (c.status != CheckStatus::FAIL)
            {
                continue;
            }
            out.push_back(" [FAIL]  " + name + " › " + c.name);
            if (!c.file.empty())
            {
                out.push_back("    where     " + c.file + ":" +
                              std::to_string(c.line));
            }
            if (!c.expected.empty())
            {
                out.push_back("    expected  " + c.expected);
            }
            if (!c.actual.empty())
            {
                out.push_back("    actual    " + c.actual);
            }
            if (!c.detail.empty() && c.detail != "failed")
            {
                out.push_back("    reason    " + c.detail);
            }
            out.push_back("");
        }
    }
    if (out.empty())
    {
        out.push_back(" [FAIL]  " + name);
        if (!failFile.empty())
        {
            out.push_back("    where   " + failFile + ":" +
                          std::to_string(failLine));
        }
        if (!failMsg.empty())
        {
            out.push_back("    reason  " + failMsg);
        }
        out.push_back("");
    }
    return out;
}

inline std::vector<std::string> summaryLines(size_t passed, size_t failed,
                                             size_t skipped, long long ms,
                                             size_t passedChecks,
                                             size_t failedChecks,
                                             bool overallFailed)
{
    std::vector<std::string> s;
    s.push_back(" Summary");
    s.push_back("");
    s.push_back(" Passed  : " + std::to_string(passed));
    s.push_back(" Failed  : " + std::to_string(failed));
    s.push_back(" Skipped : " + std::to_string(skipped));
    s.push_back(" Total   : " + fmtDuration(ms));
    if (passedChecks + failedChecks > 0)
    {
        s.push_back("");
        s.push_back(" Checks");
        s.push_back("   " + std::to_string(passedChecks) + " passed");
        s.push_back("   " + std::to_string(failedChecks) + " failed");
    }
    s.push_back("");
    s.push_back(overallFailed ? " OVERALL: FAILURE" : " OVERALL: SUCCESS");
    return s;
}

// Failures box (only when failLines is non-empty) followed by the summary box.
inline void drawFailuresAndSummary(std::vector<std::string> failLines,
                                   size_t failedChecks,
                                   const std::vector<std::string>& sumLines)
{
    while (!failLines.empty() && failLines.back().empty())
    {
        failLines.pop_back();
    }
    if (!failLines.empty())
    {
        failLines.insert(
            failLines.begin(),
            {failedChecks > 0
                 ? (" Failures (" + std::to_string(failedChecks) +
                    (failedChecks == 1 ? " check)" : " checks)"))
                 : std::string(" Failures"),
             ""});
        std::cout << "\n";
        drawBoxW(failLines, fitWidth(failLines));
    }
    std::cout << "\n";
    drawBoxW(sumLines, std::max(kBoxWidth, fitWidth(sumLines)));
}

// ---------------------------------------------------------------------------
// Streaming (worker) mode. A crash-isolated worker prints each result row into
// the parent's box as soon as the test ends, and reports progress to the
// parent over a pipe so a crash/hang can be pinned to the running test:
//     S <Suite.Test>          test started
//     F <text>                one failures-box line for the current test
//     E <P|F|S> <pass> <fail> test ended: status + check counts
// ---------------------------------------------------------------------------
struct StreamConfig
{
    int statusFd = -1;    // -1 => normal (batch) mode
    size_t indexBase = 0; // tests already reported by earlier workers
    size_t total = 0;     // tests in the whole run
    size_t width = 0;     // inner box width chosen by the parent
};

inline StreamConfig& streamConfig()
{
    static StreamConfig c;
    return c;
}

inline bool streaming()
{
    return streamConfig().statusFd >= 0;
}

inline void writeStatus(std::string line)
{
    const int fd = streamConfig().statusFd;
    if (fd < 0)
    {
        return;
    }
    std::replace(line.begin(), line.end(), '\n', ' ');
    std::replace(line.begin(), line.end(), '\r', ' ');
    line += '\n';
    const char* p = line.data();
    size_t left = line.size();
    while (left > 0)
    {
        const ssize_t n = ::write(fd, p, left);
        if (n < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            return;
        }
        p += n;
        left -= static_cast<size_t>(n);
    }
}

// ---------------------------------------------------------------------------
// GoogleTest event listener that emits harness-format output and a summary.
// ---------------------------------------------------------------------------
class Listener : public ::testing::EmptyTestEventListener
{
public:
    void OnTestProgramStart(const ::testing::UnitTest& unit) override
    {
        results_.clear();
        checkStore().clear();
        const auto& sc = streamConfig();
        total_ = streaming() && sc.total > 0
                     ? sc.total
                     : static_cast<size_t>(unit.test_to_run_count());
        index_ = streaming() ? sc.indexBase : 0;
    }

    void OnTestStart(const ::testing::TestInfo& info) override
    {
        if (streaming())
        {
            std::cout.flush();
            writeStatus(std::string("S ") + info.test_suite_name() + "." +
                        info.name());
        }
    }

    void OnTestEnd(const ::testing::TestInfo& info) override
    {
        ++index_;
        const std::string key =
            std::string(info.test_suite_name()) + "." + info.name();
        const std::string name = info.name();
        const auto* result = info.result();
        const auto ms = result->elapsed_time();
        const TestStatus status = result->Skipped() ? TestStatus::SKIP
                                  : result->Failed() ? TestStatus::FAIL
                                                     : TestStatus::PASS;

        // Recorded value is stored as "name = value"; drop the redundant name.
        std::string value;
        auto it = valueStore().find(key);
        if (it != valueStore().end())
        {
            value = it->second;
            const std::string prefix = name + " = ";
            if (value.rfind(prefix, 0) == 0)
            {
                value = value.substr(prefix.size());
            }
        }

        std::string failMsg;
        std::string failFile;
        int failLine = 0;
        if (status == TestStatus::FAIL)
        {
            for (int i = 0; i < result->total_part_count(); ++i)
            {
                const auto& part = result->GetTestPartResult(i);
                if (part.failed())
                {
                    failFile = part.file_name() ? part.file_name() : "";
                    failLine = part.line_number();
                    failMsg = part.summary() ? part.summary() : "";
                    const auto nl = failMsg.find('\n');
                    if (nl != std::string::npos)
                    {
                        failMsg = failMsg.substr(0, nl);
                    }
                    break;
                }
            }
        }

        // Build the row string: [ n/N]  <sym>  name (event)   count   value
        const auto ckIt = checkStore().find(key);
        const bool hasChecks =
            ckIt != checkStore().end() && !ckIt->second.checks.empty();
        const TestChecks* checks = hasChecks ? &ckIt->second : nullptr;

        // Checks column (passed/total) replaces the per-test timing.
        std::string count;
        std::string disp;
        size_t passedChecks = 0;
        size_t failedChecks = 0;
        if (hasChecks)
        {
            size_t total = 0;
            for (const auto& c : checks->checks)
            {
                if (c.kind == CheckKind::INFO)
                {
                    continue;
                }
                ++total;
                if (c.status == CheckStatus::PASS)
                {
                    ++passedChecks;
                }
                else if (c.status == CheckStatus::FAIL)
                {
                    ++failedChecks;
                }
            }
            count = std::to_string(passedChecks) + "/" +
                    std::to_string(total);
            disp = ""; // per-assert detail is shown in the tree below
        }
        else
        {
            // No sub-checks: treat the whole test as a single assertion.
            count = status == TestStatus::PASS   ? "1/1"
                    : status == TestStatus::FAIL ? "0/1"
                                                 : "—";
            disp = value;
            if (disp.empty() && status == TestStatus::SKIP)
            {
                disp = "skipped";
            }
        }

        Row r{key,      name,     value,
              status,   ms,       failMsg,
              failFile, failLine, formatRow(index_, total_, status, name,
                                            count, disp),
              {}};
        // Show every test's checks as a tree (pass or fail).
        if (hasChecks)
        {
            r.treeLines = buildCheckTree(*checks, treeIndent(total_));
        }

        if (streaming())
        {
            const size_t width = streamConfig().width > 0
                                     ? streamConfig().width
                                     : streamBoxWidth();
            streamLine(r.rowText);
            for (const auto& t : r.treeLines)
            {
                streamLine(t);
            }
            streamRule(width);
            std::cout.flush();
            if (status == TestStatus::FAIL)
            {
                for (const auto& l :
                     failureLinesFor(name, checks, failFile, failLine, failMsg))
                {
                    writeStatus("F " + l);
                }
            }
            const char code = status == TestStatus::PASS   ? 'P'
                              : status == TestStatus::FAIL ? 'F'
                                                           : 'S';
            writeStatus(std::string("E ") + code + " " +
                        std::to_string(passedChecks) + " " +
                        std::to_string(failedChecks));
            return;
        }
        results_.push_back(r);
    }

    void OnTestProgramEnd(const ::testing::UnitTest& unit) override
    {
        if (streaming())
        {
            return; // the parent draws the footer, failures, and summary
        }
        size_t passedChecks = 0;
        size_t failedChecks = 0;
        for (const auto& r : results_)
        {
            const auto it = checkStore().find(r.key);
            if (it == checkStore().end())
            {
                continue;
            }
            for (const auto& c : it->second.checks)
            {
                if (c.kind == CheckKind::INFO)
                {
                    continue;
                }
                if (c.status == CheckStatus::PASS)
                {
                    ++passedChecks;
                }
                else if (c.status == CheckStatus::FAIL)
                {
                    ++failedChecks;
                }
            }
        }

        // --- Results box content ---
        std::vector<std::string> resLines;
        {
            const std::string crumb = resultsTitle().empty()
                                          ? std::string("All tests")
                                          : resultsTitle();
            const std::string count =
                std::to_string(total_) + (total_ == 1 ? " test" : " tests");
            resLines.push_back(" " + crumb + "   ·   " + count);
            resLines.push_back("");
            for (const auto& r : results_)
            {
                resLines.push_back(r.rowText);
                for (const auto& t : r.treeLines)
                {
                    resLines.push_back(t);
                }
            }
        }

        // --- Failures box content (only when something failed) ---
        std::vector<std::string> failLines;
        for (const auto& r : results_)
        {
            if (r.status != TestStatus::FAIL)
            {
                continue;
            }
            const auto it = checkStore().find(r.key);
            const auto lines = failureLinesFor(
                r.name, it == checkStore().end() ? nullptr : &it->second,
                r.failFile, r.failLine, r.failMsg);
            failLines.insert(failLines.end(), lines.begin(), lines.end());
        }

        std::cout << "\n";
        drawBoxW(resLines, fitWidth(resLines));
        drawFailuresAndSummary(
            failLines, failedChecks,
            summaryLines(static_cast<size_t>(unit.successful_test_count()),
                         static_cast<size_t>(unit.failed_test_count()),
                         static_cast<size_t>(unit.skipped_test_count()),
                         unit.elapsed_time(), passedChecks, failedChecks,
                         unit.Failed()));
    }

private:
    struct Row
    {
        std::string key;
        std::string name;
        std::string value;
        TestStatus status;
        long long ms;
        std::string failMsg;
        std::string failFile;
        int failLine;
        std::string rowText;
        std::vector<std::string> treeLines;
    };

    size_t total_ = 0;
    size_t index_ = 0;
    std::vector<Row> results_;
};

// ---------------------------------------------------------------------------
// Install the harness listener in place of gtest's default pretty printer so the
// "[ RUN ]/[ OK ]" lines are gone and output is all harness-format.
// ---------------------------------------------------------------------------
inline void installListener()
{
    auto& listeners = ::testing::UnitTest::GetInstance()->listeners();
    delete listeners.Release(listeners.default_result_printer());
    listeners.Append(new Listener());
}
} // namespace apitest
