// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <optional>

namespace psmodern::game {
// An option given as a percentage of the original: the short list of values it
// accepts and the value that leaves the original behavior untouched.
struct PercentChoices {
    std::array<unsigned,7> values;
    std::size_t count;
    unsigned original;
    constexpr bool contains(unsigned percent) const {
        for (std::size_t i=0;i<count;++i) if (values[i]==percent) return true;
        return false;
    }
    // "0, 25, 50, 100 or 200": the allowed values, for messages.
    std::string text() const {
        std::string out;
        for (std::size_t i=0;i<count;++i) {
            if (i) out+=i+1==count ? " or " : ", ";
            out+=std::to_string(values[i]);
        }
        return out;
    }
};
// Maintainer decision (2026-11-11): fixed values, not ranges.
// Random encounters: 0 turns them off, 25 and 50 reduce them to a quarter and a half, 200 doubles them.
inline constexpr PercentChoices encounter_percent_choices{{0,25,50,100,200},5,100};
// Experience gained: the original reward, or one and a half to twelve times as much.
inline constexpr PercentChoices experience_percent_choices{{100,150,200,300,400,800,1200},7,100};
// Meseta won in battle, when set apart from experience: up to eight times as
// much. Rewards saturate at the cartridge's 16-bit limit (money.cpp).
inline constexpr PercentChoices meseta_percent_choices{{100,200,400,800},4,100};
// Options::meseta_percent value meaning "the experience rate", the behavior
// of every release before the two were separated.
inline constexpr unsigned meseta_follows_experience=0;
// Frames of a quick message pause: half a second at 60 Hz, the count of the
// cartridge's own interruptible wait (00:2D33) that Enhanced text uses.
inline constexpr unsigned quick_pause_frames=30;
// The recommended pace (Maintainer decision, 2026-11-13): a quarter of the
// encounters with four times the experience, as the Switch release's easy
// mode; the in-game selection shows them next to the default (100 for both).
inline constexpr unsigned switch_like_encounter_percent=25;
inline constexpr unsigned switch_like_experience_percent=400;

// Optional features, all off by default (original mode).
struct Options {
    unsigned encounter_percent=encounter_percent_choices.original;
    unsigned experience_percent=experience_percent_choices.original;
    unsigned meseta_percent=meseta_follows_experience;
    // Message pauses: the fixed pause after a battle or save message lasts
    // quick_pause_frames instead of 208, and a button press ends it. Original
    // windows: 00:2D47 called by the text pause at 00:33D1 (menu_select.cpp).
    // Enhanced windows: the host printer's ending (retro_text.cpp).
    bool quick_pauses=false;
    // Cheats. Unlimited HP: damage that would lower a party member's hit
    // points leaves them as they were (battle hits, floor damage). Unlimited
    // MP: casting any spell costs nothing (the shared cost lookup, 00:1B87).
    bool unlimited_hp=false;
    bool unlimited_mp=false;
    bool operator==(const Options&) const = default;
};
// The meseta rate in effect.
constexpr unsigned meseta_rate(const Options& options) {
    return options.meseta_percent==meseta_follows_experience ? options.experience_percent : options.meseta_percent;
}
// Original mode compares the rates in effect: an explicit meseta 100 with
// experience 100 is the cartridge's behavior, like leaving meseta unset.
constexpr bool original_mode(const Options& options) {
    return options.encounter_percent==encounter_percent_choices.original &&
           options.experience_percent==experience_percent_choices.original && meseta_rate(options)==meseta_percent_choices.original &&
           !options.quick_pauses && !options.unlimited_hp && !options.unlimited_mp;
}

// Omitted CLI fields inherit the cartridge profile; explicit 100 overrides it.
struct OptionOverrides {
    std::optional<unsigned> encounter,experience,meseta;
    std::optional<bool> quick_pauses,unlimited_hp,unlimited_mp;
    OptionOverrides()=default;
    OptionOverrides(const Options& values):encounter(values.encounter_percent),experience(values.experience_percent),
        meseta(values.meseta_percent),quick_pauses(values.quick_pauses),
        unlimited_hp(values.unlimited_hp),unlimited_mp(values.unlimited_mp) {}
    Options apply(Options base) const {
        if(encounter)base.encounter_percent=*encounter;
        if(experience)base.experience_percent=*experience;
        if(meseta)base.meseta_percent=*meseta;
        if(quick_pauses)base.quick_pauses=*quick_pauses;
        if(unlimited_hp)base.unlimited_hp=*unlimited_hp;
        if(unlimited_mp)base.unlimited_mp=*unlimited_mp;
        return base;
    }
};

// Throws std::invalid_argument naming the first option that is not an allowed value.
inline void validate(const Options& options) {
    auto check=[](const char* name, unsigned value, const PercentChoices& choices) {
        if (!choices.contains(value)) throw std::invalid_argument(std::string(name)+" must be one of "+
            choices.text()+" percent, got "+std::to_string(value));
    };
    check("Encounter rate",options.encounter_percent,encounter_percent_choices);
    check("Experience rate",options.experience_percent,experience_percent_choices);
    if (options.meseta_percent!=meseta_follows_experience)
        check("Meseta rate",options.meseta_percent,meseta_percent_choices);
}
}
