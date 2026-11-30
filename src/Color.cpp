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
#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <tjg/utility.hpp>
#include <utility>
#include <variant>
#include <cstdlib>
#include <format>
#include <format.h>
#include <shared.h>
#include <sstream>
#include <iomanip>

// uint to string lookup table for Color::_colorize()
// _colorize() gets called _a lot_, having this lookup table is a cheap
// performance optimization.
const char *colorstring[] = {
    "0",   "1",   "2",   "3",   "4",   "5",   "6",   "7",   "8",   "9",
   "10",  "11",  "12",  "13",  "14",  "15",  "16",  "17",  "18",  "19",
   "20",  "21",  "22",  "23",  "24",  "25",  "26",  "27",  "28",  "29",
   "30",  "31",  "32",  "33",  "34",  "35",  "36",  "37",  "38",  "39",
   "40",  "41",  "42",  "43",  "44",  "45",  "46",  "47",  "48",  "49",
   "50",  "51",  "52",  "53",  "54",  "55",  "56",  "57",  "58",  "59",
   "60",  "61",  "62",  "63",  "64",  "65",  "66",  "67",  "68",  "69",
   "70",  "71",  "72",  "73",  "74",  "75",  "76",  "77",  "78",  "79",
   "80",  "81",  "82",  "83",  "84",  "85",  "86",  "87",  "88",  "89",
   "90",  "91",  "92",  "93",  "94",  "95",  "96",  "97",  "98",  "99",
  "100", "101", "102", "103", "104", "105", "106", "107", "108", "109",
  "110", "111", "112", "113", "114", "115", "116", "117", "118", "119",
  "120", "121", "122", "123", "124", "125", "126", "127", "128", "129",
  "130", "131", "132", "133", "134", "135", "136", "137", "138", "139",
  "140", "141", "142", "143", "144", "145", "146", "147", "148", "149",
  "150", "151", "152", "153", "154", "155", "156", "157", "158", "159",
  "160", "161", "162", "163", "164", "165", "166", "167", "168", "169",
  "170", "171", "172", "173", "174", "175", "176", "177", "178", "179",
  "180", "181", "182", "183", "184", "185", "186", "187", "188", "189",
  "190", "191", "192", "193", "194", "195", "196", "197", "198", "199",
  "200", "201", "202", "203", "204", "205", "206", "207", "208", "209",
  "210", "211", "212", "213", "214", "215", "216", "217", "218", "219",
  "220", "221", "222", "223", "224", "225", "226", "227", "228", "229",
  "230", "231", "232", "233", "234", "235", "236", "237", "238", "239",
  "240", "241", "242", "243", "244", "245", "246", "247", "248", "249",
  "250", "251", "252", "253", "254", "255"
};

////////////////////////////////////////////////////////////////////////////////
static struct
{
  Color::color_id id;
  std::string english_name;
  int index;                    // offset red=3 (therefore fg=33, bg=43)
} allColors[] =
{
  // Color.h enum    English     Index
  { Color::nocolor,  "none",     0},
  { Color::black,    "black",    1}, // fg 29+0  bg 39+0
  { Color::red,      "red",      2},
  { Color::green,    "green",    3},
  { Color::yellow,   "yellow",   4},
  { Color::blue,     "blue",     5},
  { Color::magenta,  "magenta",  6},
  { Color::cyan,     "cyan",     7},
  { Color::white,    "white",    8},

};

#define NUM_COLORS (sizeof (allColors) / sizeof (allColors[0]))

////////////////////////////////////////////////////////////////////////////////
Color::Color ()
: _value (0)
{
}

