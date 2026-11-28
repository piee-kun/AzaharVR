// Copyright 2026 AzaharVR contributors
// Licensed under GPLv3 or any later version
// Refer to the license.txt file included.

// AzaharVR passthrough: See-Through Sky and Chroma Key (video_core/vr_see_through.h); the menu's
// rows in passthrough_menu.cpp.

#include <algorithm>
#include <string>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include "video_core/vr_see_through.h"

namespace ST = VideoCore::SeeThrough;

TEST_CASE("Passthrough: key colours", "[passthrough]") {
    CHECK(ST::KeyColor(0) == std::array<float, 3>{0.0f, 1.0f, 0.0f});
    CHECK(ST::KeyColor(1) == std::array<float, 3>{0.0f, 0.0f, 1.0f});
    CHECK(ST::KeyColor(2) == std::array<float, 3>{1.0f, 0.0f, 1.0f});
    CHECK(ST::KeyColor(7) == ST::KeyColor(0)); // out of range: Green
    CHECK(ST::KeyColorBytes(0) == std::array<std::uint8_t, 4>{0, 255, 0, 255});
    CHECK(ST::KeyColorBytes(1) == std::array<std::uint8_t, 4>{0, 0, 255, 255});
    CHECK(ST::KeyColorBytes(2) == std::array<std::uint8_t, 4>{255, 0, 255, 255});
}

TEST_CASE("Passthrough: the mode the settings ask for", "[passthrough]") {
    using M = ST::Mode;
    CHECK(ST::ModeFor(false, ST::kBackgroundPassthrough, true) == M::Off);
    CHECK(ST::ModeFor(false, ST::kBackgroundChromaKey, false) == M::Off);
    CHECK(ST::ModeFor(true, ST::kBackgroundBlack, true) == M::Off);
    CHECK(ST::ModeFor(true, ST::kBackgroundPassthrough, true) == M::Alpha);
    CHECK(ST::ModeFor(true, ST::kBackgroundPassthrough, false) == M::Off); // black anyway
    CHECK(ST::ModeFor(true, ST::kBackgroundChromaKey, false) == M::Chroma);
    CHECK(ST::ModeFor(true, ST::kBackgroundChromaKey, true) == M::Chroma);
    CHECK(ST::PresentCode(M::Off, 2) == 0);
    CHECK(ST::PresentCode(M::Alpha, 2) == 1);
    CHECK(ST::PresentCode(M::Chroma, 0) == 2);
    CHECK(ST::PresentCode(M::Chroma, 1) == 3);
    CHECK(ST::PresentCode(M::Chroma, 2) == 4);
    CHECK(ST::PresentCode(M::Chroma, 9) == 4);
}

TEST_CASE("Passthrough: the top screen's transfers only", "[passthrough]") {
    CHECK(ST::IsTopScreenSize(240, 400));
    CHECK(ST::IsTopScreenSize(400, 240));
    CHECK_FALSE(ST::IsTopScreenSize(240, 320)); // the bottom screen
    CHECK_FALSE(ST::IsTopScreenSize(256, 512));
    CHECK_FALSE(ST::IsTopScreenSize(128, 128));
}

TEST_CASE("Passthrough: the sky is where depth is still the clear value", "[passthrough]") {
    const float t24 = ST::SkyTolerance(24);
    const float t16 = ST::SkyTolerance(16);
    CHECK(t24 == ST::kSkyBand);
    CHECK(t16 == ST::kSkyBand); // two D16 steps are less
    CHECK(ST::IsSky(1.0f, 1.0f, t24));
    CHECK(ST::IsSky(1.0f - 1.3e-4f, 1.0f, t24));  // Kid Icarus's sky dome
    CHECK_FALSE(ST::IsSky(1.0f - 4.5e-4f, 1.0f, t24)); // its ground at the horizon
    CHECK_FALSE(ST::IsSky(0.999f, 1.0f, t24));     // far geometry is not sky
    CHECK(ST::IsSky(0.0f, 0.0f, t24));             // a game that clears to 0
    CHECK(ST::IsSky(1.0e-4f, 0.0f, t24));
    CHECK_FALSE(ST::IsSky(0.5f, 0.0f, t16));
}

TEST_CASE("Passthrough: the mask's soft edge stays inside the world", "[passthrough]") {
    CHECK(ST::MaskValue(true, 4) == 0.0f); // the sky: never a fringe
    CHECK(ST::MaskValue(true, 0) == 0.0f);
    CHECK(ST::MaskValue(false, 4) == 1.0f);
    CHECK(ST::MaskValue(false, 0) == 0.2f);
    CHECK(ST::MaskValue(false, 2) == 0.6f);
    CHECK(ST::MaskValue(false, 9) == 1.0f);
}

TEST_CASE("Passthrough: the transfer's mapping, as the blit's", "[passthrough]") {
    // The same size, no flip.
    {
        const auto m = ST::MapTransfer({0, 2400, 1440, 0}, {0, 2400, 1440, 0});
        CHECK(m.scale_x == 1.0f);
        CHECK(m.scale_y == 1.0f);
        CHECK(m.offset_x == 0.0f);
        CHECK(m.offset_y == 0.0f);
    }
    // Flipped vertically (top and bottom swapped in the source).
    {
        const auto m = ST::MapTransfer({0, 0, 1440, 2400}, {0, 2400, 1440, 0});
        CHECK(m.scale_y == -1.0f);
        CHECK(m.offset_y == 2400.0f);
        CHECK(m.offset_y + m.scale_y * 0.5f == 2399.5f); // the first row reads the last
    }
    // Halved both ways (the transfer's anti-aliasing), with an offset in the source.
    {
        const auto m = ST::MapTransfer({100, 900, 900, 100}, {0, 400, 400, 0});
        CHECK(m.scale_x == 2.0f);
        CHECK(m.scale_y == 2.0f);
        CHECK(m.offset_x == 100.0f);
        CHECK(m.offset_y == 100.0f);
    }
}
