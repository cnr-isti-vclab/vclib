// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BASE_STRING_H
#define VCL_BASE_STRING_H

#include <vclib/base/base.h>
#include <vclib/base/concepts/serialization.h>
#include <vclib/base/min_max.h>

#include <algorithm>
#include <charconv>
#include <concepts>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vcl {

/**
 * @brief Converts an ASCII uppercase character to lowercase.
 *
 * Characters outside `'A'..'Z'` are returned unchanged.
 *
 * @param[in] c: input character.
 * @return the lowercase character.
 */
inline constexpr char toLower(char c)
{
    if (c >= 'A' && c <= 'Z')
        return static_cast<char>(c + ('a' - 'A'));
    return c;
}

/**
 * @brief Converts an ASCII lowercase character to uppercase.
 *
 * Characters outside `'a'..'z'` are returned unchanged.
 *
 * @param[in] c: input character.
 * @return the uppercase character.
 */
inline constexpr char toUpper(char c)
{
    if (c >= 'a' && c <= 'z')
        return static_cast<char>(c - ('a' - 'A'));
    return c;
}

/**
 * @brief Looks into `input` if there is a substring equal to `substr`, without
 * taking into account case sensitiveness. Returns an iterator pointing to the
 * beginning position in `input` of the substring, return an iterator `end()` if
 * the substring was not found.
 * @tparam String: `std::string` or `std::string_view`.
 * @param input: input string.
 * @param substr: substring to look into `input`.
 * @return an iterator pointing to the substring, or an iterator pointing to
 * `end()`.
 */
template<typename String>
requires (
    std::same_as<String, std::string> || std::same_as<String, std::string_view>)
inline constexpr auto findCaseInsensitive(
    const String&    input,
    std::string_view substr)
{
    // link: https://stackoverflow.com/a/19839371/5851101

    return std::search(
        input.begin(),
        input.end(),
        substr.begin(),
        substr.end(),
        [](char ch1, char ch2) { return toUpper(ch1) == toUpper(ch2); });
}

/**
 * @brief Converts a value of type `T` to a string.
 *
 * With respect to `std::to_string`, this function also works with pointers
 * and types that have a `.toString()` member function.
 *
 * @param val: value to convert.
 * @return string representation of `val`.
 */
template<CoreStringifiable T>
std::string toString(T val)
{
    // if T is a pointer
    if constexpr (std::is_pointer_v<T>) {
        const void*       address = static_cast<const void*>(val);
        std::stringstream ss;
        ss << address;
        return ss.str();
    }
    else if constexpr (HasMemberToString<T>) {
        return val.toString();
    }
    else if constexpr (std::is_convertible_v<T, std::string>) {
        return std::string(val);
    }
    else {
        return std::to_string(val);
    }
}

/**
 * @brief Converts a string to a value of type T.
 *
 * Works with std::string, types supported by std::istream, and types
 * providing a static `T::fromString(const std::string&)` method.
 *
 * @tparam T: The target type.
 * @param[in] str: The string to convert.
 * @return The converted value.
 * @throws std::invalid_argument if the conversion fails or is unsupported.
 */
template<Parsable T>
T fromString(const std::string& str)
{
    if constexpr (std::is_same_v<T, std::string>) {
        return str;
    }
    else if constexpr (HasStaticFromString<T>) {
        return T::fromString(str);
    }
    else if constexpr (HasADLFromString<T>) {
        T out;
        fromString(str, out);
        return out;
    }
    else {
        // try to convert trough the stream operator
        T                  value;
        std::istringstream iss(str);

        // If T is a boolean type, set the stream to parse "true"/"false"
        // instead of "1"/"0"
        iss >> std::boolalpha;
        iss >> value;

        if (iss.fail()) {
            throw std::invalid_argument(
                "vcl::fromString failed to parse: '" + str + "'");
        }
        return value;
    }
}

/**
 * @brief Returns `true` if the `input` string contains `substr` as a substring,
 * without taking into account case sensitiveness.
 * @param input: input string.
 * @param substr: substring to look into `input`.
 * @return `true` if `substr` was found in `input`
 */
