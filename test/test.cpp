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

#include <test.h>
#include <string>
#include <format>
#include <tjg/color.hpp>
#include <tjg/strutil.hpp>
#include <cmath>
#include <algorithm>

namespace {

namespace clr = tjg::color;

constexpr auto pass_style = clr::fg(clr::term_color::green);
constexpr auto fail_style = clr::fg(clr::term_color::red);
constexpr auto skip_style = clr::fg(clr::term_color::yellow);

} // namespace

///////////////////////////////////////////////////////////////////////////////
UnitTest::UnitTest(int planned) : _planned{planned}
{ tjg::color::println("1..{}", _planned); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::print_results() {
  if (_counter < _planned) {
    tjg::color::println("# Only {} tests, out of a planned {} were run.",
                 _counter, _planned);
    _skipped += _planned - _counter;
  }
  else if (_counter > _planned) {
    tjg::color::println("# {} tests were run, but only {} were planned.",
                 _counter, _planned);
  }

  auto percentPassed = 0.0;
  if (_planned > 0) {
    percentPassed = (100.0 * _passed)
                  / std::max(_planned, _passed + _failed + _skipped);
  }

  tjg::color::println("# {} passed, {} failed, {} skipped. {:.3}% passed.",
               _passed, _failed, _skipped, percentPassed);
} // print_results

///////////////////////////////////////////////////////////////////////////////
void UnitTest::planMore(int extra) {
  _planned += extra;
  tjg::color::println("1..{}", _planned);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::ok(bool condition, std::string_view name, bool expfail,
                  fail_fn on_fail)
{
  ++_counter;
  if (condition && !expfail) ++_passed;
  if (condition == expfail) ++_failed;

  clr::println("{} {} - {}{}", condition ? "ok" : "not ok", _counter,
               clr::styled(name, condition && !expfail ? pass_style : fail_style),
               expfail ? " # TODO" : "");

  if ((!condition || expfail) && on_fail) {
    const auto dump = on_fail();
    clr::println("{}", clr::styled(dump, fail_style));
  }
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(double actual, double expect, std::string_view name,
                  bool expfail)
{ ok(actual == expect, name, expfail, comparison_diagnostic(actual, expect)); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(double actual, double expect, double tolerance,
                  std::string_view name, bool expfail)
{
  ok(std::fabs(actual - expect) <= tolerance, name, expfail,
     comparison_diagnostic(actual, expect));
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(std::string_view actual, std::string_view expect,
                  std::string_view name, bool expfail)
{ ok(actual == expect, name, expfail, comparison_diagnostic(actual, expect)); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::diag(std::string_view text) {
  const auto trimmed = tjg::trim(text);
  if (!trimmed.empty())
    clr::println("# {}", trimmed);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::pass(std::string_view text) {
  ok(true, text);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::fail(std::string_view text) {
  ok(false, text);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::skip(std::string_view text) {
  ++_counter;
  ++_skipped;
  clr::println("ok {} - {} # SKIP", _counter, clr::styled(text, skip_style));
}

///////////////////////////////////////////////////////////////////////////////