////////////////////////////////////////////////////////////////////////////////
Color::Color (unsigned long int c)
: _value (0)
{
  if ((c & _COLOR_24BIT)) {
    if (!(c & _COLOR_HASFG)) _value &= ~_COLOR_24BIT_FG;
    if (!(c & _COLOR_HASBG)) _value &= ~_COLOR_24BIT_BG;

    _value = c & (_COLOR_24BIT | _COLOR_HASBG | _COLOR_HASFG |_COLOR_UNDERLINE |
                  _COLOR_INVERSE | _COLOR_BOLD | _COLOR_BRIGHT |
                  _COLOR_24BIT_BG | _COLOR_24BIT_FG);
  }

  else {
    if (!(c & _COLOR_HASFG)) _value &= ~_COLOR_FG;
    if (!(c & _COLOR_HASBG)) _value &= ~_COLOR_BG;

    _value = c & (_COLOR_256 | _COLOR_HASBG | _COLOR_HASFG |_COLOR_UNDERLINE |
                  _COLOR_INVERSE | _COLOR_BOLD | _COLOR_BRIGHT | _COLOR_BG |
                  _COLOR_FG);
  }
}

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
Color::Color (const std::string& spec)
: _value (0)
{
  // Split spec into words.
  auto words = split (spec, ' ');

  // Construct the color as two separate colors, then blend them later.  This
  // make it possible to declare a color such as "color1 on black", and have
  // the upgrade work properly.
  unsigned long int fg_value = 0;
  unsigned long int bg_value = 0;

  bool bg = false;
  int index;
  for (auto& word : words)
  {
    word = lowerCase (trim (word));

         if (word == "bold")      fg_value |= _COLOR_BOLD;
    else if (word == "bright")    bg_value |= _COLOR_BRIGHT;
    else if (word == "underline") fg_value |= _COLOR_UNDERLINE;
    else if (word == "inverse")   fg_value |= _COLOR_INVERSE;
    else if (word == "on")        bg = true;

    // X where X is one of black, red, blue ...
    else if ((index = find (word)) != -1)
    {
      if (index)
      {
        if (bg)
        {
          bg_value |= _COLOR_HASBG;
          bg_value |= index << 8;
        }
        else
        {
          fg_value |= _COLOR_HASFG;
          fg_value |= index;
        }
      }
    }

    // greyN/grayN, where 0 <= N <= 23.
    else if (! word.compare (0, 4, "grey", 4) ||
             ! word.compare (0, 4, "gray", 4))
    {
      index = strtol (word.substr (4).c_str (), nullptr, 10);
      if (index < 0 || index > 23)
        throw std::format ("The color '{}' is not recognized.", word);

      if (bg)
      {
        bg_value |= _COLOR_HASBG;
        bg_value |= (index + 232) << 8;
        bg_value |= _COLOR_256;
      }
      else
      {
        fg_value |= _COLOR_HASFG;
        fg_value |= index + 232;
        fg_value |= _COLOR_256;
      }
    }

    // rgbRGB, where 0 <= R,G,B <= 5.
    else if (! word.compare (0, 3, "rgb", 3))
    {
      index = strtol (word.substr (3).c_str (), nullptr, 10);
      if (word.length () != 6 ||
          index < 0 || index > 555)
        throw std::format ("The color '{}' is not recognized.", word);

      int r = strtol (word.substr (3, 1).c_str (), nullptr, 10);
      int g = strtol (word.substr (4, 1).c_str (), nullptr, 10);
      int b = strtol (word.substr (5, 1).c_str (), nullptr, 10);
      if (r < 0 || r > 5 ||
          g < 0 || g > 5 ||
          b < 0 || b > 5)
        throw std::format ("The color '{}' is not recognized.", word);

      index = 16 + r*36 + g*6 + b;

      if (bg)
      {
        bg_value |= _COLOR_HASBG;
        bg_value |= index << 8;
        bg_value |= _COLOR_256;
      }
      else
      {
        fg_value |= _COLOR_HASFG;
        fg_value |= index;
        fg_value |= _COLOR_256;
      }
    }

    // colorN, where 0 <= N <= 255.
    else if (! word.compare (0, 5, "color", 5))
    {
      index = strtol (word.substr (5).c_str (), nullptr, 10);
      if (index < 0 || index > 255)
        throw std::format ("The color '{}' is not recognized.", word);

      upgrade ();

      if (bg)
      {
        bg_value |= _COLOR_HASBG;
        bg_value |= index << 8;
        bg_value |= _COLOR_256;
      }
      else
      {
        fg_value |= _COLOR_HASFG;
        fg_value |= index;
        fg_value |= _COLOR_256;
      }
    }

    // 0xX where 0 <= X <= 0xFFFFFF.
    else if (! word.compare (0, 2, "0x", 2))
    {
      unsigned long int color = strtol (word.c_str (), nullptr, 16);
      if (color > 0x00FFFFFF)
        throw std::format ("The color '{}' is not recognized.", word);

      upgrade24b ();

      if (bg) {
        bg_value |= _COLOR_HASBG;
        bg_value |= color << 32;
        bg_value |= _COLOR_24BIT;
      }
      else
      {
        fg_value |= _COLOR_HASFG;
        fg_value |= color;
        fg_value |= _COLOR_24BIT;
      }
    }
    else if (!word.empty ())
      throw std::format ("The color '{}' is not recognized.", word);
  }

  // Now combine the fg and bg into a single color.
  _value = fg_value;
  blend (Color (bg_value));
}

