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

#include "VideoOutput.h"

#include <string>

namespace
{
namespace VO = Firebolt::VideoOutput;

const char* toString(VO::CecStateValue value)
{
    switch (value)
    {
    case VO::CecStateValue::Active: return "Active";
    case VO::CecStateValue::Inactive: return "Inactive";
    case VO::CecStateValue::Unsupported: return "Unsupported";
    }
    return "UNKNOWN";
}

const char* toString(VO::ColorDepthValue value)
{
    switch (value)
    {
    case VO::ColorDepthValue::D0: return "0";
    case VO::ColorDepthValue::D8: return "8";
    case VO::ColorDepthValue::D10: return "10";
    case VO::ColorDepthValue::D12: return "12";
    }
    return "UNKNOWN";
}

const char* toString(VO::ColorFormatValue value)
{
    switch (value)
    {
    case VO::ColorFormatValue::None: return "None";
    case VO::ColorFormatValue::Rgb444: return "Rgb444";
    case VO::ColorFormatValue::Ycbcr420: return "Ycbcr420";
    case VO::ColorFormatValue::Ycbcr422: return "Ycbcr422";
    case VO::ColorFormatValue::Ycbcr444: return "Ycbcr444";
    }
    return "UNKNOWN";
}

const char* toString(VO::OutputColorimetry value)
{
    switch (value)
    {
    case VO::OutputColorimetry::Bt2020rgb: return "Bt2020rgb";
    case VO::OutputColorimetry::Bt2020ycc: return "Bt2020ycc";
    case VO::OutputColorimetry::Bt709: return "Bt709";
    case VO::OutputColorimetry::None: return "None";
    case VO::OutputColorimetry::Oprgb: return "Oprgb";
    }
    return "UNKNOWN";
}

const char* toString(VO::DynamicRangeValue value)
{
    switch (value)
    {
    case VO::DynamicRangeValue::DolbyVision: return "DolbyVision";
    case VO::DynamicRangeValue::Hdr10: return "Hdr10";
    case VO::DynamicRangeValue::Hdr10plus: return "Hdr10plus";
    case VO::DynamicRangeValue::Hlg: return "Hlg";
    case VO::DynamicRangeValue::None: return "None";
    case VO::DynamicRangeValue::Sdr: return "Sdr";
    }
    return "UNKNOWN";
}

const char* toString(VO::HdcpState value)
{
    switch (value)
    {
    case VO::HdcpState::Direct: return "Direct";
    case VO::HdcpState::Hdcp14: return "Hdcp14";
    case VO::HdcpState::Hdcp22: return "Hdcp22";
    case VO::HdcpState::None: return "None";
    }
    return "UNKNOWN";
}

const char* toString(VO::QuantizationRangeValue value)
{
    switch (value)
    {
    case VO::QuantizationRangeValue::Full: return "Full";
    case VO::QuantizationRangeValue::Limited: return "Limited";
    case VO::QuantizationRangeValue::None: return "None";
    }
    return "UNKNOWN";
}

const char* toString(VO::RefreshRateValue value)
{
    switch (value)
    {
    case VO::RefreshRateValue::R0: return "0";
    case VO::RefreshRateValue::R23976: return "23.976";
    case VO::RefreshRateValue::R24: return "24";
    case VO::RefreshRateValue::R25: return "25";
    case VO::RefreshRateValue::R2997: return "29.97";
    case VO::RefreshRateValue::R30: return "30";
    case VO::RefreshRateValue::R50: return "50";
    case VO::RefreshRateValue::R5994: return "59.94";
    case VO::RefreshRateValue::R60: return "60";
    }
    return "UNKNOWN";
}
} // namespace

API_TEST(VideoOutput, resolution)
{
    auto result = api().resolution();
    REQUIRE_SUCCESS("call", "VideoOutput.resolution()", result);

    const auto& value = *result;
    PRINT_INFO("resolution", std::to_string(value.width) + "x" + std::to_string(value.height));
    CHECK_TRUE("width-positive", value.width > 0);
    CHECK_TRUE("height-positive", value.height > 0);
}

