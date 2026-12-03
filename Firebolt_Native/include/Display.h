/*
 * If not stated otherwise in this file or this component's Licenses.txt file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
*/

#pragma once

#include "test_framework.h"

#include "firebolt/firebolt.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

// Display module fixture: shared accessor and helpers for the display API tests.
APITEST_FIXTURE(Display)
{
protected:
    enum class TvInch : unsigned
    {
        k43 = 43,
        k55 = 55,
        k65 = 65,
        k75 = 75,
        k85 = 85,
        k97 = 97,
    };

    struct TvSize
    {
        TvInch inch;
        unsigned widthCm;
        unsigned heightCm;
    };

    // Nominal physical sizes (cm). 43/55/65 are from the Display.size() API spec.
    // 75/85/97 are calculated for 16:9 panels (not from a datasheet), so verify
    // them against real EDID values from your TVs.
    static constexpr TvSize kTvSizes[] = {
        {TvInch::k43, 97, 56},   {TvInch::k55, 123, 71},  {TvInch::k65, 145, 83},
        {TvInch::k75, 166, 93},  {TvInch::k85, 188, 106}, {TvInch::k97, 215, 121},
    };

    // Real panels differ slightly from nominal and EDID stores whole cm.
    static constexpr int kSizeToleranceCm = 2;

    struct EdidResolution
    {
        unsigned width = 0;
        unsigned height = 0;
    };

    Firebolt::Display::IDisplay& api()
    {
        return Firebolt::IFireboltAccessor::Instance().DisplayInterface();
    }

    // Returns the known TV size matching w x h (+/- kSizeToleranceCm), or nullptr.
    static const TvSize* findTvSize(unsigned w, unsigned h)
    {
        for (const auto& t : kTvSizes)
        {
            if (std::abs(int(w) - int(t.widthCm)) <= kSizeToleranceCm &&
                std::abs(int(h) - int(t.heightCm)) <= kSizeToleranceCm)
            {
                return &t;
            }
        }
        return nullptr;
    }

    // Decodes a base64 string into raw bytes (whitespace and invalid chars skipped).
    static std::vector<uint8_t> base64Decode(const std::string& in)
    {
        static const std::string chars =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::vector<uint8_t> out;
        uint32_t acc = 0;
        int bits = 0;
        for (char c : in)
        {
            if (c == '=') break;
            const size_t v = chars.find(c);
            if (v == std::string::npos) continue;
            acc = (acc << 6) | static_cast<uint32_t>(v);
            bits += 6;
            if (bits >= 8)
            {
                bits -= 8;
                out.push_back(static_cast<uint8_t>((acc >> bits) & 0xFFu));
            }
        }
        return out;
    }

    // ------------------------------------------------------- EDID max resolution

    // Keeps the larger (by pixel count) of best and w x h.
    static void considerResolution(EdidResolution& best, unsigned w, unsigned h)
    {
        if (static_cast<unsigned long>(w) * h >
            static_cast<unsigned long>(best.width) * best.height)
        {
            best.width = w;
            best.height = h;
        }
    }

    // Maps a CTA-861 video identification code to its resolution ({0,0} if unknown).
    static EdidResolution vicToResolution(unsigned vic)
    {
        switch (vic)
        {
            case 1:                                          return {640, 480};
            case 2: case 3:                                  return {720, 480};
            case 17: case 18:                                return {720, 576};
            case 4: case 19:                                 return {1280, 720};
            case 5: case 16: case 20: case 31: case 32:
            case 33: case 34: case 63: case 64:              return {1920, 1080};
            case 93: case 94: case 95: case 96: case 97:     return {3840, 2160};
            case 98: case 99: case 100: case 101: case 102:  return {4096, 2160};
            default:                                         return {};
        }
    }

    // Reads one 18-byte detailed timing descriptor and updates best.
    static void addDetailedTiming(EdidResolution& best, const uint8_t* d)
    {
        if ((d[0] | (d[1] << 8)) == 0) return;  // not a timing descriptor
        const unsigned w = d[2] | ((d[4] & 0xF0u) << 4);
        const unsigned h = d[5] | ((d[7] & 0xF0u) << 4);
        considerResolution(best, w, h);
    }

    // Returns the highest-pixel-count resolution the EDID advertises, or nullopt if invalid.
    static std::optional<EdidResolution> edidMaxResolution(const std::vector<uint8_t>& edid)
    {
        static constexpr uint8_t kHeader[8] = {0x00, 0xFF, 0xFF, 0xFF,
                                               0xFF, 0xFF, 0xFF, 0x00};
        if (edid.size() < 128u) return std::nullopt;
        for (int i = 0; i < 8; ++i)
        {
            if (edid[i] != kHeader[i]) return std::nullopt;
        }

        EdidResolution best;

        // Base block: 4 detailed timing descriptors
        for (int i = 0; i < 4; ++i) addDetailedTiming(best, &edid[54 + 18 * i]);

        // Extension blocks (CTA-861 = tag 0x02)
        const size_t blocks = edid.size() / 128u;
        for (size_t b = 1; b < blocks; ++b)
        {
            const uint8_t* ext = &edid[128 * b];
            if (ext[0] != 0x02) continue;
            const unsigned dtdOff = ext[2];
            if (dtdOff < 4 || dtdOff > 127) continue;

            for (unsigned p = 4; p < dtdOff;)
            {
                const unsigned tag = ext[p] >> 5;
                const unsigned n = ext[p] & 0x1F;
                if (p + 1 + n > dtdOff) break;

                // tag 2 = video data block, tag 7 + ext tag 0x0E = YCbCr 4:2:0 video data block
                if (tag == 2 || (tag == 7 && n >= 1 && ext[p + 1] == 0x0E))
                {
                    for (unsigned i = (tag == 2 ? 1u : 2u); i <= n; ++i)
                    {
                        unsigned vic = ext[p + i];
                        if (vic >= 129 && vic <= 192) vic &= 0x7F;  // strip "native" flag
                        const EdidResolution r = vicToResolution(vic);
                        if (r.width) considerResolution(best, r.width, r.height);
                    }
                }
                p += 1 + n;
            }

            // Detailed timings in the extension block
            for (unsigned o = dtdOff; o + 18 <= 127; o += 18)
            {
                addDetailedTiming(best, ext + o);
            }
        }

        if (best.width == 0) return std::nullopt;
        return best;
   }
};
