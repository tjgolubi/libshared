////////////////////////////////////////////////////////////////////////////////
//
// Copyright 2006 - 2021, Paul Beckingham, Federico Hernandez.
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

#ifndef INCLUDED_UNITTEST
#define INCLUDED_UNITTEST
#pragma once

#include <ctime>
#include <string>
#include <string_view>
#include <functional>

class UnitTest {
private:
  int _planned = 0;
  int _counter = 0;
  int _passed  = 0;
  int _failed  = 0;
  int _skipped = 0;

public:
  UnitTest() = default;
  UnitTest(const UnitTest&) = default;
  ~UnitTest() = default;

  explicit UnitTest(int plan);

  bool success() const { return (_failed == 0); }
  void print_results();

  using fail_fn = std::function<std::string()>;

private:
  template<typename T>
  void compare(const T& actual, const T& expect, std::string_view name);

public:
  void plan(int plan_) { *this = UnitTest{plan_}; }
  void planMore(int plan_);

  void ok(bool condition, std::string_view name, fail_fn on_fail = {});

  void notok(bool condition, std::string_view name)
  { return ok(!condition, name); }

  void is(bool   actual, bool   expect, std::string_view name);
  void is(int    actual, int    expect, std::string_view name);
  void is(std::size_t actual, std::size_t expect, std::string_view name);
  void is(std::time_t actual, std::time_t expect, std::string_view name);
  void is(double actual, double expect, std::string_view name);
  void is(double actual, double expect, double tolerance, std::string_view name);
  void is(unsigned char actual, unsigned char expect, std::string_view name);
  void is(std::string_view actual, std::string_view expect, std::string_view name);
  void is(const char* actual, const char* expect, std::string_view name);
  void diag(std::string_view name);
  void pass(std::string_view name);
  void fail(std::string_view name);
  void skip(std::string_view name);
}; // UnitTest

#endif

////////////////////////////////////////////////////////////////////////////////