////////////////////////////////////////////////////////////////////////////////
Color::Color (color_id fg)
: _value (0)
{
  if (fg != Color::nocolor)
  {
    _value |= _COLOR_HASFG;
    _value |= fg;
  }
}

////////////////////////////////////////////////////////////////////////////////
Color::Color (color_id fg, color_id bg, bool underline, bool bold, bool bright)
: _value (0)
{
  _value |= ((underline ? _COLOR_UNDERLINE : 0))
         |  ((bold      ? _COLOR_BOLD : 0))
         |  ((bright    ? _COLOR_BRIGHT : 0));

  if (bg != Color::nocolor)
  {
    _value |= _COLOR_HASBG;
    _value |= (bg << 8);
  }

  if (fg != Color::nocolor)
  {
    _value |= _COLOR_HASFG;
    _value |= fg;
  }
}

////////////////////////////////////////////////////////////////////////////////
bool Color::operator== (const Color& other) const
{
  return int(_value) == int(other);
}

////////////////////////////////////////////////////////////////////////////////
Color::operator std::string () const
{
  std::string description;
  if (_value & _COLOR_BOLD) description += "bold";

  if (_value & _COLOR_UNDERLINE)
    description += std::string (description.length () ? " " : "") + "underline";

  if (_value & _COLOR_INVERSE)
    description += std::string (description.length () ? " " : "") + "inverse";

  if (_value & _COLOR_HASFG)
    description += std::string (description.length () ? " " : "") + fg ();

  if (_value & _COLOR_HASBG)
  {
    description += std::string (description.length () ? " " : "") + "on";

    if (_value & _COLOR_BRIGHT)
      description += std::string (description.length () ? " " : "") + "bright";

    description += " " + bg ();
  }

  return description;
}

////////////////////////////////////////////////////////////////////////////////
Color::operator int () const
{
  return (int) _value;
}

