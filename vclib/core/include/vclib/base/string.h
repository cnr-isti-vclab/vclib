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
#include <cctype>
#include <sstream>
#include <string>
#include <vector>

namespace vcl {

/**
 * @brief Looks into `input` if there is a substring equal to `substr`, without
 * taking into account case sensitiveness. Returns an iterator pointing to the
 * beginning position in `input` of the substring, return an iterator `end()` if
 * the substring was not found.
 * @param input: input string.
 * @param substr: substring to look into `input`.
 * @return an iterator pointing to the substring, or an iterator pointing to
 * `end()`.
 */
inline std::string::const_iterator findCaseInsensitive(
    const std::string& input,
    const std::string& substr)
{
    // link: https://stackoverflow.com/a/19839371/5851101

    std::string::const_iterator it = std::search(
        input.begin(),
        input.end(),
        substr.begin(),
        substr.end(),
        [](unsigned char ch1, unsigned char ch2) {
            return std::toupper(ch1) == std::toupper(ch2);
        });
    return it;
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
inline bool containsCaseInsensitive(
    const std::string& input,
    const std::string& substr)
{
    return findCaseInsensitive(input, substr) != input.end();
}

inline constexpr std::string toLower(const std::string& s)
{
    std::string ret(s);
    std::transform(s.begin(), s.end(), ret.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    return ret;
}

inline constexpr std::string toUpper(const std::string& s)
{
    std::string ret(s);
    std::transform(s.begin(), s.end(), ret.begin(), [](unsigned char c) {
        return std::toupper(c);
    });
    return ret;
}

/**
 * @brief Converts a string from camel case to snake case.
 *
 * For example, "CamelCase" is converted to "camel_case".
 *
 * @param[in] s: input string.
 * @return the input string converted to snake case.
 */
inline constexpr std::string camelCaseToSnakeCase(const std::string& s)
{
    std::string ret;
    for (size_t i = 0; i < s.size(); i++) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (i > 0 && std::isupper(c))
            ret += '_';
        ret += static_cast<char>(std::tolower(c));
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
    if (s.size() > 0 && s[s.size() - 1] == '\r')
        s = s.substr(0, s.size() - 1);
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
 * @return the Levenshtein distance between `str2` and `str2`.
 */
inline uint levenshteinDist(const std::string& str1, const std::string& str2)
{
    std::vector<std::vector<uint>> d(
        str1.size() + 1, std::vector<uint>(str2.size() + 1));

    if (str1.size() == 0)
        return str2.size();
    if (str2.size() == 0)
        return str1.size();

    for (uint i = 0; i <= str1.size(); i++)
        d[i][0] = i;
    for (uint j = 0; j <= str2.size(); j++)
        d[0][j] = j;

    for (uint i = 1; i <= str1.size(); i++) {
        for (uint j = 1; j <= str2.size(); j++) {
            uint cost = (str2[j - 1] == str1[i - 1]) ? 0 : 1;

            uint deletion     = d[i - 1][j] + 1;
            uint insertion    = d[i][j - 1] + 1;
            uint substitution = d[i - 1][j - 1] + cost;

            d[i][j] = vcl::min(deletion, insertion, substitution);
        }
    }

    return d[str1.size()][str2.size()];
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
inline uint distance(const std::string& str1, const std::string& str2)
{
    return levenshteinDist(str1, str2);
}

} // namespace vcl

#endif // VCL_BASE_STRING_H
