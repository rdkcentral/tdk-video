#include "Display.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <math.h>

API_TEST(Display, maxResolution)
{
    // Step 1 : Call Display.maxResolution() and make sure the call succeeded
    auto result = api().maxResolution();
    REQUIRE_SUCCESS("call", "Display.maxResolution()", result);

    // Step 2 : Report the max resolution as WxH
    const auto& size = *result;
    const std::string actual =
        std::to_string(size.width) + "x" + std::to_string(size.height);
    PRINT_INFO("maxResolution", actual);

    // Step 3 : Verify width and height are both positive
    CHECK_TRUE("width-positive", size.width > 0u);
    CHECK_TRUE("height-positive", size.height > 0u);

    const std::string configValidation = apitest::config("framework", "configValidation");
    const bool isConfigValidationEnabled = (configValidation == "true");

    // Step 4 : ConfigValidation enabled, so compare the API size against the config
    if (isConfigValidationEnabled)
    {
        const std::string expectedResolution = apitest::config("display", "maxResolution");
        const bool resolutionMatch = actual == expectedResolution;
        CHECK_TRUE_MSG("expected-maxResolution", resolutionMatch,
                     resolutionMatch ? "resolution " + actual + "  matches config"
                               : "expected " + expectedResolution + ", got " + actual + " cm");
        return;
    }

    // Step 5 : Try to read the EDID and get the max resolution the TV supports
    //          (optional, a bad EDID is not a failure of this API)
    auto edidResult = api().edid();
    std::optional<EdidResolution> edidMax;
    if (edidResult)
    {
        edidMax = edidMaxResolution(base64Decode(*edidResult));
    }

    // Step 6 : Report the max resolution advertised by the EDID
    const std::string edidText =
        std::to_string(edidMax->width) + "x" + std::to_string(edidMax->height);
    PRINT_INFO("edid-max-resolution", edidText);

    // Step 7 : Verify the API max resolution is within what the TV supports
    //          (the box may output less than the TV supports, never more)
    const bool withinEdid = size.width <= edidMax->width && size.height <= edidMax->height;
    CHECK_TRUE_MSG("maxResolution-within-edid", withinEdid,
                 withinEdid ? "API " + actual + " is within EDID max " + edidText
                            : "API " + actual + " exceeds EDID max " + edidText);
}

API_TEST(Display, edid)
{
    // Step 1 : Call Display.edid() and make sure the call succeeded
    auto result = api().edid();
    REQUIRE_SUCCESS("call", "Display.edid()", result);

    // Step 2 : Verify the EDID string is not empty
    const bool hasData = !result->empty();
    CHECK_TRUE_MSG("non-empty", hasData,
                 hasData ? "EDID received (" + std::to_string(result->size()) +
                               " base64 chars)"
                         : std::string("EDID is empty"));
    if (!hasData)
    {
        return;
    }

    // Step 3 : Decode the base64 string into raw EDID bytes
    const std::vector<uint8_t> edid = base64Decode(*result);
    PRINT_INFO("edid-size", std::to_string(edid.size()) + " bytes");

    // Step 4 : Verify size is a multiple of 128 (base block + extension blocks)
    const bool sizeOk = edid.size() >= 128u && edid.size() % 128u == 0u;
    CHECK_TRUE_MSG("size-multiple-of-128", sizeOk,
                 sizeOk ? std::to_string(edid.size()) + " bytes = " +
                              std::to_string(edid.size() / 128u) + " block(s) of 128"
                        : std::to_string(edid.size()) +
                              " bytes is not a multiple of 128 (truncated or padded?)");
    if (!sizeOk)
    {
        return;
    }

    // Step 5 : Verify the fixed 8-byte header: 00 FF FF FF FF FF FF 00
    static constexpr uint8_t kHeader[8] = {0x00, 0xFF, 0xFF, 0xFF,
                                           0xFF, 0xFF, 0xFF, 0x00};
    const bool headerOk = std::equal(std::begin(kHeader), std::end(kHeader),
                                     edid.begin());
    CHECK_TRUE_MSG("header", headerOk,
                 headerOk ? std::string("valid EDID header (00 FF FF FF FF FF FF 00)")
                          : std::string("bad EDID header, first 8 bytes do not match "
                                        "00 FF FF FF FF FF FF 00"));

    // Step 6 : Verify byte 126 (extension block count) matches the size
    const size_t blocks = edid.size() / 128u;
    const bool extOk = edid[126] == blocks - 1;
    CHECK_TRUE_MSG("extension-count", extOk,
                 extOk ? "byte 126 = " + std::to_string(edid[126]) +
                             " extension block(s), matches " +
                             std::to_string(blocks) + " total blocks"
                       : "byte 126 says " + std::to_string(edid[126]) +
                             " extension(s) but size implies " +
                             std::to_string(blocks - 1));

    // Step 7 : Verify every 128-byte block checksum (sum must be 0 mod 256)
    for (size_t b = 0; b < blocks; ++b)
    {
        unsigned sum = 0;
        for (size_t i = 0; i < 128u; ++i)
        {
            sum += edid[b * 128u + i];
        }
        const bool ok = (sum & 0xFFu) == 0u;
        const std::string range = "block " + std::to_string(b) + " (bytes " +
                                  std::to_string(b * 128u) + "-" +
                                  std::to_string(b * 128u + 127u) + ")";
        CHECK_TRUE_MSG("checksum-block-" + std::to_string(b), ok,
                     ok ? range + " checksum valid"
                        : range + " checksum invalid, sum mod 256 = " +
                              std::to_string(sum & 0xFFu) + " (expected 0)");
    }
}

