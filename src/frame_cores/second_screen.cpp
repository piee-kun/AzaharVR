// Copyright 2026 AzaharFrame contributors
// Licensed under GPLv3 or any later version
// Refer to the license.txt file included.

#include "frame_cores/second_screen.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <string_view>

#include "frame_cores/frame_driver.h"
#include "frame_cores/utf8_path.h"

extern "C" {
#include "emu.h"
#include "profiles.h"
#include <zlib.h>
}

namespace FrameCores {

namespace {

/// Resolves a GBA ROM with an empty header game code via gba-ds's codeless dump table (e.g.
/// Shantae Advance: Risky Revolution). Fast-paths via file size so ordinary codeless homebrew is
/// never read.
std::string ResolveCodelessCode(const std::string& path) {
    if (path.empty()) {
        return {};
    }
    std::error_code ec;
    const auto sz = std::filesystem::file_size(FsPath(path), ec);
    if (ec) {
        return {};
    }
    const bool maybe_zip = path.size() >= 4 && (path.ends_with(".zip") || path.ends_with(".ZIP"));
    if (!maybe_zip && !profile_codeless_size(static_cast<long long>(sz))) {
        return {};
    }
    size_t rom_size = 0;
    uint8_t* rom = emu_rom_read_all(path.c_str(), &rom_size);
    if (!rom) {
        return {};
    }
    std::string resolved;
    if (profile_codeless_size(static_cast<long long>(rom_size))) {
        const uLong crc = crc32(0L, rom, static_cast<uInt>(rom_size));
        const auto lock = LockProfiles();
        if (const char* code = profile_codeless(static_cast<uint32_t>(crc))) {
            resolved = code;
        }
    }
    std::free(rom);
    return resolved;
}

} // namespace

bool MapScreenAvailable(const MapScreenFacts& facts) {
    if (!facts.profile_found || facts.logo_only) {
        return false;
    }
    const bool tight = facts.tight_w > 0;
    const int w = tight ? facts.tight_w : facts.crop_w;
    const int h = tight ? facts.tight_h : facts.crop_h;
    return w > 0 && h > 0;
}

bool GbaDsScreenAvailable(const MapScreenFacts& facts, bool with_game) {
    if (MapScreenAvailable(facts)) {
        return true;
    }
    return with_game && facts.profile_found &&
           (facts.hud || facts.sheet || facts.table || facts.climb || facts.pick);
}

std::unique_lock<std::mutex> LockProfiles() {
    static std::mutex mutex;
    return std::unique_lock(mutex);
}

bool MapCaptureDue(bool has_image, bool room_changed, uint64_t frame, uint64_t since,
                   uint64_t interval) {
    return (!has_image && frame >= 30 && since >= 30) || (room_changed && since >= 15) ||
           since >= (interval > 0 ? interval : 120);
}

bool HasTwoScreens(Common::AltCore::CoreKind kind, const std::string& game_code) {
    switch (kind) {
    case Common::AltCore::CoreKind::GBA: {
        if (game_code.empty()) {
            return false;
        }
        const auto lock = LockProfiles();
        const MapProfile* p = profile_find(game_code.c_str());
        MapScreenFacts facts;
        if (p) {
            facts.profile_found = true;
            facts.logo_only = p->logoOnly;
            facts.tight_w = p->tight_w;
            facts.tight_h = p->tight_h;
            facts.crop_w = p->crop_w;
            facts.crop_h = p->crop_h;
            facts.hud = p->hud.on[0].addr != 0;
            facts.sheet = p->logoOnly && p->snap.showMin > 0;
            facts.table = p->logoOnly && p->tall.on[0].addr != 0;
            facts.climb = p->logoOnly && p->climb.on[0].addr != 0;
            facts.pick = p->pick != nullptr;
        }
#ifdef HAVE_GBADS_GAME
        return GbaDsScreenAvailable(facts, true);
#else
        return GbaDsScreenAvailable(facts, false);
#endif
    }
    default:
        return false; // Game Boy games have no gba-ds picture; 3DS and DS games have two screens
    }
}

GameBadges BadgeRule(Common::AltCore::CoreKind kind, bool pokedaisy, bool gbads) {
    if (kind != Common::AltCore::CoreKind::GBA && kind != Common::AltCore::CoreKind::GB) {
        return {};
    }
    return {.two_screens = pokedaisy || gbads, .pokedaisy = pokedaisy};
}

bool MayBePokeDaisy(const RomInfo& info) {
    if (info.kind == Common::AltCore::CoreKind::GB) {
        return true;
    }
    if (info.kind != Common::AltCore::CoreKind::GBA) {
        return false;
    }
    // Ruby, Sapphire, FireRed, LeafGreen, Emerald in any language, plus hacks with their own codes
    // or titles (exact SHA-1 verification still runs in PokeDaisyKnows).
    constexpr std::array<std::string_view, 6> kPrefixes{"AXV", "AXP", "BPR", "BPG", "BPE", "PUV"};
    constexpr std::array<std::string_view, 5> kCodes{"ROWE", "GAIA", "TMT2", "MINT", "PKMN"};
    const std::string_view full = info.game_code;
    const std::string_view prefix = full.substr(0, 3);
    if (std::find(kPrefixes.begin(), kPrefixes.end(), prefix) != kPrefixes.end() ||
        std::find(kCodes.begin(), kCodes.end(), full) != kCodes.end()) {
        return true;
    }
    std::string upper = info.title;
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) {
        return (c >= 'a' && c <= 'z') ? static_cast<char>(c - ('a' - 'A')) : static_cast<char>(c);
    });
    constexpr std::array<std::string_view, 35> kTitles{
        "POKEMON",  "PKMN",     "MARIOMON", "UNBOUND",  "LAZARUS",  "RADICAL",  "QUETZAL",
        "HEART",    "SOUL",     "TOO MANY", "MONOMYTH", "ODYSSEY",  "SEAGLASS", "DREAMST",
        "REDUX",    "IMPERIUM", "CELIA",    "WISHES",   "MOEMON",   "GLAZED",   "AMETHYST",
        "CHRON",    "ROCKET",   "RECHARG",  "ROGUE",    "PIKACHU",  "EEVEE",    "EMERALD",
        "FIRERED",  "LEAFGR",   "SAPPHIR",  "RUBY",     "GAIA",     "KAIZO",    "VIOLET",
    };
    return std::any_of(kTitles.begin(), kTitles.end(), [&](std::string_view needle) {
        return upper.find(needle) != std::string::npos;
    });
}

GameBadges BadgesOf(const RomInfo& info, const std::string& path) {
    bool pokedaisy = false;
#ifdef HAVE_POKEDAISY
    pokedaisy = MayBePokeDaisy(info) && PokeDaisyKnows(path);
#endif
    std::string code = info.game_code;
    if (info.kind == Common::AltCore::CoreKind::GBA && code.empty()) {
        code = ResolveCodelessCode(path);
    }
    return BadgeRule(info.kind, pokedaisy, HasTwoScreens(info.kind, code));
}

} // namespace FrameCores
