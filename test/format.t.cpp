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

#include <clipped.h>
#include <format.h>
#include <test.h>

////////////////////////////////////////////////////////////////////////////////
int main (int, char**)
{
  UnitTest t (42);

  using tjg::clipped;
  t.is(std::format("{:4.2f}", clipped(9.999)), "10.0",
       "clipped retries when rounding carries into the integer part");
  t.is(std::format("{:4.2e}", clipped(125.0)), "1e+02",
       "clipped keeps the exponent when the minimum precision cannot fit");
  t.is(std::format("{:2.5g}", clipped(125.0)), "1e+02",
       "clipped general presentation keeps one significant digit on overflow");
  t.is(std::format("{:{}.2f}", clipped(9.999), 0), "10",
       "clipped returns the minimum-precision value at width zero");
  t.is(std::format("{:5.6g}", clipped(1234567.0)), "1e+06",
       "clipped general presentation can switch to scientific notation");
  t.is(std::format("{:{}.{}f}/{}", clipped(9.999), 4, 2, "end"), "10.0/end",
       "clipped resolves dynamic fields without consuming the next argument");
  t.is(std::format("{:界>7.2f}", clipped(1.5)), "界 1.50",
       "clipped counts wide fill characters as two display columns");

  t.is(std::format("{:8.4g}", clipped(0.12345678)), "  0.1235",
       "clipped displays four significant digits below one");
  t.is(std::format("{:8.1g}", clipped(1.23456789)), "       1",
       "clipped displays one significant digit");
  t.is(std::format("{:8.2g}", clipped(1.23456789)), "     1.2",
       "clipped displays two significant digits");
  t.is(std::format("{:8.3g}", clipped(1.23456789)), "    1.23",
       "clipped displays three significant digits");
  t.is(std::format("{:8.4g}", clipped(1.23456789)), "   1.235",
       "clipped displays four significant digits");
  t.is(std::format("{:8.5g}", clipped(1.23456789)), "  1.2346",
       "clipped displays five significant digits");
  t.is(std::format("{:8.6g}", clipped(1.23456789)), " 1.23457",
       "clipped displays six significant digits");
  t.is(std::format("{:8.7g}", clipped(1.23456789)), "1.234568",
       "clipped displays seven significant digits");
  t.is(std::format("{:8.8g}", clipped(1.23456789)), "1.234568",
       "clipped reduces precision when eight significant digits overflow");
  t.is(std::format("{:12.11g}", clipped(2444238.56789)), "2444238.5679",
       "clipped displays eleven significant digits when they fit");

  // std::string leftJustify (const std::string&, const int);
  t.is (leftJustify (123, 3), "123",   "leftJustify 123,3 -> '123'");
  t.is (leftJustify (123, 4), "123 ",  "leftJustify 123,4 -> '123 '");
  t.is (leftJustify (123, 5), "123  ", "leftJustify 123,5 -> '123  '");

  // std::string leftJustify (const std::string&, const int);
  t.is (leftJustify ("foo", 3), "foo",   "leftJustify foo,3 -> 'foo'");
  t.is (leftJustify ("foo", 4), "foo ",  "leftJustify foo,4 -> 'foo '");
  t.is (leftJustify ("foo", 5), "foo  ", "leftJustify foo,5 -> 'foo  '");
  t.is (leftJustify ("föo", 5), "föo  ", "leftJustify föo,5 -> 'föo  '");

  // std::string rightJustify (const std::string&, const int);
  t.is (rightJustify (123, 3), "123",   "rightJustify 123,3 -> '123'");
  t.is (rightJustify (123, 4), " 123",  "rightJustify 123,4 -> ' 123'");
  t.is (rightJustify (123, 5), "  123", "rightJustify 123,5 -> '  123'");

  // std::string rightJustify (const std::string&, const int);
  t.is (rightJustify ("foo", 3), "foo",   "rightJustify foo,3 -> 'foo'");
  t.is (rightJustify ("foo", 4), " foo",  "rightJustify foo,4 -> ' foo'");
  t.is (rightJustify ("foo", 5), "  foo", "rightJustify foo,5 -> '  foo'");
  t.is (rightJustify ("föo", 5), "  föo", "rightJustify föo,5 -> '  föo'");

  // std::string printable (const std::string&);
  t.is (printable ("f\ro\no\tb\va\vr"), "f\\ro\\no\\tb\\va\\vr", "printable f\\ro\\no\\tb\\va\\vr --> f\\\\ro\\\\no\\\\tb\\\\va\\\\vr");
  t.is (printable ("foobar"),           "foobar",                "printable foobar --> foobar");

  // std::string printable (char);
  t.is (printable ('\r'), "\\r", "printable \\r --> \\\\r");
  t.is (printable ('\n'), "\\n", "printable \\n --> \\\\n");
  t.is (printable ('\f'), "\\f", "printable \\f --> \\\\f");
  t.is (printable ('\t'), "\\t", "printable \\t --> \\\\t");
  t.is (printable ('\v'), "\\v", "printable \\v --> \\\\v");
  t.is (printable ('x'), "x",    "printable x --> x");

  // std::string obfuscateText (const std::string&);
  t.is (obfuscateText ("foo"),                      "xxx",                      "obfuscateText 'foo' --> 'xxx'");
  t.is (obfuscateText ("\x1b[33mfoo\x1b[0m"),         "\x1b[33mxxx\x1b[0m",         "obfuscateText '<red>foo</red>' --> '<red>xxx</red>'");
  t.is (obfuscateText ("one\x1b[33mtwo\x1b[0mthree"), "xxx\x1b[33mxxx\x1b[0mxxxxx", "obfuscateText 'one<red>two</red>three' --> 'xxx<red>xxx</red>xxxxx'");

  t.print_results();
  return !t.success();
}

////////////////////////////////////////////////////////////////////////////////
