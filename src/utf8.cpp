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

#include <utf8.h>
#include <wcwidth.h>

////////////////////////////////////////////////////////////////////////////////
// Converts '0'     -> 0
//          '9'     -> 9
//          'a'/'A' -> 10
//          'f'/'F' -> 15
#define XDIGIT(x) ((x) >= '0' && (x) <= '9' ? ((x) - '0') : \
                   (x) >= 'a' && (x) <= 'f' ? ((x) + 10 - 'a') : \
                   (x) >= 'A' && (x) <= 'F' ? ((x) + 10 - 'A') : 0)

namespace {

constexpr std::uint32_t hex_value(char ch) noexcept {
  if ('0' <= ch && ch <= '9') return static_cast<std::uint32_t>(ch - '0');
  if ('A' <= ch && ch <= 'F') return static_cast<std::uint32_t>(ch - 'A' + 10);
  if ('a' <= ch && ch <= 'f') return static_cast<std::uint32_t>(ch - 'a' + 10);
  return 0;
}

} // local

////////////////////////////////////////////////////////////////////////////////
// Note: Assumes 4-digit hex codepoints:
//         xxxx
//         \uxxxx
//         U+xxxx
char32_t utf8_codepoint(std::string_view input) {
  auto codepoint = std::uint32_t{0};
  auto length = input.size();

  // U+xxxx, \uxxxx
  if (length >= 6 && ((input[0] == 'U'  && input[1] == '+')
                   || (input[0] == '\\' && input[1] == 'u')))
  {
    codepoint = hex_value(input[2]) << 12
              | hex_value(input[3]) <<  8
              | hex_value(input[4]) <<  4
              | hex_value(input[5]);
  }
  else if (length >= 4) {
    codepoint = hex_value(input[0]) << 12
              | hex_value(input[1]) <<  8
              | hex_value(input[2]) <<  4
              | hex_value(input[3]);
  }

  return static_cast<char32_t>(codepoint);
} // utf8_codepoint

////////////////////////////////////////////////////////////////////////////////
// http://en.wikipedia.org/wiki/UTF-8
std::string utf8_character(char32_t codepoint) {
  auto out = std::string{};
  out.resize(4);

  // 0xxxxxxx -> 0xxxxxxx
  if (codepoint < 0x80) {
    sequence[0] = static_cast<char>(codepoint);
    out.resize(1);
  }

  // 00000yyy yyxxxxxx -> 110yyyyy 10xxxxxx
  else if (codepoint < 0x800) {
    sequence[0] = static_cast<char>(0xC0 | (codepoint & 0x7C0) >> 6);
    sequence[1] = static_cast<char>(0x80 | (codepoint & 0x3F));
    out.resize(2);
  }

  // zzzzyyyy yyxxxxxx -> 1110zzzz 10yyyyyy 10xxxxxx
  else if (codepoint < 0x10000) {
    sequence[0] = static_cast<char>(0xE0 | (codepoint & 0xF000) >> 12);
    sequence[1] = static_cast<char>(0x80 | (codepoint & 0xFC0)  >> 6);
    sequence[2] = static_cast<char>(0x80 | (codepoint & 0x3F));
    out.resize(3);
  }

  // 000wwwzz zzzzyyyy yyxxxxxx -> 11110www 10zzzzzz 10yyyyyy 10xxxxxx
  else if (codepoint < 0x110000) {
    sequence[0] = static_cast<char>(0xF0 | (codepoint & 0x1C0000) >> 18);
    sequence[1] = static_cast<char>(0x80 | (codepoint & 0x03F000) >> 12);
    sequence[2] = static_cast<char>(0x80 | (codepoint & 0x0FC0)   >> 6);
    sequence[3] = static_cast<char>(0x80 | (codepoint & 0x3F));
    out.resize(4);
  }
  else {
    out.resize(0);
  }

  return out;
} // utf8_character

namespace {

////////////////////////////////////////////////////////////////////////////////
constexpr std::size_t utf8_sequence(char lead) {
  const auto character = static_cast<unsigned char>(lead);

  if ((character & 0xE0) == 0xC0)
    return 2;

  if ((character & 0xF0) == 0xE0)
    return 3;

  if ((character & 0xF8) == 0xF0)
    return 4;

  return 1;
} // utf8_sequence

////////////////////////////////////////////////////////////////////////////////
// Iterates along a UTF8 string.
//   - argument i counts bytes advanced through the string
//   - returns the next character
char32_t utf8_next_char(std::string_view input, std::string::size_type& pos) {
  // How many bytes in the sequence?
  auto length = utf8_sequence(input[pos]);
  pos += length;

  switch (length) {
  // 0xxxxxxx -> 0xxxxxxx
    case 1: return static_cast<unsigned char>(input[pos - 1]);

  // 110yyyyy 10xxxxxx -> 00000yyy yyxxxxxx
    case 2: return ((static_cast<unsigned char>(input[pos - 2]) & 0x1F) << 6)
                  | (static_cast<unsigned char>(input[pos - 1]) & 0x3F);

  // 1110zzzz 10yyyyyy 10xxxxxx -> zzzzyyyy yyxxxxxx
    case 3: return ((static_cast<unsigned char>(input[pos - 3]) & 0xF)  << 12)
                 | ((static_cast<unsigned char>(input[pos - 2]) & 0x3F) <<  6)
                 |  (static_cast<unsigned char>(input[pos - 1]) & 0x3F);

  // 11110www 10zzzzzz 10yyyyyy 10xxxxxx -> 000wwwzz zzzzyyyy yyxxxxxx
    case 4: return ((static_cast<unsigned char>(input[pos - 4]) & 0x7)  << 18)
                 | ((static_cast<unsigned char>(input[pos - 3]) & 0x3F) << 12)
                 | ((static_cast<unsigned char>(input[pos - 2]) & 0x3F) <<  6)
                 |  (static_cast<unsigned char>(input[pos - 1]) & 0x3F);
    default: return 0;
  }
} // utf8_next_char

} // local

