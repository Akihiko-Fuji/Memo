# 04 利用機器・部品表（BOM）

## 採用部品

| 品目 | 型番・仕様 | 数量 | 備考 |
|---|---|---:|---|
| 制御基板 | Seeed Studio XIAO RP2350 | 1 | 実機動作確認済み、USB-C / 3.3V ADC |
| 操作部 | OPEN-SMART 4-pin Analog Joystick (without button) | 1 | 23.95mm角PCB、2軸、ピン撤去済み |
| 接続線 | 細径撚り線（AWG30程度を推奨） | 4本 | 長さ・線材の実採用値は未記録 |
| USBケーブル | USB-C、データ通信対応 | 1 | PC側コネクタは環境に合わせる |
| 3DP部品 | ケースv1.2 LEFT / RIGHT | 各1 | 既存STL収録。実印刷未確認 |
| 締結ねじ | M2×8 | 2 | 樹脂タップ受け、インサートなし（設計値） |
| 絶縁・保護材 | 適宜 | 任意 | XIAO収納・配線保護用。実装方法未確定 |
| 組込み先 | 小型PC＋キーボード | 1 | 添付写真参照、正式型番は未確認 |

## 工具・作業環境

はんだごて、はんだ、吸取線または吸取器、ピンセット、ニッパ、ワイヤストリッパ、テスター、ノギス、M2タップ・ドライバー、3Dプリンタ・スライサー、Windows PC・Arduino IDE 2.x、OpenSCAD。工具の具体的なメーカー・型番・3Dプリンタ機種・フィラメントの実採用品は未確認。上記は作業に必要なもの・推奨構成であり所有機器の断定ではない。

## 採用しなかった検討部品

ESP32-C3（有線USB HID目的では不採用）、XIAO RP2040（検討・注文したが最終版ではRP2350採用）、秋月 AE-SKRHAAE010-BO（4方向デジタル＋センタープッシュ、テスト用購入）、外付けクリックスイッチ（最終版ではなし）。

## 購入先・技術資料

- OPEN-SMARTジョイスティック 初期購入先として提示されたリンク：https://ja.aliexpress.com/item/1005006734905352.html
- 追加で提示されたAliExpressリンク：https://ja.aliexpress.com/item/4000965985489.html （ページ内容は未確認、商品同定はしない）
- XIAO RP2350 公式Arduino入門・ピン配置：https://wiki.seeedstudio.com/ja/xiao_rp2350_arduino/
- Arduino-Pico：https://github.com/earlephilhower/arduino-pico
- USB仕様：https://arduino-pico.readthedocs.io/en/latest/usb.html
- Arduino IDE：https://www.arduino.cc/en/software
- OpenSCAD：https://openscad.org/
- 不採用の秋月デジタルスイッチ：https://akizukidenshi.com/catalog/g/g115233/
- メーカー提供原資料：`hardware/vendor/`（ユーザー提供ZIPを原本のまま保管。展開版も同梱）

メーカー資料の旧Arduinoサンプルの5V配線は今回使用しない。購入先ページの価格・在庫、現時点の販売品の同一性は未検証。