////////////////////////////////////////////////////////////////////////////////
// If 'other' has styles that are compatible, merge them into this.  Colors in
// other take precedence.
void Color::blend (const Color& other)
{
  if (!other.nontrivial () || (*this) == other)
    return;

  Color c (other);
  _value |= (c._value & _COLOR_UNDERLINE);    // Always inherit underline.
  _value |= (c._value & _COLOR_INVERSE);      // Always inherit inverse.
  _value |= (c._value & _COLOR_BOLD);         // Always inherit bold.

  // 24 bit <-- 24 bit.
  if ((_value   & _COLOR_24BIT) ||
      (c._value & _COLOR_24BIT))
  {
    // Upgrade either color, if necessary.
    if (!(_value   & _COLOR_24BIT)) upgrade24b ();
    if (!(c._value & _COLOR_24BIT)) c.upgrade24b ();

    if (c._value & _COLOR_HASFG)
    {
      _value |= _COLOR_HASFG;                  // There is now a color.
      _value &= ~_COLOR_24BIT_FG;              // Remove previous color.
      _value |= (c._value & _COLOR_24BIT_FG);  // Apply other color.
    }

    if (c._value & _COLOR_HASBG)
    {
      _value |= _COLOR_HASBG;                  // There is now a color.
      _value &= ~_COLOR_24BIT_BG;              // Remove previous color.
      _value |= (c._value & _COLOR_24BIT_BG);  // Apply other color.
    }
  }
  // 16 <-- 16.
  else if (!(_value   & _COLOR_256) &&
           !(c._value & _COLOR_256))
  {
    _value |= (c._value & _COLOR_BRIGHT);     // Inherit bright.

    if (c._value & _COLOR_HASFG)
    {
      _value |= _COLOR_HASFG;                 // There is now a color.
      _value &= ~_COLOR_FG;                   // Remove previous color.
      _value |= (c._value & _COLOR_FG);       // Apply other color.
    }

    if (c._value & _COLOR_HASBG)
    {
      _value |= _COLOR_HASBG;                 // There is now a color.
      _value &= ~_COLOR_BG;                   // Remove previous color.
      _value |= (c._value & _COLOR_BG);       // Apply other color.
    }
  }
  else
  {
    // Upgrade either color, if necessary.
    if (!(_value   & _COLOR_256)) upgrade ();
    if (!(c._value & _COLOR_256)) c.upgrade ();

    // 256 <-- 256.
    if (c._value & _COLOR_HASFG)
    {
      _value |= _COLOR_HASFG;                  // There is now a color.
      _value &= ~_COLOR_FG;                    // Remove previous color.
      _value |= (c._value & _COLOR_FG);        // Apply other color.
    }

    if (c._value & _COLOR_HASBG)
    {
      _value |= _COLOR_HASBG;                  // There is now a color.
      _value &= ~_COLOR_BG;                    // Remove previous color.
      _value |= (c._value & _COLOR_BG);        // Apply other color.
    }
  }
}

////////////////////////////////////////////////////////////////////////////////
void Color::upgrade ()
{
  if ((_value & _COLOR_256) ||
      (_value & _COLOR_24BIT)) return;

  if (_value & _COLOR_HASFG)
  {
    unsigned int fg = _value & _COLOR_FG;
    _value &= ~_COLOR_FG;
    _value |= fg - 1;
  }

  if (_value & _COLOR_HASBG)
  {
    bool bright = _value & _COLOR_BRIGHT;
    unsigned int bg = (_value & _COLOR_BG) >> 8;
    _value &= ~_COLOR_BG;
    _value &= ~_COLOR_BRIGHT;
    _value |= (bright ? bg + 7 : bg - 1) << 8;
  }

  _value |= _COLOR_256;
}

////////////////////////////////////////////////////////////////////////////////
void Color::upgrade24b ()
{
  if (_value & _COLOR_24BIT) return;

  upgrade ();

  _value &= ~_COLOR_256;

  if (_value & _COLOR_HASFG)
  {
    unsigned int fg = _value & _COLOR_FG;
    _value &= ~_COLOR_FG;
    _value |= index2truecolor(fg);
  }

  if (_value & _COLOR_HASBG)
  {
    unsigned int bg = (_value & _COLOR_BG) >> 8;
    _value &= ~_COLOR_FG;
    _value |= ((unsigned long int)(index2truecolor(bg)) << 32);
  }

  _value |= _COLOR_24BIT;
}

////////////////////////////////////////////////////////////////////////////////
unsigned int Color::index2truecolor(unsigned int index) {
  unsigned int color = 0x0;

  if (index <= 8)
  {
    color |= (index & 1) * 0x800000;
    color |= (index & 2) * 0x004000;
    color |= (index & 4) * 0x000020;
  }
  else if (index <= 16)
  {
    color |= (index        & 1) * 0xFF0000;
    color |= ((index >> 1) & 1) * 0x00FF00;
    color |= ((index >> 2) & 1) * 0x0000FF;
  }
  else if (index <= 231)
  {
    index -= 16;
    color |= ((index / 36)    ) * 0x2a0000;
    color |= ((index % 36) / 6) * 0x002a00;
    color |= ((index %  6)    ) * 0x00002a;
  }
  else
  {
    color |= (index - 231) * 0x0a0a0a;
  }

  return color;
}

