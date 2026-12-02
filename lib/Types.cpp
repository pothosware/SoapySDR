// Copyright (c) 2014-2017 Josh Blum
//                    2021 Nicholas Corgan
// SPDX-License-Identifier: BSL-1.0

#include <SoapySDR/Types.hpp>
#include <algorithm>
#include <cctype>

static bool isSpace(const char ch)
{
    return std::isspace(static_cast<unsigned char>(ch)) != 0;
}

static std::string trim(const std::string &s)
{
    size_t first = 0, last = s.size();
    while (first < last && isSpace(s[first])) first++;
    while (last > first && isSpace(s[last-1])) last--;
    return s.substr(first, last-first);
}

//! Parse a double-quoted value starting at the quote; return false if it is not terminated.
static bool parseQuoted(const std::string &markup, size_t &i, std::string &val)
{
    std::string out;
    for (size_t j = i+1; j < markup.size(); j++)
    {
        const char ch = markup[j];
        if (ch == '"')
        {
            val = out;
            i = j+1;
            return true;
        }
        if (ch == '\\' && j+1 < markup.size() && (markup[j+1] == '"' || markup[j+1] == '\\')) out += markup[++j];
        else out += ch;
    }
    return false;
}

//! Parse a value up to the next separator; a value starting with a quote may contain separators.
static std::string parseValue(const std::string &markup, size_t &i)
{
    size_t start = i;
    while (start < markup.size() && isSpace(markup[start])) start++;

    std::string val;
    if (start < markup.size() && markup[start] == '"' && parseQuoted(markup, start, val))
    {
        //keep any text between the closing quote and the separator
        const size_t comma = std::min(markup.find(',', start), markup.size());
        val += trim(markup.substr(start, comma-start));
        i = comma;
        return val;
    }

    const size_t comma = std::min(markup.find(',', i), markup.size());
    val = trim(markup.substr(i, comma-i));
    i = comma;
    return val;
}

SoapySDR::Kwargs SoapySDR::KwargsFromString(const std::string &markup)
{
    SoapySDR::Kwargs kwargs;

    size_t i = 0;
    while (i < markup.size())
    {
        std::string key, val;
        while (i < markup.size() && markup[i] != '=' && markup[i] != ',') key += markup[i++];
        if (i < markup.size() && markup[i] == '=') val = parseValue(markup, ++i);
        i++; //skip the separator

        key = trim(key);
        if (!key.empty()) kwargs[key] = val;
    }

    return kwargs;
}

//! Quote values that would not otherwise parse back to the same string.
static std::string toMarkupValue(const std::string &val)
{
    const bool needsQuotes = val.find(',') != std::string::npos ||
        (!val.empty() && (val.front() == '"' || isSpace(val.front()) || isSpace(val.back())));
    if (!needsQuotes) return val;

    std::string out = "\"";
    for (const char ch : val)
    {
        if (ch == '"' || ch == '\\') out += '\\';
        out += ch;
    }
    return out + "\"";
}

std::string SoapySDR::KwargsToString(const SoapySDR::Kwargs &args)
{
    std::string markup;

    for (const auto &pair : args)
    {
        if (!markup.empty()) markup += ", ";
        markup += pair.first + "=" + toMarkupValue(pair.second);
    }

    return markup;
}

SoapySDR::Range::Range(void):
    _min(0.0),
    _max(0.0),
    _step(0.0)
{
    return;
}

SoapySDR::Range::Range(const double minimum, const double maximum, const double step):
    _min(minimum),
    _max(maximum),
    _step(step)
{
    return;
}

SoapySDR::ArgInfo::ArgInfo(void):
    type(SoapySDR::ArgInfo::Type::STRING)
{
    return;
}
