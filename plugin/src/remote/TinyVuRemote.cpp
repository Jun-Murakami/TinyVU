// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
#include "TinyVuRemote.h"

#include "../ParameterIDs.h"
#include "../PluginProcessor.h"
#include "Version.h"

namespace tv::remote
{
    jmremote::JuceRemoteSession::Product makeProduct(TinyVUAudioProcessor& processor)
    {
        jmremote::JuceRemoteSession::Product product;
        product.pluginType = "tinyvu";
        product.pluginName = TINYVU_PRODUCT_NAME;
        product.pluginVersion = TINYVU_VERSION_STRING;
        product.exposedParamIds = { tv::id::REFERENCE_LEVEL.getParamID().toStdString(),
                                    tv::id::THEME.getParamID().toStdString(),
                                    tv::id::BYPASS.getParamID().toStdString() };
        product.meterLayout.levelFields = { "rmsDbL", "rmsDbR" };
        product.meterLayout.spectrumBins = 0;

        // メッセージスレッドから、スマホが購読している間だけ要求 Hz で呼ばれる。
        //  getLatestDbFS は atomic の読み出しだけなので、Editor の 120Hz 読み出しと競合しない。
        product.readMeters = [&processor](std::vector<float>& levels)
        {
            for (size_t i = 0; i < levels.size() && i < 2; ++i)
                levels[i] = processor.getLatestDbFS(static_cast<int>(i));
        };

        // Editor の channelLayoutChanged と同じ値（getMainBusNumOutputChannels）。10Hz で作り、
        //  変化したときだけ送る（pollState）。
        product.buildStateJson = [&processor]
        {
            const int n = juce::jlimit(1, 2, processor.getMainBusNumOutputChannels());
            return std::string(R"({"numChannels":)") + std::to_string(n) + "}";
        };
        product.pollState = true;
        return product;
    }
}
