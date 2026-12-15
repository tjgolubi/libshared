////////////////////////////////////////////////////////////////////////////////
//
// Copyright 2006 - 2021, Tomas Babej, Paul Beckingham, Federico Hernandez.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
// https://www.opensource.org/licenses/mit-license.php
//
////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <tjg/color/styled_text.hpp>

#include <concepts>
#include <format>
#include <string>
#include <utility>
#include <string_view>
#include <functional>

class UnitTest {
  using styled_text = tjg::color::styled_text;
private:
  int _planned = 0;
  int _counter = 0;
  int _passed  = 0;
  int _failed  = 0;
  int _skipped = 0;

public:
  using fail_fn = std::function<styled_text()>;

  UnitTest() = default;
  UnitTest(const UnitTest&) = default;
  ~UnitTest() = default;

  explicit UnitTest(int);

  bool success() const { return (_failed == 0); }

  void plan(int planned) { *this = UnitTest{planned}; }
  void planMore(int planned);

private:

  template<typename Actual, typename Expected>
  static fail_fn comparison_diagnostic(Actual actual, Expected expected) {
    return [actual, expected] {
      return std::format("# expected: {}\n#      got: {}", expected, actual);
    };
  }

public:
  void ok(bool condition, const styled_text& name, bool expfail = false,
          fail_fn on_fail = {});

  template<typename Callback>
    requires std::constructible_from<fail_fn, Callback>
  void ok(bool condition, const styled_text& name, Callback&& on_fail)
  { ok(condition, name, false, std::forward<Callback>(on_fail)); }

  void notok(bool condition, const styled_text& name, bool expfail = false)
  { ok(!condition, name, expfail); }

  template<std::integral Actual, std::integral Expected>
  void is(Actual actual, Expected expect, const styled_text& name,
          bool expfail = false)
  {
    // Promote character types to numbers for comparisons and diagnostics.
    auto number = []<typename T>(T value) {
      if constexpr (std::same_as<T, bool>) return static_cast<int>(value);
      else return +value;
    };
    const auto lhs = number(actual);
    const auto rhs = number(expect);
    ok(std::cmp_equal(lhs, rhs), name, expfail, comparison_diagnostic(lhs, rhs));
  } // is

  void is(double actual, double expect, const styled_text& name,
          bool expfail = false);

  void is(double actual, double expect, double tolerance,
          const styled_text& name, bool expfail = false);

  void is(std::string_view actual, std::string_view expect,
          const styled_text& name, bool expfail = false);

  void is(const char* actual, const char* expect, const styled_text& name,
          bool expfail = false)
  { is(std::string_view{actual}, std::string_view{expect}, name, expfail); }

  void diag(const styled_text& name);
  void pass(const styled_text& name);
  void fail(const styled_text& name);
  void skip(const styled_text& name);

  void print_results();
}; // UnitTest

////////////////////////////////////////////////////////////////////////////////
