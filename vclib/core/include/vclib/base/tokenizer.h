// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BASE_TOKENIZER_H
#define VCL_BASE_TOKENIZER_H

#include <vclib/base/base.h>

#include <string>
#include <vector>

namespace vcl {

/**
 * @brief The Tokenizer class
 */
class Tokenizer
{
    std::vector<char> mSeparators = {'\0'};

    std::vector<std::string> mSplitted;

public:
    using iterator = std::vector<std::string>::const_iterator;

    Tokenizer() = default;

    Tokenizer(const char* string, char separator, bool jumpEmptyTokens = true) :
            mSeparators({separator})
    {
        split(string, jumpEmptyTokens);
    }

    Tokenizer(
        const char*              string,
        const std::vector<char>& separators,
        bool jumpEmptyTokens = true) : mSeparators(separators)
    {
        split(string, jumpEmptyTokens);
    }

    Tokenizer(
        const std::string& string,
        char               separator,
        bool               jumpEmptyTokens = true) : mSeparators({separator})
    {
        split(string.c_str(), jumpEmptyTokens);
    }

    Tokenizer(
        const std::string&       string,
        const std::vector<char>& separators,
        bool jumpEmptyTokens = true) : mSeparators(separators)
    {
        split(string.c_str(), jumpEmptyTokens);
    }

    iterator begin() const { return mSplitted.begin(); }

    iterator end() const { return mSplitted.end(); }

    unsigned long int size() const { return (unsigned long) mSplitted.size(); }

    const std::string& operator[](uint i) const { return mSplitted[i]; }

    /**
     * @brief Returns the tokens from the given one to the last one, joined by
     * single spaces. Use it to read a name that may contain spaces and ends
     * with the line.
     *
     * @param[in] first: iterator to the first token to join.
     * @return the joined tokens, an empty string if `first` is end().
     */
    std::string joinFrom(iterator first) const
    {
        std::string joined;
        for (iterator it = first; it != end(); ++it) {
            if (it != first)
                joined += ' ';
            joined += *it;
        }
        return joined;
    }

private:
    void split(const char* str, bool jumpEmptyTokens = true)
    {
        // https://stackoverflow.com/questions/53849/
        mSplitted.clear();
        if (*str != '\0') {
            do {
                const char* begin = str;

                while (isDiffFromAllSeparators(str) && *str)
                    str++;
                if (begin != str)
                    mSplitted.push_back(std::string(begin, str));
                else if (!jumpEmptyTokens) {
                    mSplitted.push_back(std::string());
                }
            } while ('\0' != *str++);
        }
    }

    bool isDiffFromAllSeparators(const char* str)
    {
        bool diffFromAllSeparators = true;

        uint i = 0;
        while (diffFromAllSeparators && i < mSeparators.size()) {
            diffFromAllSeparators = *str != mSeparators[i++];
        }

        return diffFromAllSeparators;
    }
};

} // namespace vcl

#endif // VCL_BASE_TOKENIZER_H
