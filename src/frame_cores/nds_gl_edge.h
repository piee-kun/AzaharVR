// Adapter for melonDS (melonDS team, GPL-3.0-or-later)
// Copyright 2026 AzaharVR contributors
// Licensed under GPLv3 or any later version
// Refer to the license.txt file included.

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

/**
 * Where what Layer Depth moves ends in the eyes' pictures over 1x: melonDS's hi-res renderer has
 * this in its shaders, whose text is changed for the eyes' renderers as they make them. melonDS
 * itself is as it is. nds_resolution_tests.cpp fails if its text becomes another one.
 *
 * As NdsDepth::IsBeyond and PixelShift have it, and the software renderer's eyes.
 */
namespace FrameCores::NdsGlEdge {

/// What an eye has beyond the edge of a layer that nothing else is in front of.
inline constexpr std::string_view kNothing = "vec4(0, 0, 0, 1)";

/// The 2D's compositor: `uEdge` is every priority's shift, in the DS's pixels, as an int each.
inline bool PatchCompositor(std::string& source) {
    const auto put = [&source](std::string_view before, std::string_view text) {
        const std::size_t place = source.find(before);
        if (place == std::string::npos ||
            source.find(before, place + before.size()) != std::string::npos) {
            return false;
        }
        source.insert(place, text);
        return true;
    };
    return put("int MosaicX = 0;", R"(uniform uvec4 uEdge;
uniform int uEdgeStretch;

bool BeyondBy(int shift, int x)
{
    return shift >= 0 ? x < shift : x >= 256 + shift;
}

vec2 EdgeCoord(int bg, vec2 coord, int x)
{
    if (uEdgeStretch == 0 || (bg == 0 && uEnable3D) || uBGPrio[bg] < 0)
        return coord;
    int shift = int(uEdge[uBGPrio[bg]]);
    if (!BeyondBy(shift, x))
        return coord;
    return vec2(shift >= 0 ? float(shift) + 0.5 : float(256 + shift) - 0.5, coord.y);
}

bool Beyond(int mask, int x)
{
    int shift = 0;
    if (mask == 0x20)
        shift = int(uEdge[3]);
    for (int bg = 0; bg < 4; bg++)
    {
        // the 3D's is in its own pictures, a capture is not moved
        if (mask == (1 << bg) && !(bg == 0 && uEnable3D) && uBGConfig[bg].Type < 7)
            shift = int(uEdge[uBGPrio[bg]]);
    }
    return BeyondBy(shift, x);
}

)") &&
           [&source]() {
               const std::string_view from =
                   "    layercol[0] = BG0CalcAndFetch(bgcoord, line);\n"
                   "    layercol[1] = BG1CalcAndFetch(bgcoord, line);\n"
                   "    layercol[2] = BG2CalcAndFetch(bgcoord, line);\n"
                   "    layercol[3] = BG3CalcAndFetch(bgcoord, line);";
               const std::string_view to =
                   "    layercol[0] = BG0CalcAndFetch(EdgeCoord(0, bgcoord, xpos), line);\n"
                   "    layercol[1] = BG1CalcAndFetch(EdgeCoord(1, bgcoord, xpos), line);\n"
                   "    layercol[2] = BG2CalcAndFetch(EdgeCoord(2, bgcoord, xpos), line);\n"
                   "    layercol[3] = BG3CalcAndFetch(EdgeCoord(3, bgcoord, xpos), line);";
               const std::size_t place = source.find(from);
               if (place == std::string::npos ||
                   source.find(from, place + from.size()) != std::string::npos) {
                   return false;
               }
               source.replace(place, from.size(), to);
               return true;
           }() &&
           put("    int winmask = uScanline[line].WinMask;",
               R"(    if (layercol[4].a > 0 && BeyondBy(int(uEdge[objflags.a & 3]), xpos))
        layercol[4] = vec4(0);

)") &&
           put("    int effect = 0;", std::string{R"(    if (uEdgeStretch == 0 && Beyond(mask1, xpos))
        return )"}
                                              .append(kNothing) +
                                          R"(;
    if (uEdgeStretch == 0 && Beyond(mask2 >> 8, xpos))
        col2 = ivec4(0);

)");
}

/// What the 3D has where no polygon is: `uEdge` is the columns of its picture that have it, from
/// the first to before the second (0: to the end).
inline bool PatchClearPlane(std::string& source) {
    const std::size_t main = source.find("void main()");
    const std::size_t end = source.rfind('}');
    if (main == std::string::npos || end == std::string::npos || end < main ||
        source.find("out vec4 oColor;") == std::string::npos ||
        source.find("out vec4 oAttr;") == std::string::npos) {
        return false;
    }
    source.insert(
        end,
        R"(    if (gl_FragCoord.x < float(uEdge.x) || (uEdge.y != 0u && gl_FragCoord.x >= float(uEdge.y)))
    {
        oColor.a = 0;
        oAttr.b = 0; // no fog
    }
)");
    source.insert(main, "uniform uvec4 uEdge;\n\n");
    return true;
}

/// Of all the shaders, those it is in. False: one of them is not what is known of it.
inline bool Patch(std::string& source) {
    std::string patched = source;
    bool known = true;
    if (source.find("vec4 CompositeLayers()") != std::string::npos) {
        known = PatchCompositor(patched);
    } else if (source.find("uniform uint uOpaquePolyID;") != std::string::npos) {
        known = PatchClearPlane(patched);
    }
    if (known) {
        source = std::move(patched);
    }
    return known;
}

} // namespace FrameCores::NdsGlEdge

