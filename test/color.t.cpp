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

#include <Color.h>
#include <tjg/strip_ansi.hpp>
#include <cstdio>
#include <test.h>

namespace {

} // local

////////////////////////////////////////////////////////////////////////////////
int main (int, char**) {
  auto t = UnitTest{48 + 256 + 256 + 6*6*6 + 6*6*6 + 1 + 24 + 24 + 7 + 6 + 12 + 13*3};

  namespace clr = tjg::color;
  using term = clr::term_color;
  using rgb  = clr::rgb;
  using cube = clr::cube;
  using gray = clr::gray;

  auto name = std::string_view{"No Name"};

  auto test_style = [&](const clr::text_style& actual,
                        const clr::text_style& expect)
  {
    auto on_fail = [&]() -> std::string {
      return std::format("# expected: {:?}\n"
                         "#      got: {:?}", expect, actual);
    };
    t.ok((actual == expect), name, on_fail);
  }; // test_style

  auto test_parse = [&](std::string_view spec, const clr::text_style& expect) {
    auto actual = Style::Parse(spec);
    test_style(actual, expect);
  }; // test_parse

  auto test_spec = [&](const clr::text_style& style, std::string_view expect) {
    auto actual = Style::Spec(style);
    auto desc   = std::format("{}: Style::Spec({:?}) -> '{}'", name, style, expect);
    t.is(actual, std::string{expect}, desc);
  }; // test_spec

  // Names matched to values.
  name = "Name/Value Match";
  test_parse(""       , clr::text_style{});
  test_parse("black"  , fg(term::black));
  test_parse("red"    , fg(term::red));
  test_parse("green"  , fg(term::green));
  test_parse("yellow" , fg(term::yellow));
  test_parse("blue"   , fg(term::blue));
  test_parse("magenta", fg(term::magenta));
  test_parse("cyan"   , fg(term::cyan));
  test_parse("white"  , fg(term::white));
  test_parse("bright black"  , fg(term::bright_black));
  test_parse("bright red"    , fg(term::bright_red));
  test_parse("bright green"  , fg(term::bright_green));
  test_parse("bright yellow" , fg(term::bright_yellow));
  test_parse("bright blue"   , fg(term::bright_blue));
  test_parse("bright magenta", fg(term::bright_magenta));
  test_parse("bright cyan"   , fg(term::bright_cyan));
  test_parse("bright white"  , fg(term::bright_white));

  // Canonical names for terminal palette entries.
  name = "Canonical";
  test_spec(fg(term::red).bg(term::black)       , "red on black");
  test_spec(fg(term::bright_red).bg(term::black), "bright red on black");
  test_spec(fg(term::red).bg(term::black).bold(), "bold red on black");
  test_spec(fg(term::red).bg(term::bright_black), "red on bright black");

  // Simple blending.
  {
    name = "Blending";
    auto color = fg(term::red);
    color.overlay(bg(term::white));
    test_spec(color, "red on white");

    color = fg(term::red).underline().bold();
    color.overlay(bg(term::bright_white));
    test_spec(color, "underline bold red on bright white");

    // Blending with conflicts.
    color = fg(term::red).bg(term::white);
    color.overlay(bg(term::blue));
    test_spec(color, "red on blue");

    color = fg(term::red).bg(term::white);
    color.overlay(fg(term::blue).bg(term::magenta));
    test_spec(color, "blue on magenta");

    // Blending preserves independent channel representations.
    color = fg(term::red).bg(term::black);
    color.overlay(fg(term::blue));
    test_spec(color, "blue on black");
  }

  // Now the dumb show of every color and its code.
  name = "Dumb Show";
  test_parse("red"               , fg(term::red));
  test_parse("bold red"          , fg(term::red).bold());
  test_parse("underline red"     , fg(term::red).underline());
  test_parse("underline bold red", fg(term::red).underline().bold());

  // 16-color foregrounds.
  name = "16-color Foreground";
  test_parse("black"  , fg(term::black  ));
  test_parse("red"    , fg(term::red    ));
  test_parse("green"  , fg(term::green  ));
  test_parse("yellow" , fg(term::yellow ));
  test_parse("blue"   , fg(term::blue   ));
  test_parse("magenta", fg(term::magenta));
  test_parse("cyan"   , fg(term::cyan   ));
  test_parse("white"  , fg(term::white  ));

  // 16-color backgrounds.
  name = "16-color Background";
  test_parse("on bright black", bg(term::bright_black));

  test_parse("on black"  , bg(term::black  ));
  test_parse("on red"    , bg(term::red    ));
  test_parse("on green"  , bg(term::green  ));
  test_parse("on yellow" , bg(term::yellow ));
  test_parse("on blue"   , bg(term::blue   ));
  test_parse("on magenta", bg(term::magenta));
  test_parse("on cyan"   , bg(term::cyan   ));
  test_parse("on white"  , bg(term::white  ));

  auto to_color = [](int idx) -> clr::color_t {
    if (idx < 0 || idx > 255)
      return {clr::no_color};
    if (idx < 16)
      return {tjg::enum_cast<term>(idx)};
    if (idx < 232)
      return {cube{idx -  16}};
    return {gray{idx - 232}};
  }; // to_color

  // 256-color, basic colors.
  name = "256-Color Foreground";
  for (int i = 0; i < 256; ++i)
    test_parse(std::format("color{}", i), fg(to_color(i)));

  name = "256-Color Background";
  for (int i = 0; i < 256; ++i)
    test_parse(std::format("on color{}", i), bg(to_color(i)));

  // RGB Color Cube.
  name = "RGB Cube Foreground";
  for (int r = 0; r < 6; ++r) {
    for (int g = 0; g < 6; ++g) {
      for (int b = 0; b < 6; ++b) {
        auto spec = std::format("rgb{}{}{}", r, g, b);
        test_parse(spec, fg(cube{r, g, b}));
      }
    }
  }

  // RGB Color Cube.
  name = "RGB Cube Background";
  for (int r = 0; r < 6; ++r) {
    for (int g = 0; g < 6; ++g) {
      for (int b = 0; b < 6; ++b) {
        auto spec = std::format("on rgb{}{}{}", r, g, b);
        test_parse(spec, bg(cube{r, g, b}));
      }
    }
  }

  name = "Gray Foreground";
  // 256-color, grays.
  // grey == gray.
  test_parse("gray", fg(gray{0}));
  test_parse("grey", fg(gray{0}));

  for (int i = 0; i < 24; ++i)
    test_parse(std::format("gray{}", i), fg(gray{i}));

  name = "Gray Background";
  for (int i = 0; i < 24; ++i)
    test_parse(std::format("on gray{}", i), bg(gray{i}));

  name = "TrueColor";
  // 24-bit color
  test_parse("0x0a1b2c"               , fg(rgb{0x0a1b2c}));
  test_parse("0x0a1b2c on color127"   , fg(rgb{0x0a1b2c}).bg(to_color(127)));
  test_parse("red on 0x0a1b2c"        , fg(term::red).bg(clr::rgb{0x0a1b2c}));
  test_parse("bold red on 0x0a1b2c"   , fg(term::red).bg(clr::rgb{0x0a1b2c}).bold());
  test_parse("0x0a1b2c on bright red" , fg(rgb{0x0a1b2c}).bg(term::bright_red));
  test_parse("0x010101 on grey0"      , fg(rgb{0x010101}).bg(gray{0}));
  test_parse("0x101010 on grey23"     , fg(rgb{0x101010}).bg(gray{23}));

  // std::string tjg::strip_ansi (const std::string&);
  t.is(tjg::strip_ansi(""),                  "",    "tjg::strip_ansi '' -> ''");
  t.is(tjg::strip_ansi("foo"),               "foo", "tjg::strip_ansi 'foo' -> 'foo'");
  t.is(tjg::strip_ansi("f\033[1mo\033[0mo"), "foo", "tjg::strip_ansi 'f<b>o</b>o' -> 'foo'");

  // Native SGR generation.
  t.is(clr::to_sgr(Style::Parse("rgb012 on bright yellow")), "\033[38;5;24;103m", "tjg::color::to_sgr combines indexed foreground and bright terminal background");
  t.is(clr::to_sgr(Style::Parse("0x0F1E2D")), "[38;2;15;30;45m", "tjg::color::to_sgr '0x0F1E2D' --> ^[[38;2;15;30;45m");

  // Native terminal reset.
  t.is(std::string{clr::sgr_reset()}, "[0m", "tjg::color::sgr_reset --> ^[[0m");

  // Specification round trips preserve independent brightness and color kinds.
  for (const auto* spec : {"bright red on cyan", "red on bright cyan",
                           "bright red on bright cyan", "0x010203 on gray4"})
  {
    const auto style     = Style::Parse(spec);
    const auto canonical = Style::Spec(style);
    name = "style specification round trip";
    test_style(Style::Parse(canonical), style);
    t.ok(tjg::strip_ansi(tjg::color::wrap_sgr(style, "sample")) == "sample",
          "styled text retains its visible content");
  }

  {
    auto style = clr::bold().fg(term::bright_red).bg(term::bright_blue);
    style.overlay(fg(term::green));
    test_spec(style, "bold green on bright blue");
    style.overlay(bg(term::cyan));
    test_spec(style, "bold green on cyan");
    const auto unchanged = style;
    style.overlay(clr::text_style{});
    name = "empty overlay leaves style unchanged";
    test_style(style, unchanged);
    t.is(clr::to_sgr(Color{}), "", "empty style emits no opening SGR");
  }

  // Emphasis keywords, aliases, and canonical specification order.
  using Em = clr::emphasis;
  const auto all_emphasis = Em::strike | Em::underline | Em::faint
                          | Em::bold   | Em::italic    | Em::reverse;
  const struct {
    const char* input;
    clr::text_style expected;
    const char* canonical;
  } emphasis_cases[] = {
    {"strike"                 , clr::strike()            , "strike"},
    {"STRIKE UNDERLINE"       , clr::strike().underline(), "strike underline"},
    {"strike strike"          , clr::strike()            , "strike"},
    {"red on strike color173" , fg(term::red).strike().bg(to_color(173)),
                                "strike red on color173"},
    {"italic",  clr::italic(),  "italic" },
    {"faint",   clr::faint(),   "faint"  },
    {"dim",     clr::faint(),   "faint"  },
    {"reverse", clr::reverse(), "inverse"},
    {"inverse", clr::reverse(), "inverse"},
    {"ITALIC DIM REVERSE", clr::italic().faint().reverse(),
                           "faint italic inverse"},
    {"reverse underline italic bold strike dim bright red on bright blue",
       fg(term::bright_red).bg(term::bright_blue).emph(all_emphasis),
       "strike underline faint bold italic inverse bright red on bright blue"},
    {"red on italic faint reverse color173",
       fg(term::red).italic().faint().reverse().bg(to_color(173)),
       "faint italic inverse red on color173"},
    {"italic italic dim faint reverse inverse",
       clr::text_style{Em::italic | Em::faint | Em::reverse},
       "faint italic inverse"},
  }; // emphasis_cases

  for (const auto& test_case : emphasis_cases) {
    const auto description = std::string(test_case.input);
    test_parse(test_case.input, test_case.expected);
    test_spec(test_case.expected, std::string_view{test_case.canonical});
    test_parse(Style::Spec(test_case.expected), test_case.expected);
  }

  t.print_results();
  return !t.success();
} // main

////////////////////////////////////////////////////////////////////////////////
