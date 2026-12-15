// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/host.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <string_view>

namespace psmodern::app {
// Picture colours (Picture and sound > Colors). Original converts the 64
// Master System colours exactly as the cartridge levels give them (rgb());
// the others replace each of the 64 with a corrected colour as the picture is
// drawn. The game, its video memory and the saves never see the change.
enum class ColorPalette { original, soft, vivid };
inline constexpr unsigned color_palette_count=3;
// The 64 packed colours of a palette, indexed by the CRAM value.
const std::array<std::uint32_t,64>& palette_colors(ColorPalette palette);
// The palette that display_rgb uses; Original until set.
void set_color_palette(ColorPalette palette);
ColorPalette color_palette();
// A CRAM colour as shown on screen with the active palette.
std::uint32_t display_rgb(std::uint8_t cram);
std::string_view palette_token(ColorPalette palette);
// Per installation, like the CRT filter: palette.txt in the save folder. A
// missing or unusable file means Original (and is never rewritten by reading).
ColorPalette load_palette_preference(const std::filesystem::path& folder);
void save_palette_preference(const std::filesystem::path& folder,ColorPalette palette);
}
