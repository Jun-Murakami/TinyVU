// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
#pragma once

// スマホリモート（JmRemote）の製品結線層。TINYVU_ENABLE_REMOTE のときだけビルドする。
//  接続・自動 ON・状態保存・トラック名・メーター送信は JmRemote の JuceRemoteSession が持ち、
//  ここは「TinyVU がスマホに何を見せるか」だけを決める（JmRemote docs/04 の 3 層構造）。

#include <JuceRemoteSession.h>

class TinyVUAudioProcessor;

namespace tv::remote
{
    // pluginType "tinyvu"（JmRemote protocol の TinyVuState）:
    //  - パラメータ: REFERENCE_LEVEL / THEME / BYPASS
    //  - メーター: rmsDbL, rmsDbR（getLatestDbFS の値そのまま。VU の弾道はスマホ側で計算する）
    //  - 状態: { numChannels }（メインバスが mono なら 1）。変化したときだけ送る
    //  - コマンド: ui.identify のみ（JuceRemoteSession が処理する）
    jmremote::JuceRemoteSession::Product makeProduct(TinyVUAudioProcessor& processor);
}