inline constexpr bool containsCaseInsensitive(
    std::string_view input,
    std::string_view substr)
{
    return findCaseInsensitive(input, substr) != input.end();
}

/**
 * @brief Returns `true` if `a` and `b` are equal ignoring ASCII case.
 */
inline constexpr bool equalsCaseInsensitive(
    std::string_view a,
    std::string_view b)
{
    if (a.size() != b.size())
        return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (toUpper(a[i]) != toUpper(b[i]))
            return false;
    }
    return true;
}

/**
 * @brief Returns `true` if `str` starts with `prefix` ignoring ASCII case.
 */
inline constexpr bool startsWithCaseInsensitive(
    std::string_view str,
    std::string_view prefix)
{
    if (str.size() < prefix.size())
        return false;
    return equalsCaseInsensitive(str.substr(0, prefix.size()), prefix);
}

/**
 * @brief Returns `true` if `str` ends with `suffix` ignoring ASCII case.
 */
inline constexpr bool endsWithCaseInsensitive(
    std::string_view str,
    std::string_view suffix)
{
    if (str.size() < suffix.size())
        return false;
    return equalsCaseInsensitive(
        str.substr(str.size() - suffix.size()), suffix);
}

inline constexpr std::string toLower(std::string_view s)
{
    std::string ret(s.size(), '\0');
    std::transform(
        s.begin(), s.end(), ret.begin(), [](char c) { return toLower(c); });
    return ret;
}

inline constexpr std::string toUpper(std::string_view s)
{
    std::string ret(s.size(), '\0');
    std::transform(
        s.begin(), s.end(), ret.begin(), [](char c) { return toUpper(c); });
    return ret;
}

/**
 * @brief Removes leading and trailing characters contained in `chars` from a
 * string view.
 *
 * @param[in] sv: input string view.
 * @param[in] chars: set of characters to trim (default: ASCII whitespace
 * `" \t\r\n"`).
 * @return the trimmed string view.
 */
inline constexpr std::string_view trim(
    std::string_view sv,
    std::string_view chars = " \t\r\n")
{
    while (!sv.empty() && chars.find(sv.front()) != std::string_view::npos) {
        sv.remove_prefix(1);
    }
    while (!sv.empty() && chars.find(sv.back()) != std::string_view::npos) {
        sv.remove_suffix(1);
    }
    return sv;
}

/**
 * @brief Extracts the next non-empty token from `sv`, skipping leading
 * delimiter characters and advancing `sv` past the extracted token.
 *
 * @param[in,out] sv: string view to consume from.
 * @param[in] delimiters: delimiter characters (default: `" \t"`).
 * @return the extracted token, or an empty view if no token remains.
 */
inline constexpr std::string_view nextToken(
    std::string_view& sv,
    std::string_view  delimiters = " \t")
{
    while (!sv.empty() &&
           delimiters.find(sv.front()) != std::string_view::npos) {
        sv.remove_prefix(1);
    }
    std::size_t pos = 0;
    while (pos < sv.size() &&
           delimiters.find(sv[pos]) == std::string_view::npos) {
        ++pos;
    }
    const std::string_view tok = sv.substr(0, pos);
    sv.remove_prefix(pos);
    return tok;
}

/**
 * @brief Parses a numeric value of type `T` from the entire `sv` without
 * dynamic allocations or exceptions.
 *
 * One leading `'+'` sign is accepted. The entire string view must be consumed
 * for parsing to succeed: spaces and hexadecimal numbers are not accepted.
 *
 * @tparam T: an integral (non-bool) or floating-point type.
 * @param[in] sv: input string view.
 * @param[out] out: parsed value (unmodified on failure).
 * @return `true` if parsing succeeded, `false` otherwise.
 */
template<typename T>
requires (
    (std::integral<T> && !std::same_as<T, bool>) || std::floating_point<T>)
