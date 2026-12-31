// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/base/string.h>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <concepts>
#include <string>
#include <string_view>
#include <utility>

TEST_CASE("Case insensitive search in a string", "[string]")
{
    const std::string input = "The File is <THIS>_0.png";

    auto it = vcl::findCaseInsensitive(input, "<this>");
    REQUIRE(it - input.begin() == 12);
    REQUIRE(vcl::findCaseInsensitive(input, "<that>") == input.end());

    REQUIRE(vcl::containsCaseInsensitive(input, "file"));
    REQUIRE(vcl::containsCaseInsensitive(input, ""));
    REQUIRE_FALSE(vcl::containsCaseInsensitive(input, "files"));
    REQUIRE_FALSE(vcl::containsCaseInsensitive("", "file"));
}

TEMPLATE_TEST_CASE("Parse a number", "[string]", int, float, double)
{
    // the value is not changed when the string is not a number
    auto parse = [](std::string_view str) {
        TestType value = 42;
        bool     ok    = vcl::parseNumber(str, value);
        REQUIRE((ok || value == 42));
        return std::pair(ok, value);
    };

    REQUIRE(parse("5") == std::pair(true, TestType(5)));
    REQUIRE(parse("+5") == std::pair(true, TestType(5)));
    REQUIRE(parse("-5") == std::pair(true, TestType(-5)));

    // the whole string must be a number, on every platform
    for (const char* str :
         {"", "+", "-", "+-5", "++5", " 5", "\t5", "5 ", "5a", "a", "0x10"}) {
        INFO("'" << str << "'");
        CHECK_FALSE(parse(str).first);
    }

    if constexpr (std::floating_point<TestType>) {
        REQUIRE(parse("-.5") == std::pair(true, TestType(-0.5)));
        REQUIRE(parse("25e-2") == std::pair(true, TestType(0.25)));
    }
    else {
        REQUIRE_FALSE(parse("0.5").first);
    }
}
