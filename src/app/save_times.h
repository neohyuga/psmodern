// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>

namespace psmodern::app {
// When each save was made, for the Enhanced slot window. The companion
// <save>.times holds one line per game block saved by this build: the
// SHA-256 of the block's 1,024 bytes and the time of the save in seconds
// since 1970 (UTC). A slot shows a time only while its contents still have
// that digest, so saves copied from another device, build or emulator show
// none rather than a wrong one. The .sav itself is never changed.
//
//   psmodern-save-times 1
//   <sha256> <seconds>
using SaveTimes=std::map<std::string,std::int64_t,std::less<>>;
inline constexpr std::size_t save_times_max_bytes=16*1024;
SaveTimes parse_save_times(std::string_view text);
std::string write_save_times(const SaveTimes& times);
// Keeps only the records whose digest is in keep.
void prune_save_times(SaveTimes& times,const std::set<std::string>& keep);
// "Dec 13 21:05" (English), "13 dez 21:05" (Portuguese) or "12/13 21:05"
// (numeric, for the Japanese font) in local time; a save from another year
// shows the year instead of the time. Empty for 0.
enum class SaveTimeStyle { english, portuguese, numeric };
std::string format_save_time(std::int64_t seconds,SaveTimeStyle style,std::int64_t now);
}
