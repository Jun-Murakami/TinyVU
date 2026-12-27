// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace tv::id {
    // TinyVU — シンプルな VU メーター（モノラル / ステレオ自動対応）
    //  - REFERENCE_LEVEL: choice。0VU として扱う dBFS 基準。一般的な放送 / 制作の値を選択肢として用意。
    //  - THEME:           choice [Dark, Light]、既定 Dark
    const juce::ParameterID REFERENCE_LEVEL { "REFERENCE_LEVEL", 1 };
    const juce::ParameterID THEME           { "THEME",           1 };
    // バイパス（6 製品共通の ID。スマホのバイパスボタンもこの ID を探す）。2 番目の値は AU での並びを決める版で、
    //  後から足したパラメータは大きくする（既存のパラメータの並びを変えないため）
    const juce::ParameterID BYPASS          { "BYPASS",          2 };
}  // namespace tv::id
