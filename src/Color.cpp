#include <Color.h>
#include <shared.h>
#include <format.h>

#include <array>
#include <cstdlib>
#include <format>
#include <tjg/utility.hpp>
#include <utility>
#include <variant>

namespace {

constexpr auto color_names = std::array<std::string_view, 9>{
  "none", "black", "red", "green", "yellow", "blue", "magenta", "cyan", "white"
};

int find_color_name(std::string_view input) {
  for (std::size_t i=0; i != color_names.size(); ++i) {
    if (color_names[i] == input)
      return static_cast<int>(i);
  }
  return -1;
} // find_color_name

[[nodiscard]] constexpr tjg::color::color_t to_bright(tjg::color::color_t clr) noexcept {
  if (!std::holds_alternative<tjg::color::term_color>(clr))
    return clr;
  auto val = std::to_underlying(std::get<tjg::color::term_color>(clr)) | 0x08;
  return tjg::enum_cast<tjg::color::term_color>(val);
}

[[nodiscard]] constexpr
tjg::color::color_t indexed_color(int index) noexcept {
  if (index >= 256)
    return tjg::color::no_color;
  if (index < 16)
    return tjg::enum_cast<tjg::color::term_color>(index);
  if (index < 232)
    return tjg::color::cube_color{index - 16};
  return tjg::color::gray_color{index - 232};
} // indexed_color

std::string to_string(tjg::color::color_t clr) {
  if (std::holds_alternative<tjg::color::no_color_t>(clr)) return "none";

  if (std::holds_alternative<tjg::color::rgb>(clr)) {
    auto val = static_cast<tjg::color::rgb::value_type>(std::get<tjg::color::rgb>(clr));
    return std::format("{:#08x}", val);
  }

  if (std::holds_alternative<tjg::color::term_color>(clr)) {
    auto val = std::to_underlying(std::get<tjg::color::term_color>(clr));
    auto result = std::string{};
    result.reserve(16);
    constexpr auto bright_black_value =
                              std::to_underlying(tjg::color::term_color::bright_black);
    if (val >= bright_black_value) {
      result = "bright ";
      val -= bright_black_value;
    }
    result += color_names[val + 1];
    return result;
  }

  auto val = unsigned{0};
  if (std::holds_alternative<tjg::color::cube_color>(clr))
    val = std::get<tjg::color::cube_color>(clr).index() +  16;
  else if (std::holds_alternative<tjg::color::gray_color>(clr))
    val = std::get<tjg::color::gray_color>(clr).index() + 232;
  return std::format("color{}", val);
} // to_string

} // local

namespace Style {

////////////////////////////////////////////////////////////////////////////////
// Supports the following constructs:
//   [bright] [color] [on color] [bright] [underline]
//
// Where [color] is one of:
//   black
//   red
//   ...
//   grayN    0 <= N <= 23     fg 38;5;232 + N              bg 48;5;232 + N
//   greyN    0 <= N <= 23     fg 38;5;232 + N              bg 48;5;232 + N
//   colorN   0 <= N <= 255    fg 38;5;N                    bg 48;5;N
//   rgbRGB   0 <= R,G,B <= 5  fg 38;5;16 + R*36 + G*6 + B  bg 48;5;16 + R*36 + G*6 + B
//   0xRRGGBB 0 <= R,G,B <= FF fg 38;2;R;G;B                bg 48;2;R;G;B
auto Parse(const std::string& spec) -> tjg::color::text_style {
  // Split spec into words.
  auto words = split(spec, ' ');

  // Parse foreground and background independently.
  tjg::color::color_t fg_value = tjg::color::no_color;
  tjg::color::color_t bg_value = tjg::color::no_color;

  auto emph = tjg::color::emphasis{};

  tjg::color::color_t* valptr = &fg_value;
  bool bright = false;
  int index   = -1;
  for (auto& word : words) {
    word = lowerCase(trim(word));

         if (word == "bold")      emph |= tjg::color::emphasis::bold;
    else if (word == "bright")    bright = true;
    else if (word == "underline") emph |= tjg::color::emphasis::underline;
    else if (word == "inverse" || word == "reverse")
                                  emph |= tjg::color::emphasis::reverse;
    else if (word == "strike")    emph |= tjg::color::emphasis::strike;
    else if (word == "italic")    emph |= tjg::color::emphasis::italic;
    else if (word == "faint" || word == "dim")
                                  emph |= tjg::color::emphasis::faint;
    else if (word == "on") {
      if (bright) *valptr = to_bright(*valptr);
      valptr = &bg_value;
      bright = false;
    }

    // X where X is one of black, red, blue ...
    else if ((index = find_color_name(word)) != -1) {
      if (index > 0)
        *valptr = tjg::enum_cast<tjg::color::term_color>(index - 1);
    }

    // greyN/grayN, where 0 <= N <= 23.
    else if (!word.compare(0, 4, "grey", 4)
          || !word.compare(0, 4, "gray", 4))
    {
      index = strtol(word.substr(4).c_str(), nullptr, 10);
      if (index < 0 || index > 23)
        throw std::format("The color '{}' is not recognized.", word);
      *valptr = tjg::color::gray_color{index};
    }

    // rgbRGB, where 0 <= R,G,B <= 5.
    else if (!word.compare(0, 3, "rgb", 3)) {
      index = strtol(word.substr(3).c_str(), nullptr, 10);
      if (word.length() != 6 || index < 0 || index > 555)
        throw std::format("The color '{}' is not recognized.", word);

      int r = strtol(word.substr(3, 1).c_str(), nullptr, 10);
      int g = strtol(word.substr(4, 1).c_str(), nullptr, 10);
      int b = strtol(word.substr(5, 1).c_str(), nullptr, 10);
      if (   r < 0 || r > 5
          || g < 0 || g > 5
          || b < 0 || b > 5)
        throw std::format("The color '{}' is not recognized.", word);
      *valptr = tjg::color::cube_color{r, g, b};
    }

    // colorN, where 0 <= N <= 255.
    else if (!word.compare(0, 5, "color", 5)) {
      index = strtol(word.substr(5).c_str(), nullptr, 10);
      if (index < 0 || index > 255)
        throw std::format("The color '{}' is not recognized.", word);
      *valptr = indexed_color(index);
    }

    // 0xX where 0 <= X <= 0xFFFFFF.
    else if (!word.compare(0, 2, "0x", 2)) {
      auto color = strtoul(word.c_str (), nullptr, 16);
      if (color > 0x00FFFFFF)
        throw std::format("The color '{}' is not recognized.", word);
      *valptr = tjg::color::rgb{static_cast<tjg::color::rgb::value_type>(color)};
    }
    else if (!word.empty())
      throw std::format("The color '{}' is not recognized.", word);
  }

  if (bright) *valptr = to_bright(*valptr);

  return tjg::color::text_style{fg_value, bg_value, emph};

} // Parse

auto Spec(const tjg::color::text_style& ts) -> std::string {
  if (ts.empty()) return "";

  auto desc = std::string{};
  desc.reserve(64);

  if (ts.is_strike())    desc += " strike";
  if (ts.is_underline()) desc += " underline";
  if (ts.is_faint())     desc += " faint";
  if (ts.is_bold())      desc += " bold";
  if (ts.is_italic())    desc += " italic";
  if (ts.is_reverse())   desc += " inverse";

  if (ts.has_fg()) {
    desc += ' ';
    desc += to_string(ts.fg());
  }

  if (ts.has_bg()) {
    desc += " on ";
    desc += to_string(ts.bg());
  }

  if (!desc.empty()) desc.erase(0, 1);
  return desc;
} // Spec

} // Style
