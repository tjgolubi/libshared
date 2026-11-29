////////////////////////////////////////////////////////////////////////////////

#include <Lexer.h>
#include <tjg/color.hpp>
#include <iostream>

int main (int argc, char** argv)
{
  for (auto i = 1; i < argc; i++)
  {
    tjg::color::println("argument '{}'", argv[i]);

    Lexer l (argv[i]);
    std::string token;
    Lexer::Type type;
    while (l.token (token, type))
      tjg::color::println("  token '{}' {}", token, Lexer::typeToString (type));
  }

  return 0;
}

////////////////////////////////////////////////////////////////////////////////
