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
#include <tjg/color.hpp>
#include <string>
#include <format>
#include <print>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

namespace clr = tjg::color;
using clr::styled_text;

namespace {

class style_guard {
  clr::text_style& _style;
  bool&       _sgrEnable;
  bool&       _forceTty;
  const clr::text_style _saveStyle;
  const bool _saveSgr;
  const bool _saveTty;

 public:
  style_guard() noexcept
    : _style    {clr::detail::get_style_state()}
    , _sgrEnable{clr::detail::get_sgr_enable()}
    , _forceTty {clr::detail::get_force_tty()}
    , _saveStyle{_style}
    , _saveSgr  {_sgrEnable}
    , _saveTty  {_forceTty}
  {
    _style     = clr::text_style{};
    _sgrEnable = true;
    _forceTty  = true;
  }

  // Restore shared state on exceptions; partial output may remain.
  ~style_guard() {
    _style     = _saveStyle;
    _sgrEnable = _saveSgr;
    _forceTty  = _saveTty;
  }

  style_guard(const style_guard&) = delete;
  void operator=(const style_guard&) = delete;
}; // style_guard

const auto pass_style = fg(clr::term_color::green);
const auto skip_style = fg(clr::term_color::yellow);
const auto fail_style = fg(clr::term_color::red).bold();

} // local

///////////////////////////////////////////////////////////////////////////////
UnitTest::UnitTest(int planned) : _planned{planned}
{ clr::println("1..{}", _planned); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::print_results() {
  auto guard = style_guard{};
  if (_counter < _planned) {
    clr::println("# Only {} tests, out of a planned {} were run.",
                 _counter, _planned);
    _skipped += _planned - _counter;
  }
  else if (_counter > _planned) {
    clr::println("# {} tests were run, but only {} were planned.",
                 _counter, _planned);
  }

  auto percentPassed = 0.0;
  if (_planned > 0) {
    percentPassed = (100.0 * _passed)
                  / std::max(_planned, _passed + _failed + _skipped);
  }

  using clr::styled;
  clr::println("# {} passed, {} failed, {} skipped. {:.3}% passed.",
               _passed, _failed, _skipped, percentPassed);
} // print_results

///////////////////////////////////////////////////////////////////////////////
void UnitTest::planMore(int extra) {
  _planned += extra;
  clr::println("1..{}", _planned);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::ok(bool condition, const styled_text& name, fail_fn on_fail) {
  using clr::styled;
  auto guard = style_guard{};
  ++_counter;
  if (condition) {
    ++_passed;
    clr::println("{} {} - {}", styled("ok", pass_style), _counter, name);
  } else {
    ++_failed;
    clr::print("{} {} - {}", styled("not ok", fail_style), _counter, name);
    if (on_fail) clr::print("\n{}", on_fail());
    clr::println();
  }
}

///////////////////////////////////////////////////////////////////////////////
template<typename T>
void UnitTest::compare(const T& actual, const T& expect, const styled_text& name)
{
  auto on_fail = [&]() -> std::string {
    return std::format("# expected: '{}'\n"
                       "#      got: '{}'", expect, actual);
  }; // on_fail
  ok((actual == expect), name, on_fail);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(bool actual, bool expect, const styled_text& name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(std::size_t actual, std::size_t expect, const styled_text& name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(std::time_t actual, std::time_t expect, const styled_text& name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(int actual, int expect, const styled_text& name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(double actual, double expect, const styled_text& name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(double actual, double expect, double tolerance,
                  const styled_text& name)
{
  auto on_fail = [&]() -> std::string {
    return std::format("# expected: '{}'\n"
                       "#      got: '{}'", expect, actual);
  }; // on_fail
  ok((std::fabs(actual - expect) <= tolerance), name, on_fail);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(unsigned char actual, unsigned char expect, const styled_text& name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::is(std::string_view actual, std::string_view expect,
                  const styled_text& name)
{ compare(actual, expect, name); }

///////////////////////////////////////////////////////////////////////////////
void UnitTest::diag(const styled_text& name) {
  if (name.empty()) return;
  auto guard = style_guard{};
  clr::println("# {}", name);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::pass(const styled_text& name) {
  using enum clr::term_color;
  auto guard = style_guard{};
  ++_counter;
  ++_passed;
  clr::println("{} {} - {}", clr::styled("ok", pass_style), _counter, name);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::fail(const styled_text& name) {
  using enum clr::term_color;
  auto guard = style_guard{};
  ++_counter;
  ++_failed;
  clr::println("{} {} - {}", clr::styled("not ok", fail_style), _counter, name);
}

///////////////////////////////////////////////////////////////////////////////
void UnitTest::skip(const styled_text& name) {
  using enum clr::term_color;
  auto guard = style_guard{};
  ++_counter;
  ++_skipped;
  clr::println("{} {} - {} # skip", clr::styled("ok", skip_style), _counter, name);
}

///////////////////////////////////////////////////////////////////////////////