////////////////////////////////////////////////////////////////////////////////
std::string Color::colorize (const std::string& input) const
{
  std::string result;
  _colorize (result, input);
  return result;
}

////////////////////////////////////////////////////////////////////////////////
// Sample color codes:
//   red                  \033[31m
//   bold red             \033[91m
//   underline red        \033[4;31m
//   bold underline red   \033[1;4;31m
//
//   on red               \033[41m
//   on bright red        \033[101m
//
//   256 fg               \033[38;5;Nm
//   256 bg               \033[48;5;Nm
//
//   24 bit fg            \033[38;2;R;G;Bm
//   24 bit gg            \033[48;2;R;G;Bm
void Color::_colorize (std::string &result, const std::string& input) const
{
  if (!nontrivial ())
  {
    result += input;
    return;
  }

  int count = 0;

  result += "\033[";

  if (_value & _COLOR_BOLD)
  {
    result += '1';
    ++count;
  }

  if (_value & _COLOR_UNDERLINE)
  {
    if (count++) result += ';';
    result += '4';
  }

  if (_value & _COLOR_INVERSE)
  {
    if (count++) result += ';';
    result += '7';
  }

  if (_value & _COLOR_HASFG)
  {
    if (count++) result += ';';
    if (_value & _COLOR_24BIT)
    {
      result += "38;2;";
      result += std::to_string((_value >> 16) & 0xFF) + ';';
      result += std::to_string((_value >>  8) & 0xFF) + ';';
      result += std::to_string((_value)       & 0xFF);
    }
    else if (_value & _COLOR_256)
    {
      result += "38;5;";
      result += colorstring[(_value & _COLOR_FG)];
    }
    else
    {
      result += colorstring[(29 + (_value & _COLOR_FG))];
    }
  }

  if (_value & _COLOR_HASBG)
  {
    if (count++) result += ';';
    if (_value & _COLOR_24BIT)
    {
      result += "48;2;";
      result += std::to_string((_value >> 48) & 0xFF) + ';';
      result += std::to_string((_value >> 40) & 0xFF) + ';';
      result += std::to_string((_value >> 32) & 0xFF);
    }
    else if (_value & _COLOR_256)
    {
      result += "48;5;";
      result += colorstring[((_value & _COLOR_BG) >> 8)];
    }
    else
    {
      result += colorstring[((_value & _COLOR_BRIGHT ? 99 : 39) + ((_value & _COLOR_BG) >> 8))];
    }
  }

  result += 'm';
  result += input;
  result += "\033[0m";
}

////////////////////////////////////////////////////////////////////////////////
// Remove color codes from a string.
std::string Color::strip (const std::string& input)
{
  int length = input.length ();
  bool inside = false;
  std::string output;
  for (int i = 0; i < length; ++i)
  {
    if (inside)
    {
      if (input[i] == 'm')
        inside = false;
    }
    else
    {
      if (input[i] == 033)
        inside = true;
      else
        output += input[i];
    }
  }

  return output;
}

////////////////////////////////////////////////////////////////////////////////
std::string Color::colorize (const std::string& input, const std::string& spec)
{
  Color c (spec);
  return c.colorize (input);
}

