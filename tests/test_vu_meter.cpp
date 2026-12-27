// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
// メーターの読みと、音を通すだけであること。
#include "TestKit.h"
#include "PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <limits>

using namespace testkit;
using Catch::Matchers::WithinAbs;

namespace
{
float readingFor(const Buffer& input, double sampleRate, int channel = 0)
{
    const auto processor = makeProcessor();
    prepareAndRender(*processor, input, sampleRate);
    return dynamic_cast<TinyVUAudioProcessor&>(*processor).getLatestDbFS(channel);
}
} // namespace

TEST_CASE("The sound passes through untouched", "[vu]")
{
    const auto processor = makeProcessor();
    const auto input = noise(0.0, 48000);
    CHECK(identical(prepareAndRender(*processor, input, 48000.0), input));
}

// 校正信号: ピーク -X dBFS の 1 kHz 正弦波は -X と読む
TEST_CASE("A sine reads as its peak level", "[vu]")
{
    for (const double sampleRate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (const double level : { 0.0, -14.0, -18.0, -20.0, -60.0 })
        {
            INFO(sampleRate << " Hz, " << level << " dBFS");
            CHECK_THAT(readingFor(sine(sampleRate, 1000.0, level, static_cast<int>(sampleRate)), sampleRate),
                       WithinAbs(level, 0.05));
        }
}

TEST_CASE("Channels are measured separately", "[vu]")
{
    auto input = sine(48000.0, 1000.0, -10.0, 48000);
    input.applyGain(1, 0, 48000, 0.1f);
    CHECK_THAT(readingFor(input, 48000.0, 0), WithinAbs(-10.0, 0.05));
    CHECK_THAT(readingFor(input, 48000.0, 1), WithinAbs(-30.0, 0.05));
    CHECK(readingFor(input, 48000.0, 2) == -120.0f);
}

TEST_CASE("Bypassed, the meter falls to the floor and starts again afterwards", "[vu]")
{
    const auto processor = makeProcessor();
    const auto& vu = dynamic_cast<TinyVUAudioProcessor&>(*processor);
    const auto tone = sine(48000.0, 1000.0, -18.0, 48000);
    prepareAndRender(*processor, tone, 48000.0);
    CHECK_THAT(vu.getLatestDbFS(0), WithinAbs(-18.0, 0.05));

    setParameter(*processor, tv::id::BYPASS.getParamID(), 1.0f);
    CHECK(identical(render(*processor, tone, 512), tone));
    CHECK(vu.getLatestDbFS(0) == -120.0f);
    CHECK(vu.getLatestDbFS(1) == -120.0f);

    setParameter(*processor, tv::id::BYPASS.getParamID(), 0.0f);
    render(*processor, tone, 512);
    CHECK_THAT(vu.getLatestDbFS(0), WithinAbs(-18.0, 0.05));
}

TEST_CASE("Silence falls to the floor, also after a loud passage", "[vu]")
{
    const auto processor = makeProcessor();
    prepareAndRender(*processor, sine(48000.0, 1000.0, 0.0, 480000), 48000.0);
    render(*processor, silence(4800), 512);
    CHECK(dynamic_cast<TinyVUAudioProcessor&>(*processor).getLatestDbFS(0) < -110.0f);
}

TEST_CASE("The meter reads again after NaN in the input", "[vu]")
{
    const auto processor = makeProcessor();
    auto broken = sine(48000.0, 1000.0, -18.0, 4800);
    broken.setSample(0, 4000, std::numeric_limits<float>::quiet_NaN());
    prepareAndRender(*processor, broken, 48000.0);
    render(*processor, sine(48000.0, 1000.0, -18.0, 4800), 512);
    CHECK_THAT(dynamic_cast<TinyVUAudioProcessor&>(*processor).getLatestDbFS(0), WithinAbs(-18.0, 0.05));
}

TEST_CASE("Mono: only the left meter moves", "[vu]")
{
    const auto processor = makeProcessor();
    juce::AudioProcessor::BusesLayout mono;
    mono.inputBuses.add(juce::AudioChannelSet::mono());
    mono.outputBuses.add(juce::AudioChannelSet::mono());
    REQUIRE(processor->setBusesLayout(mono));
    prepareAndRender(*processor, sine(48000.0, 1000.0, -18.0, 48000, 1), 48000.0);
    const auto& vu = dynamic_cast<TinyVUAudioProcessor&>(*processor);
    CHECK(vu.getActiveOutputChannels() == 1);
    CHECK_THAT(vu.getLatestDbFS(0), WithinAbs(-18.0, 0.05));
    CHECK(vu.getLatestDbFS(1) == -120.0f);
}
