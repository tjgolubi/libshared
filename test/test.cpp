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
#include <utility>
#include <tjg/color.hpp>
#include <cmath>
#include <algorithm>

namespace {

namespace clr = tjg::color;

constexpr auto pass_style = clr::fg(clr::term_color::green);
constexpr auto fail_style = clr::fg(clr::term_color::red);
constexpr auto skip_style = clr::fg(clr::term_color::yellow);

template<typename... Args>
void sgr_println(std::format_string<Args...> format, Args&&... args) {
  clr::sgr_writer<char> writer;
  clr::scoped_style_writer<char> scope{writer};
  clr::println(format, std::forward<Args>(args)...);
} // sgr_println

void print_diagnostic(const clr::styled_text& text) {
  const auto visible = text.text_view();
  if (visible.empty())
    return;

  auto lines = clr::split(text, '\n');
  if (visible.ends_with('\n'))
    lines.pop_back();

  constexpr auto width = 78;
  const auto has_prefix = [](const clr::styled_text& line) {
    return line.text_view().starts_with('#');
  };
  const bool allow_wrap = std::ranges::none_of(lines, has_prefix);

  for (const auto& line : lines) {
    if (allow_wrap && clr::display_width(clr::rtrim(line)) > width) {
      for (const auto& wrapped : clr::word_wrap(line, width))
        sgr_println("# {}", wrapped);
    } else {
      sgr_println("{}{}", has_prefix(line) ? "" : "# ", line);
    }
  }
} // print_diagnostic

} // local

///////////////////////////////////////////////////////////////////////////////
UnitTest::UnitTest(int planned) : _planned{planned}
{ std::println("1..{}", _planned); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::print_results() {
  if (_counter < _planned) {
    std::println("# Only {} tests, out of a planned {} were run.",
                 _counter, _planned);
    _skipped += _planned - _counter;
  }
  else if (_counter > _planned) {
    std::println("# {} tests were run, but only {} were planned.",
                 _counter, _planned);
  }

  auto percentPassed = 0.0;
  if (_planned > 0) {
    percentPassed = (100.0 * _passed)
                  / std::max(_planned, _passed + _failed + _skipped);
  }

  std::println("# {} passed, {} failed, {} skipped. {:.3}% passed.",
               _passed, _failed, _skipped, percentPassed);
} // print_results

///////////////////////////////////////////////////////////////////////////////
void UnitTest::planMore(int extra) {
  _planned += extra;
  std::println("1..{}", _planned);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::ok(bool condition, const styled_text& name, bool expfail,
                  fail_fn on_fail)
{
  ++_counter;
  const bool passed = condition && !expfail;
  if (passed) ++_passed;
  if (condition == expfail) ++_failed;

  const auto directive = expfail ? (condition ? " # FIXED" : " # TODO") : "";
  const auto name_style = passed ? pass_style : fail_style;
  sgr_println("{} {} - {}{}", passed ? "ok" : "not ok", _counter,
               clr::styled(name, name_style), directive);

  if (!passed && on_fail)
    print_diagnostic(on_fail());
} // ok

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(double actual, double expect, const styled_text& name,
                  bool expfail)
{ ok(actual == expect, name, expfail, comparison_diagnostic(actual, expect)); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(double actual, double expect, double tolerance,
                  const styled_text& name, bool expfail)
{
  ok(std::fabs(actual - expect) <= tolerance, name, expfail,
     comparison_diagnostic(actual, expect));
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(std::string_view actual, std::string_view expect,
                  const styled_text& name, bool expfail)
{ ok(actual == expect, name, expfail, comparison_diagnostic(actual, expect)); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::diag(const styled_text& text)
{ print_diagnostic(text); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::pass(const styled_text& text)
{ ok(true, text); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::fail(const styled_text& text)
{ ok(false, text); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::skip(const styled_text& text) {
  ++_counter;
  ++_skipped;
  sgr_println("ok {} - {} # SKIP", _counter, clr::styled(text, skip_style));
}

///////////////////////////////////////////////////////////////////////////////