////////////////////////////////////////////////////////////////////////////////
std::string Color::code () const
{
  if (! nontrivial ())
    return "";

  std::string result;

  // 24 bit color
  if (_value & _COLOR_24BIT)
  {
    if (_value & _COLOR_UNDERLINE)
      result += "\033[4m";

    if (_value & _COLOR_INVERSE)
      result += "\033[7m";

    if (_value & _COLOR_HASFG)
    {
      result += "\033[38;2;";
      result += std::to_string((_value >> 16) & 0xFF) + ';';
      result += std::to_string((_value >>  8) & 0xFF) + ';';
      result += std::to_string((_value)       & 0xFF);
      result += 'm';
    }

    if (_value & _COLOR_HASBG)
    {
      result += "\033[48;2;";
      result += std::to_string((_value >> 48) & 0xFF) + ';';
      result += std::to_string((_value >> 40) & 0xFF) + ';';
      result += std::to_string((_value >> 32) & 0xFF);
      result += 'm';
    }
  }

  // 256 color
  else if (_value & _COLOR_256)
  {
    if (_value & _COLOR_UNDERLINE)
      result += "\033[4m";

    if (_value & _COLOR_INVERSE)
      result += "\033[7m";

    if (_value & _COLOR_HASFG)
    {
      result += "\033[38;5;";
      result += colorstring[(_value & _COLOR_FG)];
      result += 'm';
    }

    if (_value & _COLOR_HASBG)
    {
      result += "\033[48;5;";
      result += colorstring[((_value & _COLOR_BG) >> 8)];
      result += 'm';
    }
  }

  // 16 color
  else
  {
    int count = 0;
    result += "\033[";

    if (_value & _COLOR_BOLD)
    {
      if (count++) result += ';';
      result += '1';
    }

    if (_value & _COLOR_UNDERLINE)
    {
      if (count++) result += ';';
      result += '4';
    }

    if (_value & _COLOR_INVERSE)
    {
      if (count++) result += ';';
      result += '7';
    }

    if (_value & _COLOR_HASFG)
    {
      if (count++) result += ';';
      result += colorstring[(29 + (_value & _COLOR_FG))];
    }

    if (_value & _COLOR_HASBG)
    {
      if (count++) result += ';';
      result += colorstring[((_value & _COLOR_BRIGHT ? 99 : 39) + ((_value & _COLOR_BG) >> 8))];
    }

    result += 'm';
  }

  return result;
}

////////////////////////////////////////////////////////////////////////////////
std::string Color::end () const
{
  if (nontrivial ())
    return "\033[0m";

  return "";
}

////////////////////////////////////////////////////////////////////////////////
bool Color::nontrivial () const
{
  return _value != 0;
}

////////////////////////////////////////////////////////////////////////////////
int Color::find (const std::string& input)
{
  for (unsigned int i = 0; i < NUM_COLORS; ++i)
    if (allColors[i].english_name == input)
      return (int) i;

  return -1;
}

////////////////////////////////////////////////////////////////////////////////
std::string Color::fg () const
{
  if (_value & _COLOR_24BIT)
  {
    if (_value & _COLOR_HASFG)
    {
      std::stringstream s;
      s << "0x" << std::setfill('0') << std::setw(6) << std::hex <<
        (_value & _COLOR_24BIT_FG);
      return s.str ();
    }
  }
  else if (_value & _COLOR_256)
  {
    if (_value & _COLOR_HASFG)
    {
      std::stringstream s;
      s << "color" << (_value & _COLOR_FG);
      return s.str ();
    }
  }
  else
  {
    int index = _value & _COLOR_FG;
    for (unsigned int i = 0; i < NUM_COLORS; ++i)
      if (allColors[i].index == index)
        return allColors[i].english_name;
  }

  return "";
}

////////////////////////////////////////////////////////////////////////////////
std::string Color::bg () const
{
  if (_value & _COLOR_24BIT)
  {
    if (_value & _COLOR_HASBG)
    {
      std::stringstream s;
      s << "0x" << std::setfill('0') << std::setw(6) << std::hex <<
        ((_value & _COLOR_24BIT_BG) >> 32);
      return s.str ();
    }
  }
  else if (_value & _COLOR_256)
  {
    if (_value & _COLOR_HASBG)
    {
      std::stringstream s;
      s << "color" << ((_value & _COLOR_BG) >> 8);
      return s.str ();
    }
  }
  else
  {
    int index = (_value & _COLOR_BG) >> 8;
    for (unsigned int i = 0; i < NUM_COLORS; ++i)
      if (allColors[i].index == index)
        return allColors[i].english_name;
  }

  return "";
}

