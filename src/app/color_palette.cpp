// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/color_palette.h"
#include "app/save_store.h"
#include <iostream>
#include <stdexcept>

namespace psmodern::app {
namespace {
// Each table maps the Master System's 64 colours (CRAM bits --BBGGRR) to
// 0xRRGGBB. They are general-purpose colour corrections written for PSModern,
// applied to every picture the same way; they hold no game data. Both were
// derived in the OKLab colour space from the cartridge levels (0, 85, 170,
// 255 per channel); see docs/player-controls.md#colors.
// Soft: about 28% less chroma, black lifted to 6% and white lowered to 94%
// lightness with a faint warm tint, greens and blues turned a little warmer.
constexpr std::array<std::uint32_t,64> soft{
    0x010100,0x521c13,0x983423,0xdd4c33,0x2a541f,0x565727,0x9a5d33,0xde693f,
    0x4e9d39,0x689d3d,0x9fa148,0xe2a652,0x71e452,0x83e554,0xafe75e,0xe9ea68,
    0x01194e,0x531f52,0x993358,0xde4a60,0x285555,0x595652,0x9a5d5b,0xdf6960,
    0x4a9d5f,0x699e60,0xa0a167,0xe2a66e,0x6fe56e,0x83e56e,0xafe775,0xe9ea7e,
    0x01318c,0x522f93,0x993998,0xde4c9e,0x275a95,0x575a97,0x9b5f9a,0xdf6aa0,
    0x499e9e,0x669f9f,0xa4a19c,0xe3a6a5,0x69e6a8,0x7ee6a8,0xb0e7a9,0xeaeaaf,
    0x0149c7,0x5042d4,0x9a47d8,0xdf53dd,0x2164d5,0x5663d7,0x9c66da,0xe06edf,
    0x4ca1dd,0x67a2dd,0xa2a4e0,0xe4a8e3,0x6ae7e6,0x7ee7e7,0xaee8e8,0xeeebe5,
};
// Vivid: darker shadows and mid-tones (lightness times 1-0.2(1-L)), 8% more
// chroma within the sRGB gamut, greens and blues turned a little cooler.
constexpr std::array<std::uint32_t,64> vivid{
    0x000000,0x420400,0x8e1101,0xe12102,0x014612,0x474703,0x954a02,0xe75004,
    0x019930,0x3e9d02,0x9d9d03,0xf1a10a,0x08f553,0x02fa21,0x9dfb07,0xfdfd11,
    0x020041,0x440044,0x920148,0xe6044c,0x004747,0x484848,0x9d4343,0xf63a3c,
    0x049954,0x329f48,0x9e9e3f,0xf99e3c,0x0df56d,0x04fb5a,0x97fd44,0xfefd37,
    0x08018a,0x46008e,0x940094,0xe8049a,0x014794,0x48449f,0x9e429e,0xf6399e,
    0x099b9b,0x3d9e9e,0x9e9e9e,0xf99e9e,0x04f7a8,0x1efba3,0x98fda6,0xfefea2,
    0x1302d7,0x4903dc,0x9703e3,0xeb03eb,0x0837f9,0x4c3af8,0x9f3af7,0xf735f8,
    0x049deb,0x409df8,0x9f9ef9,0xfa9efa,0x0af9f9,0x2efcfc,0xa0fdfd,0xffffff,
};
constexpr std::array<std::uint32_t,64> original=[] {
    std::array<std::uint32_t,64> result{};
    for (unsigned i=0;i<64;++i) result[i]=rgb(static_cast<std::uint8_t>(i));
    return result;
}();
std::array<std::uint32_t,64> with_alpha(const std::array<std::uint32_t,64>& colors) {
    auto result=colors;
    for (auto& c:result) c|=0xff000000u;
    return result;
}
const std::array<std::uint32_t,64> soft_argb=with_alpha(soft), vivid_argb=with_alpha(vivid);
const std::array<std::uint32_t,64>* active=&original;
ColorPalette active_palette=ColorPalette::original;
}

const std::array<std::uint32_t,64>& palette_colors(ColorPalette palette) {
    switch (palette) {
    case ColorPalette::soft: return soft_argb;
    case ColorPalette::vivid: return vivid_argb;
    case ColorPalette::original: break;
    }
    return original;
}
void set_color_palette(ColorPalette palette) { active_palette=palette; active=&palette_colors(palette); }
ColorPalette color_palette() { return active_palette; }
std::uint32_t display_rgb(std::uint8_t cram) { return (*active)[cram&63u]; }
std::string_view palette_token(ColorPalette palette) {
    switch (palette) {
    case ColorPalette::soft: return "soft";
    case ColorPalette::vivid: return "vivid";
    case ColorPalette::original: break;
    }
    return "original";
}

ColorPalette load_palette_preference(const std::filesystem::path& folder) {
    const auto path=folder/"palette.txt";
    try {
        if (!std::filesystem::exists(path)) return ColorPalette::original;
        auto text=read_text_file(path,64,"colour palette preference");
        std::string clean;
        for (char c:text) if (c!='\r') clean+=c;
        for (auto palette:{ColorPalette::original,ColorPalette::soft,ColorPalette::vivid})
            if (clean=="psmodern-palette 1\n"+std::string(palette_token(palette))+"\n") return palette;
        throw std::runtime_error("Unrecognized colour palette in palette.txt.");
    } catch (const std::exception& error) {
        std::cerr<<"Starting with the original colours: "<<error.what()<<'\n';
        return ColorPalette::original;
    }
}
void save_palette_preference(const std::filesystem::path& folder,ColorPalette palette) {
    atomic_text(folder/"palette.txt","psmodern-palette 1\n"+std::string(palette_token(palette))+"\n");
}
}
