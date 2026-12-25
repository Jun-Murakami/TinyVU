// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
// Web デモのメーター（wasm/src、JUCE を使わない移植）がプラグインと同じ値を示すこと。
#include "TestKit.h"
#include "dsp/VuMeter.h"
#include "vu_meter.h"

#include <catch2/catch_test_macros.hpp>

using namespace testkit;

TEST_CASE("The web demo reads like the plugin", "[web-demo]")
{
    for (const double sampleRate : { 44100.0, 48000.0, 96000.0 })
    {
        tv::dsp::VuMeter plugin;
        tv_wasm::VuMeter demo;
        plugin.prepare(sampleRate, 0.005);
        demo.prepare(sampleRate);
        auto input = noise(0.0, 48000);
        for (int start = 0; start + 128 <= input.getNumSamples(); start += 128)
        {
            input.applyGain(start, 128, start % 1024 == 0 ? 0.01f : 1.0f);
            plugin.processBlock(input.getReadPointer(0, start), 128);
            demo.processBlock(input.getReadPointer(0, start), 128);
            REQUIRE(plugin.getLatestDbFS() == demo.getLatestDbFS());
        }
    }
}