////////////////////////////////////////////////////////////////////////////////

namespace clr = tjg::color;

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

[[nodiscard]] constexpr clr::color_t to_bright(clr::color_t color) noexcept {
  if (!std::holds_alternative<clr::term_color>(color))
    return color;
  auto val = std::to_underlying(std::get<clr::term_color>(color)) | 0x08;
  return tjg::enum_cast<clr::term_color>(val);
}

[[nodiscard]] constexpr
clr::color_t indexed_color(int index) noexcept {
  if (index >= 256)
    return clr::no_color;
  if (index < 16)
    return tjg::enum_cast<clr::term_color>(index);
  if (index < 232)
    return clr::cube{index - 16};
  return clr::gray{index - 232};
} // indexed_color

std::string to_string(clr::color_t color) {
  if (std::holds_alternative<clr::no_color_t>(color)) return "none";

  if (std::holds_alternative<clr::rgb>(color)) {
    auto val = static_cast<clr::rgb::value_type>(std::get<clr::rgb>(color));
    return std::format("{:#08x}", val);
  }

  if (std::holds_alternative<clr::term_color>(color)) {
    auto val = std::to_underlying(std::get<clr::term_color>(color));
    auto result = std::string{};
    result.reserve(16);
    constexpr auto bright_offset =
        std::to_underlying(clr::term_color::gray);
    if (val >= bright_offset) {
      result = "bright ";
      val -= bright_offset;
    }
    result += color_names[val + 1];
    return result;
  }

  auto val = unsigned{0};
  if (std::holds_alternative<clr::cube>(color))
    val = std::get<clr::cube>(color).index() +  16;
  else if (std::holds_alternative<clr::gray>(color))
    val = std::get<clr::gray>(color).index() + 232;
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
auto Parse(std::string_view sv) -> clr::text_style {
  auto spec = std::string{sv};

  // Split spec into words.
  auto words = split(spec, ' ');

  // Parse foreground and background independently.
  clr::color_t fg_value = clr::no_color;
  clr::color_t bg_value = clr::no_color;

  auto emph = clr::emphasis{};

  clr::color_t* valptr = &fg_value;
  bool bright = false;
  int index   = -1;
  for (auto& word : words) {
    word = lowerCase(trim(word));

         if (word == "bold")      emph |= clr::emphasis::bold;
    else if (word == "bright")    bright = true;
    else if (word == "underline") emph |= clr::emphasis::underline;
    else if (word == "inverse" || word == "reverse")
                                  emph |= clr::emphasis::reverse;
    else if (word == "strike")    emph |= clr::emphasis::strike;
    else if (word == "italic")    emph |= clr::emphasis::italic;
    else if (word == "faint" || word == "dim")
                                  emph |= clr::emphasis::faint;
    else if (word == "on") {
      if (bright) *valptr = to_bright(*valptr);
      valptr = &bg_value;
      bright = false;
    }

    // X where X is one of black, red, blue ...
    else if ((index = find_color_name(word)) != -1) {
      if (index > 0)
        *valptr = tjg::enum_cast<clr::term_color>(index - 1);
    }

    // greyN/grayN, where 0 <= N <= 23.
    else if (!word.compare(0, 4, "grey", 4)
          || !word.compare(0, 4, "gray", 4))
    {
      index = strtol(word.substr(4).c_str(), nullptr, 10);
      if (index < 0 || index > 23)
        throw std::format("The color '{}' is not recognized.", word);
      *valptr = clr::gray{index};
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
      *valptr = clr::cube{r, g, b};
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
      *valptr = clr::rgb{static_cast<clr::rgb::value_type>(color)};
    }
    else if (!word.empty())
      throw std::format("The color '{}' is not recognized.", word);
  }

  if (bright) *valptr = to_bright(*valptr);

  return clr::text_style{fg_value, bg_value, emph};

} // Parse

auto Spec(const clr::text_style& ts) -> std::string {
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

XColor FmColor (Color legacy)
{
  const std::uint64_t value = legacy._value;
  const auto channel = [value](bool background) -> clr::color_t {
    if (!(value & (background ? _COLOR_HASBG : _COLOR_HASFG)))
      return clr::no_color;

    if (value & _COLOR_24BIT)
      return clr::rgb{static_cast<clr::rgb::value_type>(
          (value >> (background ? 32 : 0)) & _COLOR_24BIT_FG)};

    const auto index = static_cast<int>((value >> (background ? 8 : 0)) & _COLOR_FG);
    if (value & _COLOR_256)
      return indexed_color(index);
    if (index == Color::nocolor)
      return clr::no_color;

    const auto color = tjg::enum_cast<clr::term_color>(index - 1);
    return background && (value & _COLOR_BRIGHT) ? to_bright(color) : color;
  };

  auto emphasis = clr::emphasis::none;
  if (value & _COLOR_BOLD)      emphasis |= clr::emphasis::bold;
  if (value & _COLOR_INVERSE)   emphasis |= clr::emphasis::reverse;
  if (value & _COLOR_UNDERLINE) emphasis |= clr::emphasis::underline;
  return XColor{channel(false), channel(true), emphasis};
}

Color ToColor (const XColor& style)
{
  constexpr auto supported = clr::emphasis::bold | clr::emphasis::reverse |
                             clr::emphasis::underline;
  if (style.is_absolute() || (std::to_underlying(style.emph()) & ~std::to_underlying(supported)))
    throw std::invalid_argument("Legacy Color cannot represent this style's emphasis or reset.");

  auto fg = style.fg();
  auto bg = style.bg();
  // Legacy Color uses one encoding for both channels.
  if (style.has_fg() && style.has_bg() && fg.index() != bg.index()) {
    fg = clr::to_rgb(fg);
    bg = clr::to_rgb(bg);
  }

  const bool rgb = std::holds_alternative<clr::rgb>(fg) || std::holds_alternative<clr::rgb>(bg);

  const auto needs_index = [](const clr::color_t& channel) {
    return std::holds_alternative<clr::cube>(channel) ||
           std::holds_alternative<clr::gray>(channel);
  };
  const auto terminal_fg = std::get_if<clr::term_color>(&fg);
  const bool indexed = needs_index(fg) || needs_index(bg) ||
                       (terminal_fg && std::to_underlying(*terminal_fg) >= 8);

  std::uint64_t value = rgb ? _COLOR_24BIT : indexed ? _COLOR_256 : 0;
  if (style.is_bold())      value |= _COLOR_BOLD;
  if (style.is_reverse())   value |= _COLOR_INVERSE;
  if (style.is_underline()) value |= _COLOR_UNDERLINE;

  const auto encode = [&](const clr::color_t& channel, bool background) {
    if (const auto color = std::get_if<clr::rgb>(&channel))
      return static_cast<std::uint64_t>(static_cast<clr::rgb::value_type>(*color));
    if (const auto terminal = std::get_if<clr::term_color>(&channel)) {
      const auto index = std::to_underlying(*terminal);
      if (indexed)
        return static_cast<std::uint64_t>(index);

      // Legacy 16-color mode has a separate bright bit for the background.
      if (background && index >= 8)
        value |= _COLOR_BRIGHT;
      return static_cast<std::uint64_t>((index & 7) + 1);
    }
    if (const auto cube = std::get_if<clr::cube>(&channel))
      return std::uint64_t{16} + cube->index();
    return std::uint64_t{232} + std::get<clr::gray>(channel).index();
  };

  if (style.has_fg())
    value |= _COLOR_HASFG | encode(fg, false);
  if (style.has_bg()) {
    const auto background = encode(bg, true);
    value |= _COLOR_HASBG | (background << (rgb ? 32 : 8));
  }

  if (value > std::numeric_limits<unsigned long>::max())
    throw std::invalid_argument("Legacy Color cannot store this style on this platform.");
  return Color{static_cast<unsigned long>(value)};
}