////////////////////////////////////////////////////////////////////////////////
// Length of a string in characters.
std::size_t utf8_length(std::string_view str) {
  auto charLength = str.size();

  // Decrement the number of bytes for each byte that matches 0b10??????
  // this way only the first byte of any utf8 sequence is counted.
  for (auto c : str) {
    // Extract the first two bits and check whether they are 10
    if ((static_cast<unsigned char>(c) & 0xC0) == 0x80)
      --charLength;
  }

  return charLength;
} // utf8_length

////////////////////////////////////////////////////////////////////////////////
std::size_t utf8_width(char32_t ucs) noexcept {
    int width = widechar_wcwidth(static_cast<std::uint32_t>(ucs));

    if (width >= 0)
      return static_cast<std::size_t>(width);

    // Interpret widened characters as 2 chars
    if (width == widechar_widened_in_9)
      return 2;

    // Interpret ambiguous east-asian characters as 1 char
    // This includes accented characters like á or é
    if (width == widechar_ambiguous)
      return 1;

    // Interpret Private Use Area (PUA) characters as 1 char for Nerd Fonts
    if (width == widechar_private_use)
      return 1;

    // Emoji pictographs (U+1F300+) — width 2 in modern terminals
    if ( (ucs >= 0x1F300 && ucs <= 0x1F9FF)  // Misc Symbols, Pictographs, Emoticons, Supplemental
      || (ucs >= 0x1FA00 && ucs <= 0x1FAFF)) // Symbols and Pictographs Extended-A
      return 2;

    // Common symbols — width 1 in modern terminals
    if ( (ucs >= 0x2190 && ucs <= 0x21FF)  // Arrows
      || (ucs >= 0x2300 && ucs <= 0x23FF)  // Misc Technical
      || (ucs >= 0x25A0 && ucs <= 0x25FF)  // Geometric Shapes
      || (ucs >= 0x2600 && ucs <= 0x26FF)  // Misc Symbols
      || (ucs >= 0x2700 && ucs <= 0x27BF)) // Dingbats
      return 1;

    // Variation selectors — zero width
    if (ucs >= 0xFE00 && ucs <= 0xFE0F)
      return 0;

    // All other negative values
    return 0;
} // utf8_width

////////////////////////////////////////////////////////////////////////////////
// Width of a string in character cells.
std::size_t utf8_width(std::string_view str) {
  auto length = std::size_t{0};
  char32_t c;
  for (auto pos = std::size_t{0}; pos < str.size(); ) {
    auto c = utf8_next_char(str, pos);
    // utf8_width() counts control characters, including newlines, as zero columns.
    length += utf8_width(c);
  }
  return length;
} // utf8_width

////////////////////////////////////////////////////////////////////////////////
std::size_t utf8_text_length(std::string_view str) {
  auto charLength = str.size();
  bool in_color = false;

  // Decrement the number of bytes for each byte that matches 0b10??????
  // this way only the first byte of any utf8 sequence is counted.
  for (auto c : str) {
    if (in_color) {
      if (c == 'm')
        in_color = false;
      --charLength;
      continue;
    }
    if (c == '\x1b') {
      in_color = true;
      --charLength;
      continue;
    }
    // Extract the first two bits and check whether they are 10
    if ((static_cast<unsigned char>(c) & 0xC0) == 0x80)
      --charLength;
  }

  return charLength;
} // utf8_text_length

////////////////////////////////////////////////////////////////////////////////
std::size_t utf8_text_width(std::string_view str) {
  bool in_color = false;
  auto length = std::size_t{0};
  for (auto pos = std::size_t{0}; pos < str.size(); ) {
    auto c = utf8_next_char(str, pos);
    if (in_color) {
      if (c == 'm')
        in_color = false;
      continue;
    }
    if (c == '\x1b') {
      in_color = true;
      continue;
    }
    length += utf8_width(c);
  }
  return length;
} // utf8_text_width

////////////////////////////////////////////////////////////////////////////////
std::string_view utf8_substr(std::string_view input,
                             std::size_t start, std::size_t length /* = npos */)
{
  if (length == 0)
    return {};

  // Find the starting index.
  auto index_start = std::size_t{0};
  for (auto pos = std::size_t{0}; pos < start; ++pos)
    utf8_next_char(input, index_start);

  if (length == std::string_view::npos)
    return input.substr(index_start);

  auto index_end = index_start;
  for (auto pos = std::size_t{0}; pos < length; ++pos)
    utf8_next_char(input, index_end);

  return input.substr (index_start, index_end - index_start);
} // utf8_substr

////////////////////////////////////////////////////////////////////////////////
// Truncate a UTF-8 string to fit within a target display width.
// Unlike substr which counts characters, this counts display columns.
std::string_view utf8_truncate_to_width (std::string_view input,
                                         std::size_t target_width)
{
  auto current_width = std::size_t{0};
  auto pos = std::string::size_type{0};
  auto last_safe = pos;

  for (auto pos = std::size_t{0}; pos < input.size(); ) {
    auto c = utf8_next_char(input, pos);
    auto w = utf8_width(c);
    if (current_width + w > target_width)
      break;
    current_width += w;
    last_safe = pos;
  }

  return input.substr(0, last_safe);
} // utf8_truncate_to_width

