# 02 キッティング・書き込み手順

## 1. 部品準備・配線

[部品表](04_equipment.md)と[配線図](01_design.md)を参照する。USBを抜いた状態で作業する。ピンヘッダを撤去し、基板裏から4本を引き出してXIAOへ接続する。細い柔軟な撚り線（AWG30程度は推奨値）を使用し、必要な長さは配置に合わせる。隣接パッドのブリッジ、VCC/GNDの短絡、各線の導通を確認する。線の色だけで結線を判断しない。

## 2. Windows / Arduino IDEの準備

1. Arduino IDE 2.xをインストールする（https://www.arduino.cc/en/software）。
2. ファイル → 基本設定 → 追加のボードマネージャのURL に次を登録。

   ```text
   https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
   ```

3. ボードマネージャで `pico` を検索し、Earle F. Philhowerの `Raspberry Pi Pico/RP2040/RP2350` をインストールする。Seeedの案内では4.2.0以降が必要。実機書き込み時の正確な導入版は記録なし。次回ビルド時に記録すること。
4. ツール → ボード → `Seeed Studio XIAO RP2350` を選ぶ。

| 設定 | 選択 |
|---|---|
| USB Stack | Pico SDK |
| CPU Architecture | ARM |
| CPU Speed | 150MHz（標準） |
| その他 | デフォルト |

v0.5は上記USBスタックを使用する。外部マウスライブラリの導入は不要。

## 3. スケッチを開く・書き込む

1. ZIPをすべて展開し、`firmware/RP2350_Joystick_Mouse/RP2350_Joystick_Mouse.ino` を「ファイル → 開く」で開く。同じフォルダーに `Controls.h` と `DriftTracker.h` を置く。パス文字列をコード欄に貼り付けない。
2. 初回・回復時はUSBを抜き、BOOTを押しながらUSB接続し、BOOTを離す。通常の更新時は認識されたCOMポートからアップロードできる場合がある。
3. ✓（検証）でコンパイルし、→（書き込み）で転送する。BOOT時はRP2350ドライブが表示される場合がある。正常に書き込めば再起動する。
4. 起動後約1秒はジョイスティックに触れない。PCでマウスとして動くことを確認する。

以前の実機書き込み成功ログ（v0.1、環境依存の値）：

```text
Sketch: 57944 / 2088960 bytes (2%)
Global variables: 14220 / 524288 bytes (2%)
Resetting COM5
Converting to uf2, output size: 161280, start address: 0x2000
Scanning for RP2040 devices
Flashing F: (RP2350)
Wrote 161280 bytes to F:/NEW.UF2
```

このログは過去の実績であり、今回の再コンパイル結果ではない。COM番号・ドライブ文字・サイズは固定値ではない。

## 4. 方向と速度の確認

180°回転した組込み向けの設定は `INVERT_X=false`、`INVERT_Y=true`。上下左右・斜め方向を確認し、逆の軸だけ反転する。v0.2は回転前の比較用として保持する。

R36S（640×480）ではまず初期値のまま試す。速度を変える場合は[倍率の一覧](../firmware/RP2350_Joystick_Mouse/README.md)に従い、`POINTER_SCALE` を変更して再書き込みする。

Arduino IDEのシリアルモニタを115200bpsで開く。`X Y CX CY Xmin Xmax Ymin Ymax CAL` を確認する。CAL=OKで静止すること。中立、左、右、上、下の最大変位の値を記録し、必要なら正負範囲を中立との差に変更する。例えば中立2050・最小1200なら負方向850。各値1000は暫定値であり、実測は未実施。

| 症状 | 対応 |
|---|---|
| 左右・上下が逆 | 該当するINVERTフラグを切替 |
| カーソルが速い/遅い | POINTER_SCALEを下げる/上げる。Full HDの旧設定は1.0f |
| 少し倒しただけで最高速になる | X/Yの実測範囲と各軸の正負範囲を照合する |
| 勝手に動く | 中立状態で再起動、配線確認、必要ならDEADZONEを増加 |
| CAL=FAIL | 配線・電圧を確認し、中立で再起動 |
| ADCだけ読みたい | ENABLE_MOUSE=falseにして再書き込み |
| stray '\' in program | パス文字列をコード欄に貼っていないか確認 |
| 書き込み不可・暴走 | USBを抜き、BOOTモードで再書き込み |

## 5. ケース組立後の受入チェック

- [ ] 短絡なし・4線導通確認
- [ ] USB HIDとして認識、ボタン未操作時にクリック・スクロール出力なし
- [ ] 中立で停止、CAL=OK
- [ ] 上下左右・斜め操作が正しい
- [ ] 指を離せば停止、速度・精密操作に問題なし
- [ ] ケース装着後も全方向で機械的干渉なし
- [ ] 基板・配線の挟み込みなし、引張荷重がはんだ部に集中しない
- [ ] キーボードへの固定状態、配線経路、画面・キーとの干渉なし
- [ ] Arduino-Pico版、印刷条件、最終設定を記録

| 記録項目 | 実績記入欄 |
|---|---|
| 作業日・担当 | |
| Arduino IDE / Arduino-Pico版 | |
| 使用スケッチ版 | |
| INVERT_X / INVERT_Y | |
| X min / center / max | |
| Y min / center / max | |
| POINTER_SCALE / SPEED_CURVE / DEADZONE | |
| ケース版 / 材料 / 積層ピッチ | |
| 組立・動作検査結果 | |