/**
 * AzaharVR passthrough: See-Through Sky in the eyes' pictures over 1x: their backmost layer is
 * transparent (alpha 0, colour 0) while `uSkyKey` is not 0, as the software renderer's eyes have it
 * (nds_stereo_renderer.cpp KeyLine): the backdrop, and the backgrounds at the farthest priority
 * where one at a nearer priority is on too; 3D in BG0 and sprites never. The final pass keeps that
 * alpha (melonDS's writes 1).
 */
namespace FrameCores::NdsGlSky {

inline bool ReplaceOnce(std::string& source, std::string_view from, std::string_view to) {
    const std::size_t place = source.find(from);
    if (place == std::string::npos ||
        source.find(from, place + from.size()) != std::string::npos) {
        return false;
    }
    source.replace(place, from.size(), to);
    return true;
}

inline bool PatchCompositor(std::string& source) {
    return ReplaceOnce(source, "int MosaicX = 0;", R"(uniform int uSkyKey;

bool SkyKeyed(int mask)
{
    if (uSkyKey == 0)
        return false;
    if (mask == 0x20)
        return true;
    int farthest = -1;
    int nearest = 4;
    for (int bg = 0; bg < 4; bg++)
    {
        if (uBGPrio[bg] >= 0)
        {
            farthest = max(farthest, uBGPrio[bg]);
            nearest = min(nearest, uBGPrio[bg]);
        }
    }
    if (farthest <= nearest)
        return false;
    for (int bg = 0; bg < 4; bg++)
    {
        if (mask == (1 << bg))
            return !(bg == 0 && uEnable3D) && uBGPrio[bg] == farthest;
    }
    return false;
}

int MosaicX = 0;)") &&
           ReplaceOnce(source, "    return vec4(vec3(col1.rgb << 2) / 255.0, 1);",
                       R"(    if (SkyKeyed(mask1))
        return vec4(0);
    return vec4(vec3(col1.rgb << 2) / 255.0, 1);)");
}

inline bool PatchFinalPass(std::string& source) {
    return ReplaceOnce(source, "    int line = int(fTexcoord.y * 192);",
                       R"(    float alpha_main = uDispModeA == 1 ? texture(MainInputTexA, fTexcoord.xy, 0).a : 1.0;
    float alpha_sub = uDispModeB != 0 ? texture(MainInputTexB, fTexcoord.xy, 0).a : 1.0;
    int line = int(fTexcoord.y * 192);)") &&
           ReplaceOnce(source, "        oTopColor = vec4(vec3(output_sub) / 255.0, 1.0);",
                       "        oTopColor = vec4(vec3(output_sub) / 255.0, alpha_sub);") &&
           ReplaceOnce(source, "        oBottomColor = vec4(vec3(output_main) / 255.0, 1.0);",
                       "        oBottomColor = vec4(vec3(output_main) / 255.0, alpha_main);") &&
           ReplaceOnce(source, "        oTopColor = vec4(vec3(output_main) / 255.0, 1.0);",
                       "        oTopColor = vec4(vec3(output_main) / 255.0, alpha_main);") &&
           ReplaceOnce(source, "        oBottomColor = vec4(vec3(output_sub) / 255.0, 1.0);",
                       "        oBottomColor = vec4(vec3(output_sub) / 255.0, alpha_sub);");
}

/// Of all the shaders, those it is in. False: one of them is not what is known of it (left as is).
inline bool Patch(std::string& source) {
    std::string patched = source;
    bool known = true;
    if (source.find("vec4 CompositeLayers()") != std::string::npos) {
        known = PatchCompositor(patched);
    } else if (source.find("uniform sampler2D MainInputTexA;") != std::string::npos) {
        known = PatchFinalPass(patched);
    }
    if (known) {
        source = std::move(patched);
    }
    return known;
}

} // namespace FrameCores::NdsGlSky

/**
 * Interior 2D seam sealing over 1x: when shifting adjacent tiled backgrounds apart exposes a narrow
 * backdrop gap (mask1 == 0x20, not at the screen edge) where the unshifted picture had no backdrop,
 * fill from the farther neighbouring background so coplanar maps do not tear black lines.
 */