inline bool parseNumber(std::string_view sv, T& out)
{
    // not all the standard libraries have std::from_chars for floating point
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
    constexpr bool USE_FROM_CHARS = true;
#else
    constexpr bool USE_FROM_CHARS = std::integral<T>;
#endif

    if (sv.starts_with('+')) {
        sv.remove_prefix(1);
        if (sv.starts_with('+') || sv.starts_with('-'))
            return false;
    }
    if (sv.empty())
        return false;

    if constexpr (USE_FROM_CHARS) {
        T          val = 0;
        const auto res = std::from_chars(sv.data(), sv.data() + sv.size(), val);
        if (res.ec != std::errc() || res.ptr != sv.data() + sv.size())
            return false;
        out = val;
        return true;
    }
    else {
        // strtod accepts also leading spaces and hexadecimal numbers
        if (sv.size() >= 64 ||
            sv.find_first_of(" \t\n\v\f\rxX") != std::string_view::npos)
            return false;
        char buf[64];
        std::memcpy(buf, sv.data(), sv.size());
        buf[sv.size()] = '\0';
        char*  end     = nullptr;
        double val     = std::strtod(buf, &end);
        if (end == buf || end != buf + sv.size())
            return false;
        out = static_cast<T>(val);
        return true;
    }
}

/**
 * @brief Converts a string from camel case to snake case.
 *
 * For example, "CamelCase" is converted to "camel_case".
 *
 * @param[in] s: input string.
 * @return the input string converted to snake case.
 */
inline constexpr std::string camelCaseToSnakeCase(std::string_view s)
{
    std::string ret;
    ret.reserve(s.size() + 4);
    for (size_t i = 0; i < s.size(); i++) {
        const char c = s[i];
        if (i > 0 && c >= 'A' && c <= 'Z')
            ret += '_';
        ret += toLower(c);
    }
    return ret;
}

/**
 * @brief Removes the carriage return character (`\r`) from the end of the
 * string.
 *
 * This is useful when reading text files in Windows, where the end of line is
 * represented by the sequence `\r\n`.
 *
 * @param[in,out] s: input string.
 */
inline void removeCarriageReturn(std::string& s)
{
    if (!s.empty() && s.back() == '\r')
        s.pop_back();
}

/**
 * @brief Computes the Levenshtein distance between two strings.
 *
 * The [Levenshtein
 * distance](https://en.wikipedia.org/wiki/Levenshtein_distance) is the minimum
 * number of single-character edits (insertions, deletions, or substitutions)
 * required to change one word into another.
 *
 * @param[in] str1: first string.
 * @param[in] str2: second string.
 * @return the Levenshtein distance between `str1` and `str2`.
 */
inline uint levenshteinDist(std::string_view str1, std::string_view str2)
{
    if (str1.empty())
        return static_cast<uint>(str2.size());
    if (str2.empty())
        return static_cast<uint>(str1.size());

    if (str1.size() < str2.size())
        std::swap(str1, str2);

    const std::size_t m = str2.size();
    std::vector<uint> row(m + 1);
    for (std::size_t j = 0; j <= m; ++j)
        row[j] = static_cast<uint>(j);

    for (std::size_t i = 1; i <= str1.size(); ++i) {
        uint prevDiag = row[0];
        row[0]        = static_cast<uint>(i);
        for (std::size_t j = 1; j <= m; ++j) {
            const uint saved = row[j];
            const uint cost  = (str2[j - 1] == str1[i - 1]) ? 0u : 1u;

            const uint deletion     = row[j] + 1;
            const uint insertion    = row[j - 1] + 1;
            const uint substitution = prevDiag + cost;

            row[j]   = vcl::min(deletion, insertion, substitution);
            prevDiag = saved;
        }
    }

    return row[m];
}

/**
 * @brief Computes the distance between two strings.
 *
 * This function is an alias for `levenshteinDist`.
 *
 * @param[in] str1: first string.
 * @param[in] str2: second string.
 * @return the Levenshtein distance between `str1` and `str2`.
 */
inline uint distance(std::string_view str1, std::string_view str2)
{
    return levenshteinDist(str1, str2);
}

} // namespace vcl

#endif // VCL_BASE_STRING_H