API_TEST(VideoOutput, onResolutionChanged)
{
    auto& video = api();
    auto sub = video.subscribeOnResolutionChanged([](const VO::VideoOutputResolution&) {});
    REQUIRE_SUCCESS("subscribe", "VideoOutput.subscribeOnResolutionChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);
    CHECK_SUCCESS("unsubscribe", "VideoOutput.unsubscribe(onResolutionChanged)", video.unsubscribe(*sub));
}

API_TEST(VideoOutput, hdcp)
{
    auto result = api().hdcp();
    REQUIRE_SUCCESS("call", "VideoOutput.hdcp()", result);
    const std::string value = toString(*result);
    PRINT_INFO("hdcp", value);
    CHECK_TRUE("known-enum", value != "UNKNOWN");
}

API_TEST(VideoOutput, onHdcpChanged)
{
    auto& video = api();
    auto sub = video.subscribeOnHdcpChanged([](const VO::HdcpState&) {});
    REQUIRE_SUCCESS("subscribe", "VideoOutput.subscribeOnHdcpChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);
    CHECK_SUCCESS("unsubscribe", "VideoOutput.unsubscribe(onHdcpChanged)", video.unsubscribe(*sub));
}

API_TEST(VideoOutput, cecState)
{
    auto result = api().cecState();
    REQUIRE_SUCCESS("call", "VideoOutput.cecState()", result);
    const std::string value = toString(*result);
    PRINT_INFO("cecState", value);
    CHECK_TRUE("known-enum", value != "UNKNOWN");
}

API_TEST(VideoOutput, onCecStateChanged)
{
    auto& video = api();
    auto sub = video.subscribeOnCecStateChanged([](const VO::CecStateValue&) {});
    REQUIRE_SUCCESS("subscribe", "VideoOutput.subscribeOnCecStateChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);
    CHECK_SUCCESS("unsubscribe", "VideoOutput.unsubscribe(onCecStateChanged)", video.unsubscribe(*sub));
}

API_TEST(VideoOutput, refreshRate)
{
    auto result = api().refreshRate();
    REQUIRE_SUCCESS("call", "VideoOutput.refreshRate()", result);
    const std::string value = toString(*result);
    PRINT_INFO("refreshRate", value + " Hz");
    CHECK_TRUE("known-enum", value != "UNKNOWN");
}

API_TEST(VideoOutput, onRefreshRateChanged)
{
    auto& video = api();
    auto sub = video.subscribeOnRefreshRateChanged([](const VO::RefreshRateValue&) {});
    REQUIRE_SUCCESS("subscribe", "VideoOutput.subscribeOnRefreshRateChanged()", sub);
    PRINT_INFO("subscriptionId", *sub);
    CHECK_SUCCESS("unsubscribe", "VideoOutput.unsubscribe(onRefreshRateChanged)", video.unsubscribe(*sub));
}

API_TEST(VideoOutput, colorDepth)
{
    auto result = api().colorDepth();
    REQUIRE_SUCCESS("call", "VideoOutput.colorDepth()", result);
    const std::string value = toString(*result);
    PRINT_INFO("colorDepth", value + " bit");
    CHECK_TRUE("known-enum", value != "UNKNOWN");
}

API_TEST(VideoOutput, colorFormat)
{
    auto result = api().colorFormat();
    REQUIRE_SUCCESS("call", "VideoOutput.colorFormat()", result);
    const std::string value = toString(*result);
    PRINT_INFO("colorFormat", value);
    CHECK_TRUE("known-enum", value != "UNKNOWN");
}

API_TEST(VideoOutput, colorimetry)
{
    auto result = api().colorimetry();
    REQUIRE_SUCCESS("call", "VideoOutput.colorimetry()", result);
    const std::string value = toString(*result);
    PRINT_INFO("colorimetry", value);
    CHECK_TRUE("known-enum", value != "UNKNOWN");
}

API_TEST(VideoOutput, dynamicRange)
{
    auto result = api().dynamicRange();
    REQUIRE_SUCCESS("call", "VideoOutput.dynamicRange()", result);
    const std::string value = toString(*result);
    PRINT_INFO("dynamicRange", value);
    CHECK_TRUE("known-enum", value != "UNKNOWN");
}

API_TEST(VideoOutput, quantizationRange)
{
    auto result = api().quantizationRange();
    REQUIRE_SUCCESS("call", "VideoOutput.quantizationRange()", result);
    const std::string value = toString(*result);
    PRINT_INFO("quantizationRange", value);
    CHECK_TRUE("known-enum", value != "UNKNOWN");
}
