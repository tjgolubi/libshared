////////////////////////////////////////////////////////////////////////////////
//
// Copyright 2016 - 2017, 2019 - 2021, 2023, Gothenburg Bit Factory.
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
// https://opensource.org/license/mit
//
////////////////////////////////////////////////////////////////////////////////

#include <test.h>
#include <format>
#include <tjg/color.hpp>
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

namespace {

///////////////////////////////////////////////////////////////////////////////
std::string red(std::string_view input) {
  if (!isatty(fileno(stdout))) return std::string{input};
  return std::format("\x1b[31m{}\x1b[0m", input);
}

///////////////////////////////////////////////////////////////////////////////
std::string green(std::string_view input) {
  if (!isatty(fileno(stdout))) return std::string{input};
  return std::format("\x1b[32m{}\x1b[0m", input);
}

///////////////////////////////////////////////////////////////////////////////
std::string yellow(std::string_view input) {
  if (!isatty(fileno(stdout))) return std::string{input};
  return std::format("\x1b[33m{}\x1b[0m", input);
}

} // local

///////////////////////////////////////////////////////////////////////////////
UnitTest::UnitTest(int planned) : _planned (planned)
{ tjg::color::println("1..{}", _planned); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::print_results() {
  auto percentPassed = 0.0;
  if (_planned > 0) {
    percentPassed = (100.0 * _passed)
                  / std::max(_planned, _passed + _failed + _skipped);
  }

  if (_counter < _planned) {
    tjg::color::println("# Only {} tests, of of a planned {} were run.",
                 _counter, _planned);
    _skipped += _planned - _counter;
  } else if (_counter > _planned) {
    tjg::color::println("# {} tests were run, but only {} were planned.",
                 _counter, _planned);
  }

  tjg::color::println("# {} passed, {} failed, {} skipped. {:.3}% passed.",
               _passed, _failed, _skipped, percentPassed);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::planMore(int extra) {
  _planned += extra;
  tjg::color::println("1..{}", _planned);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::ok(bool condition, std::string_view name, fail_fn on_fail) {
  ++_counter;
  if (condition) {
    ++_passed;
    tjg::color::println("{} {} - {}", green("ok"), _counter, name);
  } else {
    ++_failed;
    tjg::color::print("{} {} - {}", red("not ok"), _counter, name);
    if (on_fail) tjg::color::print("\n{}", on_fail());
    tjg::color::println();
  }
}

///////////////////////////////////////////////////////////////////////////////
template<typename T>
void UnitTest::compare(const T& actual, const T& expect, std::string_view name)
{
  auto on_fail = [&]() -> std::string {
    return std::format("# expected: '{}'\n"
                       "#      got: '{}'", expect, actual);
  }; // on_fail
  ok((actual == expect), name, on_fail);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(bool actual, bool expect, std::string_view name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(std::size_t actual, std::size_t expect, std::string_view name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(std::time_t actual, std::time_t expect, std::string_view name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(int actual, int expect, std::string_view name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(double actual, double expect, std::string_view name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(double actual, double expect, double tolerance,
                  std::string_view name)
{
  auto on_fail = [&]() -> std::string {
    return std::format("# expected: '{}'\n"
                       "#      got: '{}'", expect, actual);
  }; // on_fail
  ok((std::fabs(actual - expect) <= tolerance), name, on_fail);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(unsigned char actual, unsigned char expect, std::string_view name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(std::string_view actual, std::string_view expect,
                  std::string_view name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(const char* actual, const char* expect, std::string_view name)
{ compare(std::string_view{actual}, std::string_view{expect}, name); }

///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
void UnitTest::diag(std::string_view text) {
  constexpr auto whitespace = std::string_view{" \t\n\r\f"};
  auto start = text.find_first_not_of(whitespace);
  auto end   = text.find_last_not_of (whitespace);
  if (start != std::string::npos && end != std::string::npos)
    tjg::color::println("# {}", text.substr(start, end - start + 1));
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::pass(std::string_view text) {
  ++_counter;
  ++_passed;
  tjg::color::println("{} {} - {}", green("ok"), _counter, text);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::fail(std::string_view text) {
  ++_counter;
  ++_failed;
  tjg::color::println("{} {} - {}", red("not ok"), _counter, text);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::skip(std::string_view text) {
  ++_counter;
  ++_skipped;
  tjg::color::println("{} {} - {} # skip", yellow("ok"), _counter, text);
}
///////////////////////////////////////////////////////////////////////////////