API_TEST(Display, size)
{
    // Step 1 : Call Display.size() and make sure the call succeeded
    auto result = api().size();
    REQUIRE_SUCCESS("call", "Display.size()", result);

    // Step 2 : Report the physical display size as WxH (centimeters)
    const auto& size = *result;
    const std::string actual =
        std::to_string(size.width) + "x" + std::to_string(size.height);
    PRINT_INFO("size", actual + " cm");

    // Step 3 : Verify width and height are positive (0, 0 means no display over HDMI)
    const bool widthOk = size.width > 0u;
    const bool heightOk = size.height > 0u;
    CHECK_TRUE_MSG("width-positive", widthOk,
                 widthOk ? std::to_string(size.width) + " cm"
                         : std::string("width is 0, display not connected over HDMI?"));
    CHECK_TRUE_MSG("height-positive", heightOk,
                 heightOk ? std::to_string(size.height) + " cm"
                          : std::string("height is 0, display not connected over HDMI?"));
    if (!widthOk || !heightOk)
    {
        return;
    }

    // Step 4 : Try to read the EDID (optional, only used to cross-check the size)
    auto edidResult = api().edid();
    std::vector<uint8_t> edid;
    if (edidResult)
    {
        edid = base64Decode(*edidResult);
    }

    const std::string configValidation = apitest::config("framework", "configValidation");
    const bool isConfigValidationEnabled = (configValidation == "true");

    // Step 5 : ConfigValidation enabled, so compare the API size against the config
    if (isConfigValidationEnabled)
    {
        const std::string expectedSize = apitest::config("display", "size");
        const bool sizeMatch = actual == expectedSize;
        CHECK_TRUE_MSG("expected-size", sizeMatch,
                     sizeMatch ? "size " + actual + " cm matches config"
                               : "expected " + expectedSize + " cm, got " + actual + " cm");
        return;
    }	    

    // Step 6 : Get the physical size from EDID (byte 21 = width cm, byte 22 = height cm)
    const bool edidOk = edid.size() >= 128u;
    const unsigned wCm = edidOk ? edid[21] : 0u;
    const unsigned hCm = edidOk ? edid[22] : 0u;
    const std::string edidSize = std::to_string(wCm) + "x" + std::to_string(hCm);
    const bool edidSizeKnown = wCm > 0u && hCm > 0u;

    PRINT_INFO("edid-size-source", "EDID " + edidSize + " cm");

    // Step 7 : Derive the diagonal in inches from the EDID size
    const double diagInch = std::sqrt(double(wCm * wCm + hCm * hCm)) / 2.54;
    PRINT_INFO("edid-diagonal", std::to_string(static_cast<int>(diagInch + 0.5)) + " inch");

    // Step 8 : Verify the API size matches the EDID size
    const bool apiVsEdid = size.width == wCm && size.height == hCm;
    CHECK_TRUE_MSG("size-matches-edid", apiVsEdid,
                 apiVsEdid ? "API and EDID both report " + edidSize + " cm"
                           : "API " + actual + " cm, EDID " + edidSize + " cm");

    // Step 9 : Verify the size matches a known TV size (+/- kSizeToleranceCm)
    const TvSize* tv = findTvSize(wCm, hCm);
    CHECK_TRUE_MSG("known-tv-size", tv != nullptr,
                 tv != nullptr
                     ? edidSize + " cm matches " +
                           std::to_string(static_cast<unsigned>(tv->inch)) + "\" (" +
                           std::to_string(tv->widthCm) + "x" +
                           std::to_string(tv->heightCm) + " cm nominal)"
                     : edidSize + " cm does not match any known TV size");
}

