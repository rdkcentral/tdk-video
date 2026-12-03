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

#include <optional>
#include <string>
#include <type_traits>

// The SDK changed the shape of Actions::Intent:
//   older builds : Intent::intent is the JSON text (std::string)
//   newer builds : Intent::intent is {action, optional context {source}}
// The helpers below read either shape, so the same tests build against both.
namespace actions_compat
{
// Type of Intent::intent, which is also what start() takes.
using IntentArg = decltype(Firebolt::Actions::Intent::intent);
constexpr bool kStructured = !std::is_same<IntentArg, std::string>::value;

// The action (newer SDK) or the JSON text (older SDK).
template <typename I>
auto actionText(const I& i, int) -> decltype(std::string(i.intent.action))
{
    return i.intent.action;
}
template <typename I>
std::string actionText(const I& i, ...)
{
    return i.intent;
}

// The context source, or "" when there is none (always "" on the older SDK).
template <typename I>
auto sourceText(const I& i, int) -> decltype(i.intent.context->source, std::string())
{
    if (i.intent.context && i.intent.context->source)
    {
        return *i.intent.context->source;
    }
    return std::string();
}
template <typename I>
std::string sourceText(const I&, ...)
{
    return std::string();
}

// True when the intent carries a context (always false on the older SDK).
template <typename I>
auto hasContext(const I& i, int) -> decltype(static_cast<bool>(i.intent.context))
{
    return static_cast<bool>(i.intent.context);
}
template <typename I>
bool hasContext(const I&, ...)
{
    return false;
}

// Builds what start() takes: the JSON text on the older SDK, an IntentData with
// action and optional source on the newer one.
template <typename Arg>
Arg makeIntent(const std::string& text, const std::string& action, const std::string& source)
{
    if constexpr (std::is_same<Arg, std::string>::value)
    {
        (void)action;
        (void)source;
        return text;
    }
    else
    {
        Arg arg;
        arg.action = action;
        if (!source.empty())
        {
            arg.context.emplace();
            arg.context->source = source;
        }
        return arg;
    }
}
} // namespace actions_compat

// Actions module fixture — shared accessor and helpers for the Actions API tests.
APITEST_FIXTURE(Actions)
{
protected:
    Firebolt::Actions::IActions& api()
    {
        return Firebolt::IFireboltAccessor::Instance().ActionsInterface();
    }

    // Cuts long text (an intent can be a large JSON document) for the report.
    static std::string shorten(const std::string& text, size_t maxLen = 80)
    {
        if (text.size() <= maxLen)
        {
            return text;
        }
        return text.substr(0, maxLen) + "... (" + std::to_string(text.size()) + " chars)";
    }
};
