// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/save_times.h"
#include <cctype>
#include <cstdio>
#include <ctime>
#include <sstream>
#include <stdexcept>

namespace psmodern::app {
SaveTimes parse_save_times(std::string_view text) {
    if (text.size()>save_times_max_bytes) throw std::runtime_error("Save times file is too large.");
    std::string clean;
    for (char c:text) if (c!='\r') clean+=c;
    std::istringstream input(clean);
    std::string line;
    if (!std::getline(input,line) || line!="psmodern-save-times 1") throw std::runtime_error("Unsupported save times format.");
    SaveTimes times;
    while (std::getline(input,line)) {
        if (line.empty()) continue;
        const auto space=line.find(' ');
        if (space!=64) throw std::runtime_error("Invalid save times record.");
        const auto digest=line.substr(0,64), seconds=line.substr(65);
        for (char c:digest) if (!std::isxdigit(static_cast<unsigned char>(c)) || std::isupper(static_cast<unsigned char>(c)))
            throw std::runtime_error("Invalid save times digest.");
        if (seconds.empty() || seconds.size()>12) throw std::runtime_error("Invalid save time.");
        std::int64_t value=0;
        for (char c:seconds) {
            if (c<'0' || c>'9') throw std::runtime_error("Invalid save time.");
            value=value*10+(c-'0');
        }
        if (!times.emplace(digest,value).second) throw std::runtime_error("Repeated save times digest.");
    }
    return times;
}
std::string write_save_times(const SaveTimes& times) {
    std::string result="psmodern-save-times 1\n";
    for (const auto& [digest,seconds]:times) result+=digest+" "+std::to_string(seconds)+"\n";
    return result;
}
void prune_save_times(SaveTimes& times,const std::set<std::string>& keep) {
    for (auto i=times.begin();i!=times.end();) i=keep.contains(i->first) ? std::next(i) : times.erase(i);
}
std::string format_save_time(std::int64_t seconds,SaveTimeStyle style,std::int64_t now) {
    if (seconds<=0) return {};
    auto local=[](std::int64_t value) {
        const std::time_t t=static_cast<std::time_t>(value);
        std::tm result{};
#ifdef _WIN32
        localtime_s(&result,&t);
#else
        localtime_r(&t,&result);
#endif
        return result;
    };
    const auto when=local(seconds), today=local(now);
    static constexpr const char* english[]{"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    static constexpr const char* brazilian[]{"jan","fev","mar","abr","mai","jun","jul","ago","set","out","nov","dez"};
    const bool portuguese=style==SaveTimeStyle::portuguese;
    const std::string month=(portuguese ? brazilian : english)[when.tm_mon % 12];
    const std::string day=std::to_string(when.tm_mday);
    char tail[16];
    if (when.tm_year!=today.tm_year) std::snprintf(tail,sizeof tail,"%d",when.tm_year+1900);
    else std::snprintf(tail,sizeof tail,"%02d:%02d",when.tm_hour,when.tm_min);
    if (style==SaveTimeStyle::numeric) return std::to_string(when.tm_mon+1)+"/"+day+" "+tail;
    return portuguese ? day+" "+month+" "+tail : month+" "+day+" "+tail;
}
}
