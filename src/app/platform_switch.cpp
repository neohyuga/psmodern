// SPDX-License-Identifier: GPL-3.0-or-later
// Nintendo Switch homebrew (.nro) platform layer: devkitA64, libnx, switch-sdl2.
// The launcher is used as on the desktop. Instead of a file dialog, every .sms
// in sdmc:/switch/PSModern/roms/ is identified by its checksum and entered in
// the ROM list (and the Japanese cartridge as the FM sound source) at start.
#include "app/platform.h"
#include "app/rom_list.h"
#include "rom/rom.h"
#include "SDL.h"
#include <switch.h>
#include <algorithm>
#include <cstdio>
#include <unistd.h>
#include <iostream>
#include <stdexcept>

// libnx hook: leave the socket service cleanly (see userAppExit).
static bool sockets_open=false;
static int nxlink_socket=-1;
extern "C" void userAppExit(void) {
    // nxlinkStdio copied the socket onto stdout and stderr: all three must be
    // closed before the socket service shuts down, or bsdsocket aborts and
    // takes the Homebrew Menu down with it.
    if (sockets_open) {
        fflush(nullptr);
        if (nxlink_socket>=0) { close(STDOUT_FILENO); close(STDERR_FILENO); close(nxlink_socket); }
        socketExit();
    }
}

namespace psmodern::app {
namespace {
const std::filesystem::path root="/switch/PSModern"; // sdmc: is the default device
// Fills the ROM list from the roms folder: the last US or Brazilian file of
// each version wins, the Japanese cartridge becomes the sound ROM.
void register_roms() {
    std::error_code error;
    RomList list;
    std::optional<std::filesystem::path> sound;
    std::vector<std::filesystem::path> files;
    for (const auto& entry:std::filesystem::directory_iterator(root/"roms",error)) {
        auto extension=entry.path().extension().string();
        std::transform(extension.begin(),extension.end(),extension.begin(),[](unsigned char c){return char(std::tolower(c));});
        if (extension==".sms" && entry.is_regular_file(error)) files.push_back(entry.path());
    }
    std::sort(files.begin(),files.end());
    for (const auto& path:files) {
        try {
            switch (identify_cartridge(path)) {
            case CartridgeKind::us_rev_a: list.set(RomVersion::us_rev_a,path); break;
            case CartridgeKind::brazilian: list.set(RomVersion::brazilian,path); break;
            case CartridgeKind::japanese_sound: sound=path; break;
            }
        } catch (const std::exception& e) { std::cerr<<path.string()<<": "<<e.what()<<'\n'; }
    }
    try {
        // Only the entries found are replaced: a ROM the player removed from the
        // card is forgotten, one added is remembered.
        if (load_rom_list(root).list!=list) save_rom_list(root,list);
        if (sound && load_sound_rom_path(root).path!=sound) save_sound_rom_path(root,*sound);
    } catch (const std::exception& e) { std::cerr<<"Cannot register the ROMs: "<<e.what()<<'\n'; }
}
}
void attach_parent_console() {
    // Output reaches `nxlink -s` on the PC when the program was started with it.
    if (R_FAILED(socketInitializeDefault())) return;
    sockets_open=true;
    ::nxlink_socket=nxlinkStdio();
}
std::vector<std::string> utf8_arguments(int,char**) {
    production_save_folder(); // creates the folders
    register_roms();
    return {"PSModern"}; // no ROM argument: the launcher
}
std::filesystem::path production_save_folder() {
    std::error_code error;
    std::filesystem::create_directories(root/"roms",error);
    if (error) throw std::runtime_error("Cannot create sdmc:/switch/PSModern: "+error.message());
    return root;
}
std::optional<std::filesystem::path> pick_rom_file(SDL_Window*,Language) { return std::nullopt; }
std::optional<std::filesystem::path> pick_translation_file(SDL_Window*,Language) { return std::nullopt; }
void open_folder(const std::filesystem::path&) { throw std::logic_error("Folder action is hidden on Switch."); }
}
