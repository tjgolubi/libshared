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

#include <Palette.h>
#include <Color.h>
#include <test.h>

////////////////////////////////////////////////////////////////////////////////
int main (int, char**)
{
  UnitTest t (3);

  Palette p;
  t.ok (p.size () >= 8, "Palette.size at least 8");

  p.enabled = true;
  t.ok (p.next () == Style::Parse("white on red"), "Palette provides color when enabled");
  p.enabled = false;
  t.ok (p.next () == Color{},               "Palette suppresses color when disabled");
  p.enabled = true;

  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 0"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 1"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 2"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 3"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 4"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 5"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 6"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 7"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 8"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 9"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 10"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 11"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 12"));
  t.diag ("Repeating...");
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 1"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 2"));

  t.diag ("Disabled...");
  p.enabled = false;
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 1"));
  t.diag (tjg::color::wrap_sgr(p.next (), "palette entry 2"));
  p.enabled = true;

  t.print_results();
  return !t.success();
}

////////////////////////////////////////////////////////////////////////////////

