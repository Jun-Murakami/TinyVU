// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Jun Murakami
import { useCallback, useEffect, useState } from 'react';
import { juceBridge } from '../bridge/juce';

/** スマホリモート（JmRemote）の状態。native 側 remote_action / "remoteStatus" イベントと同じ形。 */
export interface RemoteInfo {
  /** このビルドにリモート機能が入っているか（TINYVU_ENABLE_REMOTE） */
  available: boolean;
  /** 利用者が OFF にしていない（JmRemote Hub が動いていれば自動でつながる） */
  enabled: boolean;
  /** 接続処理が動いている（ハブを見つけた） */
  running: boolean;
  /** ハブに登録済み */
  connected: boolean;
  status: string;
}

const OFF: RemoteInfo = { available: false, enabled: false, running: false, connected: false, status: 'Off' };

function toInfo(v: unknown): RemoteInfo {
  if (!v || typeof v !== 'object') return OFF;
  const o = v as Record<string, unknown>;
  return {
    available: Boolean(o.available),
    enabled: Boolean(o.enabled),
    running: Boolean(o.running),
    connected: Boolean(o.connected),
    status: typeof o.status === 'string' ? o.status : 'Off',
  };
}

/**
 * Remote ON/OFF・接続状態と、スマホからの Identify（枠の点滅）を扱う。
 * Web デモ（isWebMode）では何もしない。
 */
export function useRemote(isWebMode: boolean) {
  const [info, setInfo] = useState<RemoteInfo>(OFF);
  const [identifyFlash, setIdentifyFlash] = useState(false);

  // Justified effect: native のイベント（状態変化・Identify）購読と初回の状態取得。
  useEffect(() => {
    if (isWebMode) return;
    let flashTimer: number | undefined;
    const statusId = juceBridge.addEventListener('remoteStatus', (d: unknown) => setInfo(toInfo(d)));
    const identifyId = juceBridge.addEventListener('remoteIdentify', () => {
      setIdentifyFlash(true);
      window.clearTimeout(flashTimer);
      flashTimer = window.setTimeout(() => setIdentifyFlash(false), 1200);
    });
    void juceBridge.callNative('remote_action', 'status').then((r: unknown) => setInfo(toInfo(r)));
    return () => {
      juceBridge.removeEventListener(statusId);
      juceBridge.removeEventListener(identifyId);
      window.clearTimeout(flashTimer);
    };
  }, [isWebMode]);

  const toggle = useCallback(async () => {
    const r = await juceBridge.callNative('remote_action', 'toggle');
    setInfo(toInfo(r));
  }, []);

  return { info, toggle, identifyFlash };
}
