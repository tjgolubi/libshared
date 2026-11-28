#pragma once

#include <tjg/color.hpp>
#include <string>
#include <string_view>

using Color = tjg::color::text_style;

namespace Style {

// Taskwarrior theme syntax, independent of the style representation.
[[nodiscard]] auto Parse(const std::string&) -> tjg::color::text_style;
[[nodiscard]] auto Spec(const tjg::color::text_style&) -> std::string;

inline std::string colorize(std::string_view input, const std::string& spec)
{ return tjg::color::wrap_sgr(Parse(spec), input); }

} // Style
