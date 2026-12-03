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
// apitest.cpp — the framework runtime: argument parsing, the interactive
// menu, GoogleTest enumeration, and the initialize -> run -> terminate flow.
// main.cpp only lists the modules (ADD_MODULE) and calls apitest::run().
// -----------------------------------------------------------------------------

#include "test_framework.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <functional>
#include <iomanip>
#include <iostream>
#include <poll.h>
#include <set>
#include <signal.h>
#include <spawn.h>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

extern char** environ;

namespace apitest
{
std::vector<std::string> testsOfSuite(const std::string& suite)
{
    std::vector<std::string> out;
    auto* unit = ::testing::UnitTest::GetInstance();
    for (int i = 0; i < unit->total_test_suite_count(); ++i)
    {
        const auto* ts = unit->GetTestSuite(i);
        if (suite == ts->name())
        {
            for (int j = 0; j < ts->total_test_count(); ++j)
            {
                out.push_back(ts->GetTestInfo(j)->name());
            }
        }
    }
    return out;
}

namespace
{
std::vector<std::string> splitCsv(const std::string& s)
{
    std::vector<std::string> out;
    std::string cur;
    std::istringstream is(s);
    while (std::getline(is, cur, ','))
    {
        const auto b = cur.find_first_not_of(" \t");
        if (b == std::string::npos)
        {
            continue;
        }
        const auto e = cur.find_last_not_of(" \t");
        out.push_back(cur.substr(b, e - b + 1));
    }
    return out;
}

std::string trim(const std::string& s)
{
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos)
    {
        return {};
    }
    const auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// Parse a non-negative integer; returns -1 if the whole string is not a number.
int toInt(const std::string& s)
{
    if (s.empty())
    {
        return -1;
    }
    for (const char c : s)
    {
        if (c < '0' || c > '9')
        {
            return -1;
        }
    }
    return std::stoi(s);
}

void printModules(std::ostream& os)
{
    os << "Available modules (use --module=<name>):\n";
    for (const auto& m : Registry::instance().modules())
    {
        os << "  " << m << "\n";
    }
}

// Union filter over every added module ("A.*:B.*:...").
std::string allModulesFilter()
{
    std::string f;
    for (const auto& m : Registry::instance().modules())
    {
        f += (f.empty() ? "" : ":") + m + ".*";
    }
    return f;
}

// Compose a gtest filter from --module / --test, validating module names.
bool buildFilter(const std::vector<std::string>& mods,
                 const std::vector<std::string>& tests, std::string& out)
{
    for (const auto& m : mods)
    {
        if (!Registry::instance().has(m))
        {
            std::cerr << "Unknown module: '" << m
                      << "'. Use --list to see available modules.\n";
            return false;
        }
    }
    std::vector<std::string> pats;
    if (tests.empty())
    {
        for (const auto& m : mods)
        {
            pats.push_back(m + ".*");
        }
    }
    else if (mods.empty())
    {
        for (const auto& t : tests)
        {
            pats.push_back("*." + t);
        }
    }
    else
    {
        for (const auto& m : mods)
        {
            for (const auto& t : tests)
            {
                pats.push_back(m + "." + t);
            }
        }
    }
    for (size_t i = 0; i < pats.size(); ++i)
    {
        out += (i ? ":" : "") + pats[i];
    }
    return true;
}

// --- vanishing menu rendering ----------------------------------------------
// Each menu prints a block of lines, reads a choice, then erases exactly those
// lines (cursor-up + clear-to-end) so the menu disappears in place. Only the
// compact confirmation lines and the test results remain in the scrollback.

// Move up n lines and clear to end of screen (erases a just-printed block).
void eraseLines(int n)
{
    if (isTty() && n > 0)
    {
        std::cout << "\033[" << n << "A\033[J" << std::flush;
    }
}

// Selection box: Suite only, or Suite + Test. A single-content box is 3 terminal
// lines (so erase 3 to replace the Suite box with the combined one).
void drawSuiteBox(const std::string& suite)
{
    drawBox({" ✓ Suite  " + suite});
}

void drawSelectionBox(const std::string& suite, const std::string& test)
{
    drawBox({" ✓ Suite  " + suite, " ✓ Test   " + test});
}

// Print the rows, read a choice, erase the block, return the trimmed input
// (validated against 'valid'; invalid input redraws with a hint).
std::string pick(const std::vector<std::string>& rows, const std::string& prompt,
                 const std::vector<std::string>& valid)
{
    std::string hint;
    for (;;)
    {
        int n = 0;
        for (const auto& r : rows)
        {
            std::cout << r << "\n";
            ++n;
        }
        if (!hint.empty())
        {
            std::cout << "  \033[31m" << hint << "\033[0m\n";
            ++n;
        }
        std::cout << "  " << prompt << " \033[36m❯\033[0m " << std::flush;

        std::string in;
        if (!std::getline(std::cin, in))
        {
            std::cout << "\n";
            return "q";
        }
        in = trim(in);
        eraseLines(n + 1); // the rows (+ hint) and the prompt line
        if (std::find(valid.begin(), valid.end(), in) != valid.end())
        {
            return in;
        }
        hint = "Invalid choice '" + in + "'. Try again.";
    }
}

// Suite menu -> "q" or a 1-based index string.
std::string pickSuite()
{
    const auto& mods = Registry::instance().modules();
    std::vector<std::string> rows;
    std::vector<std::string> valid;
    rows.push_back("");
    rows.push_back("  Test suites");
    rows.push_back("  " + repeatU("─", 11));
    for (size_t i = 0; i < mods.size(); ++i)
    {
        const size_t n = testsOfSuite(mods[i]).size();
        std::ostringstream r;
        r << "  " << std::right << std::setw(2) << (i + 1) << "  " << std::left
          << std::setw(14) << mods[i] << std::right << std::setw(2) << n
          << " test" << (n == 1 ? "" : "s");
        rows.push_back(r.str());
        valid.push_back(std::to_string(i + 1));
    }
    rows.push_back("");
    rows.push_back("  q  quit");
    valid.push_back("q");
    return pick(rows, "Select suite", valid);
}

// API menu -> "q", "b", "0" (run all), or a 1-based index string.
std::string pickApi(const std::string& suite,
                    const std::vector<std::string>& tests)
{
    std::vector<std::string> rows;
    std::vector<std::string> valid;
    const std::string title = suite + "  ›  API tests";
    rows.push_back("");
    rows.push_back("  " + title);
    rows.push_back("  " + repeatU("─", visLen(title)));
    rows.push_back("   0  ▶ Run all");
    valid.push_back("0");
    size_t nameW = 0;
    for (const auto& t : tests)
    {
        nameW = std::max(nameW, visLen(t));
    }
    for (size_t i = 0; i < tests.size(); ++i)
    {
        std::ostringstream r;
        r << "  " << std::right << std::setw(2) << (i + 1) << "  " << tests[i];
        if (isEvent(tests[i]))
        {
            r << std::string(nameW - visLen(tests[i]) + 2, ' ') << "(event)";
        }
        rows.push_back(r.str());
        valid.push_back(std::to_string(i + 1));
    }
    rows.push_back("");
    rows.push_back("  b  back     q  quit");
    valid.push_back("b");
    valid.push_back("q");
    return pick(rows, "Select API", valid);
}

bool wildcardMatch(const std::string& pattern, const std::string& value)
{
    size_t p = 0;
    size_t v = 0;
    size_t star = std::string::npos;
    size_t retry = 0;
    while (v < value.size())
    {
        if (p < pattern.size() &&
            (pattern[p] == '?' || pattern[p] == value[v]))
        {
            ++p;
            ++v;
        }
        else if (p < pattern.size() && pattern[p] == '*')
        {
            star = p++;
            retry = v;
        }
        else if (star != std::string::npos)
        {
            p = star + 1;
            v = ++retry;
        }
        else
        {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == '*')
    {
        ++p;
    }
    return p == pattern.size();
}

bool matchesAnyPattern(const std::string& patterns, const std::string& test)
{
    std::istringstream input(patterns.empty() ? "*" : patterns);
    std::string pattern;
    while (std::getline(input, pattern, ':'))
    {
        if (wildcardMatch(pattern, test))
        {
            return true;
        }
    }
    return false;
}

bool matchesGtestFilter(const std::string& filter, const std::string& test)
{
    const auto separator = filter.find('-');
    const std::string positive = filter.substr(0, separator);
    if (!matchesAnyPattern(positive, test))
    {
        return false;
    }
    if (separator == std::string::npos)
    {
        return true;
    }
    const std::string negative = filter.substr(separator + 1);
    return negative.empty() || !matchesAnyPattern(negative, test);
}

std::vector<std::string> selectedTests(const std::string& filter)
{
    std::vector<std::string> selected;
    for (const auto& suite : Registry::instance().modules())
    {
        for (const auto& test : testsOfSuite(suite))
        {
            const std::string fullName = suite + "." + test;
            if (matchesGtestFilter(filter, fullName))
            {
                selected.push_back(fullName);
            }
        }
    }
    return selected;
}

const char* signalName(int signal)
{
    switch (signal)
    {
    case SIGSEGV:
        return "SIGSEGV (segmentation fault)";
    case SIGABRT:
        return "SIGABRT (abort)";
    case SIGBUS:
        return "SIGBUS (bus error)";
    case SIGILL:
        return "SIGILL (illegal instruction)";
    case SIGFPE:
        return "SIGFPE (arithmetic exception)";
    default:
        return "fatal signal";
    }
}

// A test (or a worker's pre/post-requisites) that sends no progress for this
// long is treated as hung: the worker is killed and the run continues.
constexpr int kTestTimeoutSec = 20;

// Worker exit code when its backend could not initialize.
constexpr int kWorkerInitFailed = 3;

struct RunTally
{
    size_t passed = 0;
    size_t failed = 0;
    size_t skipped = 0;
    size_t passedChecks = 0;
    size_t failedChecks = 0;
    std::vector<std::string> failLines;
};

struct WorkerOutcome
{
    std::vector<std::string> finished; // tests that reported an end
    std::string current;               // test started but never finished
    bool started = false;              // reported at least one test start
    bool spawnFailed = false;
    bool timedOut = false;
    int status = 0; // waitpid status
    std::vector<std::string> stderrTail;
};

std::string joinTests(const std::vector<std::string>& tests)
{
    std::string out;
    for (const auto& t : tests)
    {
        out += (out.empty() ? "" : ":") + t;
    }
    return out;
}

std::string testName(const std::string& key)
{
    const auto dot = key.find('.');
    return dot == std::string::npos ? key : key.substr(dot + 1);
}

// Why a worker stopped, for reports. Empty when it exited normally.
std::string abnormalReason(const WorkerOutcome& w, bool anyExitIsAbnormal)
{
    if (w.timedOut)
    {
        return "hung: no response for " + std::to_string(kTestTimeoutSec) +
               " s, killed";
    }
    if (WIFSIGNALED(w.status))
    {
        const int sig = WTERMSIG(w.status);
        return std::string("terminated by ") + signalName(sig) + " [" +
               std::to_string(sig) + "]";
    }
    if (WIFEXITED(w.status))
    {
        const int code = WEXITSTATUS(w.status);
        if (code == 127)
        {
            return "dynamic symbol lookup failed (exit 127)";
        }
        if (code == 126)
        {
            return "worker could not be executed (exit 126)";
        }
        if (code == kWorkerInitFailed)
        {
            return "pre-requisites failed in worker";
        }
        if (anyExitIsAbnormal)
        {
            return "exited unexpectedly with code " + std::to_string(code);
        }
        return {};
    }
    return "ended without a normal exit status";
}

void keepTail(std::vector<std::string>& tail, const std::string& line)
{
    if (trim(line).empty())
    {
        return;
    }
    tail.push_back(line);
    if (tail.size() > 3)
    {
        tail.erase(tail.begin());
    }
}

// Spawn one worker that runs 'tests' on a single connection, and follow its
// progress until it exits, crashes, or hangs.
WorkerOutcome runWorker(const char* executable,
                        const std::vector<std::string>& tests, size_t indexBase,
                        size_t total, size_t width, RunTally& tally)
{
    WorkerOutcome w;
    int statusPipe[2];
    int errPipe[2];
    if (pipe(statusPipe) != 0)
    {
        w.spawnFailed = true;
        return w;
    }
    if (pipe(errPipe) != 0)
    {
        close(statusPipe[0]);
        close(statusPipe[1]);
        w.spawnFailed = true;
        return w;
    }
    // The worker inherits only the write ends.
    fcntl(statusPipe[0], F_SETFD, FD_CLOEXEC);
    fcntl(errPipe[0], F_SETFD, FD_CLOEXEC);

    std::vector<std::string> argStorage{
        executable,
        "--apitest-worker",
        "--apitest-status-fd=" + std::to_string(statusPipe[1]),
        "--apitest-index-base=" + std::to_string(indexBase),
        "--apitest-total=" + std::to_string(total),
        "--apitest-width=" + std::to_string(width),
        "--gtest_filter=" + joinTests(tests),
    };
    if (!configPath().empty())
    {
        argStorage.push_back("--config=" + configPath());
    }
    std::vector<char*> args;
    for (auto& a : argStorage)
    {
        args.push_back(a.data());
    }
    args.push_back(nullptr);

    // Capture the worker's stderr so loader/crash messages are reported inside
    // the results instead of breaking the box on screen.
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, errPipe[1], STDERR_FILENO);
    posix_spawn_file_actions_addclose(&actions, errPipe[1]);

    std::cout.flush();
    std::cerr.flush();
    pid_t pid = -1;
    const int spawnError = posix_spawnp(&pid, executable, &actions, nullptr,
                                        args.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    close(statusPipe[1]);
    close(errPipe[1]);
    if (spawnError != 0)
    {
        close(statusPipe[0]);
        close(errPipe[0]);
        w.spawnFailed = true;
        w.stderrTail.push_back("posix_spawnp error " +
                               std::to_string(spawnError));
        return w;
    }

    using Clock = std::chrono::steady_clock;
    auto deadline = Clock::now() + std::chrono::seconds(kTestTimeoutSec);
    std::string statusBuf;
    std::string errBuf;
    bool statusOpen = true;
    bool errOpen = true;

    const auto handleStatus = [&](const std::string& line) {
        if (line.size() < 2)
        {
            return;
        }
        const std::string body = line.substr(2);
        switch (line[0])
        {
        case 'S':
            w.current = body;
            w.started = true;
            break;
        case 'F':
            tally.failLines.push_back(body);
            break;
        case 'E':
        {
            std::istringstream is(body);
            char code = 'P';
            size_t pc = 0;
            size_t fc = 0;
            is >> code >> pc >> fc;
            (code == 'P' ? tally.passed
                         : code == 'F' ? tally.failed : tally.skipped)++;
            tally.passedChecks += pc;
            tally.failedChecks += fc;
            if (!w.current.empty())
            {
                w.finished.push_back(w.current);
            }
            w.current.clear();
            break;
        }
        default:
            break;
        }
        deadline = Clock::now() + std::chrono::seconds(kTestTimeoutSec);
    };

    const auto drain = [](int fd, std::string& buf, bool& open,
                          const std::function<void(const std::string&)>& on) {
        char chunk[4096];
        const ssize_t n = read(fd, chunk, sizeof(chunk));
        if (n < 0 && errno == EINTR)
        {
            return;
        }
        if (n <= 0)
        {
            open = false;
            if (!buf.empty())
            {
                on(buf);
                buf.clear();
            }
            return;
        }
        buf.append(chunk, static_cast<size_t>(n));
        size_t nl;
        while ((nl = buf.find('\n')) != std::string::npos)
        {
            on(buf.substr(0, nl));
            buf.erase(0, nl + 1);
        }
    };

    while (statusOpen || errOpen)
    {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                              deadline - Clock::now())
                              .count();
        if (left <= 0)
        {
            kill(pid, SIGKILL);
            w.timedOut = true;
            break;
        }
        pollfd fds[2];
        nfds_t n = 0;
        if (statusOpen)
        {
            fds[n++] = {statusPipe[0], POLLIN, 0};
        }
        if (errOpen)
        {
            fds[n++] = {errPipe[0], POLLIN, 0};
        }
        const int pr = poll(fds, n, static_cast<int>(left));
        if (pr < 0 && errno != EINTR)
        {
            kill(pid, SIGKILL);
            break;
        }
        for (nfds_t i = 0; pr > 0 && i < n; ++i)
        {
            if (fds[i].revents == 0)
            {
                continue;
            }
            if (fds[i].fd == statusPipe[0])
            {
                drain(statusPipe[0], statusBuf, statusOpen, handleStatus);
            }
            else
            {
                drain(errPipe[0], errBuf, errOpen, [&](const std::string& l) {
                    keepTail(w.stderrTail, l);
                });
            }
        }
    }
    close(statusPipe[0]);
    close(errPipe[0]);

    while (waitpid(pid, &w.status, 0) < 0 && errno == EINTR)
    {
    }
    return w;
}

// Report a test whose worker died or hung as a failed row in the results box.
void reportLostTest(const std::string& key, size_t index, size_t total,
                    size_t width, const std::string& reason,
                    const std::vector<std::string>& stderrTail, bool timedOut,
                    RunTally& tally)
{
    const std::string name = testName(key);
    TestChecks tc;
    Check crash;
    crash.name = timedOut ? "timeout" : "crash";
    crash.status = CheckStatus::FAIL;
    crash.kind = CheckKind::ASSERT;
    crash.detail = reason;
    tc.checks.push_back(crash);
    for (const auto& line : stderrTail)
    {
        Check info;
        info.name = "stderr";
        info.status = CheckStatus::PASS;
        info.kind = CheckKind::INFO;
        info.detail = trim(line);
        tc.checks.push_back(info);
    }

    streamLine(formatRow(index, total, TestStatus::FAIL, name, "0/1", ""));
    for (const auto& t : buildCheckTree(tc, treeIndent(total)))
    {
        streamLine(t);
    }
    streamRule(width);
    std::cout.flush();

    auto lines = failureLinesFor(name, &tc, "", 0, "");
    if (!lines.empty() && lines.back().empty())
    {
        lines.pop_back();
    }
    for (const auto& l : stderrTail)
    {
        lines.push_back("    stderr    " + trim(l));
    }
    lines.push_back("");
    tally.failLines.insert(tally.failLines.end(), lines.begin(), lines.end());
    ++tally.failed;
    ++tally.failedChecks;
}

// Run 'tests' crash-isolated: one worker process runs them all on a single
// connection; if it crashes or hangs, the running test is reported as failed
// and a fresh worker (new pre-requisites) continues with the rest.
int runTestsIsolated(const char* executable,
                     const std::vector<std::string>& tests,
                     const std::string& title)
{
    const size_t total = tests.size();
    const size_t width = streamBoxWidth();
    const auto start = std::chrono::steady_clock::now();
    RunTally tally;
    std::set<std::string> done;

    std::cout << "\n";
    streamLine(" " + title + "   ·   " + std::to_string(total) +
               (total == 1 ? " test" : " tests"));
    streamRule(width);
    std::cout.flush();

    bool firstWorker = true;
    while (done.size() < total)
    {
        std::vector<std::string> remaining;
        for (const auto& t : tests)
        {
            if (done.count(t) == 0)
            {
                remaining.push_back(t);
            }
        }
        if (!firstWorker)
        {
            streamLine("  ↻  Worker restarted after crash, reconnecting…");
            streamRule(width);
            std::cout.flush();
        }
        firstWorker = false;

        const WorkerOutcome w =
            runWorker(executable, remaining, done.size(), total, width, tally);
        for (const auto& f : w.finished)
        {
            done.insert(f);
        }

        if (!w.spawnFailed && !w.current.empty())
        {
            // Died or hung inside a test: blame it, then respawn for the rest.
            reportLostTest(w.current, done.size() + 1, total, width,
                           abnormalReason(w, true), w.stderrTail, w.timedOut,
                           tally);
            done.insert(w.current);
            continue;
        }

        if (w.spawnFailed || !w.started)
        {
            // Never reached the first test (spawn or pre-requisites failed):
            // respawning would fail the same way, so fail what is left.
            const std::string reason =
                w.spawnFailed ? std::string("could not start worker process")
                              : abnormalReason(w, true);
            for (const auto& t : remaining)
            {
                if (done.count(t) == 0)
                {
                    reportLostTest(t, done.size() + 1, total, width, reason,
                                   w.stderrTail, false, tally);
                    done.insert(t);
                }
            }
            break;
        }

        const std::string after = abnormalReason(w, false);
        if (!after.empty())
        {
            streamLine("  ⚠  Worker " + after + " after its last test");
            streamRule(width);
            ++tally.failed;
        }
        if (w.finished.empty())
        {
            break; // no progress; avoid respawning forever
        }
    }

    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start)
                        .count();
    const bool failed = tally.failed > 0;
    drawFailuresAndSummary(tally.failLines, tally.failedChecks,
                           summaryLines(tally.passed, tally.failed,
                                        tally.skipped, ms, tally.passedChecks,
                                        tally.failedChecks, failed));
    std::cout.flush();
    return failed ? 1 : 0;
}
} // namespace

