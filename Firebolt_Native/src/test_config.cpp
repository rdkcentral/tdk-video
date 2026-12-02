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

#include "test_config.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <utility>

namespace apitest
{
namespace
{
using Table = std::map<std::string, std::map<std::string, std::string>>;

Table& table()
{
    static Table t;
    return t;
}

std::string& pathStore()
{
    static std::string p;
    return p;
}

std::string lower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::string trimmed(const std::string& s)
{
    const auto first = s.find_first_not_of(" \t");
    if (first == std::string::npos)
    {
        return {};
    }
    const auto last = s.find_last_not_of(" \t");
    return s.substr(first, last - first + 1);
}

// Drop a trailing "# comment" (a '#' at line start or after whitespace, and
// not inside quotes).
std::string stripComment(const std::string& s)
{
    char quote = 0;
    for (size_t i = 0; i < s.size(); ++i)
    {
        const char c = s[i];
        if (quote != 0)
        {
            if (c == quote)
            {
                quote = 0;
            }
        }
        else if (c == '"' || c == '\'')
        {
            quote = c;
        }
        else if (c == '#' &&
                 (i == 0 || std::isspace(static_cast<unsigned char>(s[i - 1])) != 0))
        {
            return s.substr(0, i);
        }
    }
    return s;
}

std::string unquote(const std::string& v)
{
    if (v.size() >= 2 && ((v.front() == '"' && v.back() == '"') ||
                          (v.front() == '\'' && v.back() == '\'')))
    {
        return v.substr(1, v.size() - 2);
    }
    return v;
}
} // namespace

bool loadConfig(const std::string& path, std::string& error)
{
    std::ifstream in(path);
    if (!in)
    {
        error = "cannot open config file '" + path + "'";
        return false;
    }

    Table parsed;
    std::string section;
    bool haveSection = false;
    size_t lineNo = 0;
    std::string line;

    const auto fail = [&](const std::string& why) {
        error = path + ":" + std::to_string(lineNo) + ": " + why;
        return false;
    };

    while (std::getline(in, line))
    {
        ++lineNo;
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        const std::string body = stripComment(line);
        const std::string content = trimmed(body);
        if (content.empty() || content == "---")
        {
            continue;
        }

        size_t indent = 0;
        while (indent < body.size() && (body[indent] == ' ' || body[indent] == '\t'))
        {
            if (body[indent] == '\t')
            {
                return fail("tabs are not allowed for indentation");
            }
            ++indent;
        }

        std::string entry = content;
        if (indent > 0)
        {
            while (entry.rfind("- ", 0) == 0)
            {
                entry = trimmed(entry.substr(2));
            }
        }
        else if (entry.rfind("- ", 0) == 0)
        {
            return fail("list item outside a section");
        }

        const auto colon = entry.find(':');
        if (colon == std::string::npos)
        {
            return fail("expected 'key: value'");
        }
        const std::string key = trimmed(entry.substr(0, colon));
        const std::string raw = trimmed(entry.substr(colon + 1));
        if (key.empty())
        {
            return fail("missing key before ':'");
        }

        if (indent == 0)
        {
            if (raw.empty())
            {
                section = lower(key);
                haveSection = true;
                parsed[section];
            }
            else
            {
                parsed[""][lower(key)] = unquote(raw);
                haveSection = false;
            }
        }
        else
        {
            if (!haveSection)
            {
                return fail("indented entry without a section above it");
            }
            if (raw.empty())
            {
                return fail("nested sections are not supported (key '" + key +
                            "' has no value)");
            }
            parsed[section][lower(key)] = unquote(raw);
        }
    }

    table() = std::move(parsed);
    pathStore() = path;
    return true;
}

const std::string& configPath()
{
    return pathStore();
}

bool hasConfig(const std::string& section, const std::string& key)
{
    const auto s = table().find(lower(section));
    return s != table().end() && s->second.count(lower(key)) != 0;
}

std::string config(const std::string& section, const std::string& key,
                   const std::string& fallback)
{
    const auto s = table().find(lower(section));
    if (s == table().end())
    {
        return fallback;
    }
    const auto k = s->second.find(lower(key));
    return k == s->second.end() ? fallback : k->second;
}

} // namespace apitest