namespace FrameCores::NdsGlSeam {

inline bool PatchCompositor(std::string& source) {
    return NdsGlSky::ReplaceOnce(source, "vec4 CompositeLayers()", R"(uniform uvec4 uSeamShifts;

vec4 SeamFetchBg(int bg, vec2 coord, int line)
{
    if (bg == 0) return BG0CalcAndFetch(coord, line);
    if (bg == 1) return BG1CalcAndFetch(coord, line);
    if (bg == 2) return BG2CalcAndFetch(coord, line);
    return BG3CalcAndFetch(coord, line);
}

bool SeamTopBgAt(float x, float fy, int line, uint winsel, out ivec4 out_col, out int out_mask,
                 out int out_prio, out int out_shift)
{
    if (x < 0.0 || x >= 256.0)
        return false;
    bool found = false;
    out_col = ivec4(0);
    out_mask = 0;
    out_prio = 4;
    out_shift = 0;
    vec2 c = vec2(x, fy);
    for (int prio = 3; prio >= 0; prio--)
    {
        for (int bg = 3; bg >= 0; bg--)
        {
            if ((uBGPrio[bg] == prio) && !(bg == 0 && uEnable3D) && uBGConfig[bg].Type == 1 &&
                ((winsel & (1u << bg)) != 0u))
            {
                vec4 px = SeamFetchBg(bg, c, line);
                if (px.a > 0.0)
                {
                    out_col = ivec4(px * 255.0) >> ivec4(2, 2, 2, 3);
                    out_mask = (1 << bg);
                    out_prio = prio;
                    out_shift = int(uSeamShifts[prio]);
                    found = true;
                }
            }
        }
    }
    return found;
}

bool SeamUnshiftedCovered(float gx, float fy, int line, uint winsel)
{
    if (gx < 0.0 || gx >= 256.0)
        return false;
    for (int bg = 0; bg < 4; bg++)
    {
        int prio = uBGPrio[bg];
        if (prio >= 0 && !(bg == 0 && uEnable3D) && uBGConfig[bg].Type == 1 &&
            ((winsel & (1u << bg)) != 0u))
        {
            float sx = gx + float(int(uSeamShifts[prio]));
            if (SeamFetchBg(bg, vec2(sx, fy), line).a > 0.0)
                return true;
        }
    }
    return false;
}

vec4 CompositeLayers())") &&
           NdsGlSky::ReplaceOnce(source, "    int effect = 0;", R"(    if (mask1 == 0x20)
    {
        int s0 = int(uSeamShifts.x), s1 = int(uSeamShifts.y);
        int s2 = int(uSeamShifts.z), s3 = int(uSeamShifts.w);
        int lo = min(min(s0, s1), min(s2, s3));
        int hi = max(max(s0, s1), max(s2, s3));
        int max_seam = hi - lo;
        if (max_seam > 0 && xpos > 0 && xpos < 255)
        {
            ivec4 col_l, col_r;
            int mask_l, mask_r, prio_l, prio_r, shift_l, shift_r;
            int dl = 0, dr = 0;
            for (int d = 1; d <= max_seam; d++)
            {
                if (SeamTopBgAt(fTexcoord.x - float(d), bgcoord.y, line, winsel,
                                col_l, mask_l, prio_l, shift_l))
                {
                    dl = d;
                    break;
                }
            }
            for (int d = 1; d <= max_seam; d++)
            {
                if (SeamTopBgAt(fTexcoord.x + float(d), bgcoord.y, line, winsel,
                                col_r, mask_r, prio_r, shift_r))
                {
                    dr = d;
                    break;
                }
            }
            if (dl > 0 && dr > 0)
            {
                int run_w = dl + dr - 1;
                int gap = shift_r - shift_l;
                if (gap > 0 && run_w <= gap)
                {
                    bool solid = true;
                    for (int gx = -max_seam; gx <= max_seam; gx++)
                    {
                        float ux = fTexcoord.x + float(gx);
                        if (ux >= 0.0 && ux < 256.0 &&
                            !SeamUnshiftedCovered(ux, bgcoord.y, line, winsel))
                        {
                            solid = false;
                            break;
                        }
                    }
                    if (solid)
                    {
                        if (prio_l >= prio_r)
                        {
                            col1 = col_l;
                            mask1 = mask_l;
                        }
                        else
                        {
                            col1 = col_r;
                            mask1 = mask_r;
                        }
                    }
                }
            }
        }
    }

    int effect = 0;)");
}

inline bool Patch(std::string& source) {
    std::string patched = source;
    bool known = true;
    if (source.find("vec4 CompositeLayers()") != std::string::npos) {
        known = PatchCompositor(patched);
    }
    if (known) {
        source = std::move(patched);
    }
    return known;
}

} // namespace FrameCores::NdsGlSeam