int run(int argc, char** argv)
{
    // Split our flags from gtest's; keep unknown args for gtest.
    std::vector<std::string> moduleSel;
    std::vector<std::string> testSel;
    std::vector<char*> pass;
    pass.push_back(argv[0]);
    bool wantList = false;
    bool wantAll = false;
    bool wantMenu = false;
    bool userFilter = false;
    bool listTests = false;
    bool hasSelection = false;
    bool workerMode = false;
    bool skipPostCheck = false;
    std::string configFile;

    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--config" || a == "-c")
        {
            if (i + 1 >= argc)
            {
                logln("ERR ", "--config needs a file path (e.g. --config "
                              "platform.yaml).");
                return 2;
            }
            configFile = argv[++i];
            continue;
        }
        if (a.rfind("--config=", 0) == 0)
        {
            configFile = a.substr(std::string("--config=").size());
            continue;
        }
        if (a == "--skip-post-check")
        {
            skipPostCheck = true;
            continue;
        }
        if (a == "--apitest-worker")
        {
            workerMode = true;
            continue;
        }
        if (a.rfind("--apitest-", 0) == 0)
        {
            const auto eq = a.find('=');
            const std::string key = a.substr(0, eq);
            const size_t value =
                eq == std::string::npos
                    ? 0
                    : static_cast<size_t>(std::strtoul(a.c_str() + eq + 1,
                                                       nullptr, 10));
            auto& sc = streamConfig();
            if (key == "--apitest-status-fd")
            {
                sc.statusFd = static_cast<int>(value);
            }
            else if (key == "--apitest-index-base")
            {
                sc.indexBase = value;
            }
            else if (key == "--apitest-total")
            {
                sc.total = value;
            }
            else if (key == "--apitest-width")
            {
                sc.width = value;
            }
            continue;
        }
        if (a == "--list" || a == "-l")
        {
            wantList = true;
            continue;
        }
        if (a == "--all" || a == "-a")
        {
            wantAll = true;
            continue;
        }
        if (a == "--menu" || a == "-i")
        {
            wantMenu = true;
            continue;
        }
        if (a.rfind("--gtest_filter", 0) == 0)
        {
            userFilter = true;
            hasSelection = true;
            pass.push_back(argv[i]);
            continue;
        }
        if (a == "--gtest_list_tests")
        {
            listTests = true;
            pass.push_back(argv[i]);
            continue;
        }
        if (a.rfind("--module=", 0) == 0)
        {
            for (auto& m : splitCsv(a.substr(std::string("--module=").size())))
            {
                moduleSel.push_back(m);
            }
            hasSelection = true;
            continue;
        }
        if (a.rfind("--test=", 0) == 0)
        {
            for (auto& t : splitCsv(a.substr(std::string("--test=").size())))
            {
                testSel.push_back(t);
            }
            hasSelection = true;
            continue;
        }
        pass.push_back(argv[i]);
    }

    int newArgc = static_cast<int>(pass.size());
    pass.push_back(nullptr);
    ::testing::InitGoogleTest(&newArgc, pass.data());

    if (!configFile.empty())
    {
        std::string configError;
        if (!loadConfig(configFile, configError))
        {
            logln("ERR ", "Config error: " + configError);
            return 2;
        }
    }
    if (wantList)
    {
        printModules(std::cout);
        return 0;
    }
    if (listTests)
    {
        return RUN_ALL_TESTS();
    }
    if (Registry::instance().modules().empty())
    {
        logln("ERR ", "No modules added. Call ADD_MODULE(<Fixture>) in main().");
        return 2;
    }

    // Resolve a direct --module/--test selection up front (fail fast on typos).
    std::string directFilter;
    if (!userFilter && hasSelection && !buildFilter(moduleSel, testSel, directFilter))
    {
        return 2;
    }

    // Interactive menu is the default: it runs unless a selection was given
    // (--module/--test/--gtest_filter) or a full run was requested (--all).
    // --menu forces it even alongside other flags. This does NOT depend on a
    // TTY; on a non-interactive stdin the menu reads EOF and exits cleanly, so
    // use --all (or --module=...) for scripted/CI runs.
    const bool interactive =
        !workerMode && (wantMenu || (!hasSelection && !wantAll));

    installListener();
    IBackend* backend = apitest::backend();
    if (backend == nullptr)
    {
        logln("ERR ", "No backend registered. Link an apitest::IBackend "
                      "implementation.");
        return 2;
    }
    appTag() = backend->testModule();

    if (workerMode)
    {
        // Crash-isolated worker: the parent already ran the sanity test, so
        // connect and disconnect silently here.
        if (!userFilter)
        {
            ::testing::GTEST_FLAG(filter) =
                directFilter.empty() ? allModulesFilter() : directFilter;
        }
        if (!backend->initialize())
        {
            return kWorkerInitFailed;
        }
        const int workerRc = RUN_ALL_TESTS();
        std::cout.flush();
        backend->terminate();
        return workerRc;
    }

    // Sanity test: the backend must initialize AND terminate cleanly before
    // anything else runs. The connection is dropped again straight away; the
    // worker processes make their own.
    const bool initialized = backend->initialize();
    const auto initializeDetails = backend->initializeDetails();
    const bool terminated = backend->terminate();
    const bool terminateOk = terminated || skipPostCheck;
    const auto verdict = [](bool ok) { return ok ? "SUCCESS" : "FAILURE"; };
    std::cout << "\n";
    std::vector<std::string> sanityLines{
        " Sanity Test",
        " TEST MODULE  - " + std::string(backend->testModule()),
        " INITIALIZE   - " + std::string(backend->initializeStepName()) +
            "  [" + verdict(initialized) + "]"};
    for (const auto& detail : initializeDetails)
    {
        sanityLines.push_back(" " + detail);
    }
    sanityLines.push_back(
        " TERMINATE    - " + std::string(backend->terminateStepName()) +
        "  [" +
        (terminated ? "SUCCESS"
                    : skipPostCheck ? "FAILURE (ignored)" : "FAILURE") +
        "]");
    sanityLines.push_back(std::string(" SANITY       - ") +
                          verdict(initialized && terminateOk));
    drawBox(sanityLines);

    if (!initialized || !terminateOk)
    {
        logln("ERR ", std::string("Sanity test failed (") +
                          (!initialized ? "initialize" : "terminate") +
                          "). Exiting without running tests or displaying "
                          "the menu." +
                          (initialized ? " Use --skip-post-check to ignore "
                                         "terminate failures."
                                       : ""));
        return 1;
    }

    int rc = 0;
    if (interactive)
    {
        const auto& mods = Registry::instance().modules();
        bool ranAny = false;
        bool quit = false;
        while (!quit) // suite selection
        {
            const std::string s = pickSuite();
            if (s == "q")
            {
                break;
            }
            const std::string suite =
                mods[static_cast<size_t>(std::stoi(s)) - 1];
            const auto tests = testsOfSuite(suite);

            for (;;) // API selection
            {
                // Show the Suite box above the API menu; it expands to add the
                // Test line once an API is chosen.
                std::cout << "\n";
                drawSuiteBox(suite);
                const std::string a = pickApi(suite, tests);
                if (a == "q")
                {
                    eraseLines(3); // remove the Suite box
                    quit = true;
                    break;
                }
                if (a == "b")
                {
                    eraseLines(3); // remove the Suite box, back to suite menu
                    break;
                }

                std::string label;
                std::string filter;
                if (a == "0")
                {
                    label = "Run all";
                    filter = suite + ".*";
                    resultsTitle() = suite + "  ›  Run all";
                }
                else
                {
                    const size_t ti = static_cast<size_t>(std::stoi(a)) - 1;
                    label = tests[ti];
                    filter = suite + "." + tests[ti];
                    resultsTitle() = suite + "  ›  " + tests[ti];
                }
                // Expand the Suite box into the combined Suite + Test box.
                eraseLines(3);
                drawSelectionBox(suite, label);

                rc |= runTestsIsolated(argv[0], selectedTests(filter),
                                       resultsTitle());
                ranAny = true;

                bool showSuites = false;
                for (;;)
                {
                    std::cout << "\n  m  menu     b  back     q  quit  "
                                 "\033[36m❯\033[0m "
                              << std::flush;
                    std::string ack;
                    if (!std::getline(std::cin, ack))
                    {
                        std::cout << "\n";
                        quit = true;
                        break;
                    }

                    eraseLines(1);
                    ack = trim(ack);
                    if (ack == "q" || ack == "Q")
                    {
                        quit = true;
                        break;
                    }
                    if (ack == "m" || ack == "M")
                    {
                        showSuites = true;
                        break;
                    }
                    if (ack == "b" || ack == "B")
                    {
                        break;
                    }
                }
                if (quit || showSuites)
                {
                    break;
                }
            }
        }
        if (!ranAny && !isTty())
        {
            logln("INFO", "No input read (stdin is not interactive). Use "
                          "--all, or --module=<Name> [--test=<api>], for "
                          "scripted runs.");
        }
    }
    else
    {
        if (!userFilter)
        {
            ::testing::GTEST_FLAG(filter) =
                directFilter.empty() ? allModulesFilter() : directFilter;
        }
        const std::string selectedFilter = ::testing::GTEST_FLAG(filter);
        const auto tests = selectedTests(selectedFilter);
        if (tests.empty())
        {
            logln("INFO", "No tests matched filter '" + selectedFilter + "'.");
        }
        else
        {
            if (resultsTitle().empty())
            {
                resultsTitle() = moduleSel.size() == 1 && testSel.empty()
                                     ? moduleSel.front() + "  ›  Run all"
                                     : std::string("All tests");
            }
            rc = runTestsIsolated(argv[0], tests, resultsTitle());
        }
    }

    // Sanity test already verified initialize/terminate; nothing left to tear down.
    return rc;
}
} // namespace apitest
