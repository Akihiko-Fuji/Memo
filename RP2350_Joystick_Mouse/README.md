# RP2350 Joystick Mouse Kit

**製作・保守資料一式 ／ ファームウェア v0.5**

XIAO RP2350とOPEN-SMART 4ピンアナログジョイスティックを用いた有線USB HIDマウス。操作部と制御基板を分離し、小型キーボード脇への組込みを想定している。外付けボタンでクリック・スクロールも可能。

**R36S（640×480）向けにカーソル速度を従来の約1/3に設定済み。** Full HDに戻す場合は `POINTER_SCALE` を `1.0f` に変更する。[書き込み・速度調整・ボタン配線](firmware/RP2350_Joystick_Mouse/README.md)

![実装構想](hardware/photos/02_mounting_concept.webp)

## 最初に読む資料

| 資料 | 内容 |
|---|---|
| [01 設計仕様](docs/01_design.md) | システム構成、配線、動作仕様、現状 |
| [02 キッティング・書き込み](docs/02_kitting.md) | 部品準備、配線、Arduino IDE、書き込み、調整、検査 |
| [03 3DP・組立](docs/03_enclosure.md) | CAD寸法、STL、印刷、組立、調整 |
| [04 利用機器・部品表](docs/04_equipment.md) | BOM、工具、購入先、参考資料 |
| [05 変更履歴・検証](docs/05_validation.md) | バージョン管理、確認済み事項・未確認事項 |

## 使用するファイル

- [RP2350_Joystick_Mouse.ino](firmware/RP2350_Joystick_Mouse/RP2350_Joystick_Mouse.ino) はv0.5。180°回転した組込み向け。同じフォルダーの `Controls.h` と `DriftTracker.h` も必要。
- `firmware/reference/v0.2/RP2350_Joystick_Mouse/RP2350_Joystick_Mouse.ino`：実機で操作感が良好と報告された設定の再構成版。回転前の向き。
- `3dp/v1.2/joystick_case_left.stl`、`joystick_case_right.stl`：ケース最新版の既存STL。
- `3dp/v1.2/joystick_case.scad`：編集用OpenSCADデータ。
- `hardware/`：写真、実測寸法、配線図、メーカー提供回路図・サンプル。
- `archive/`：過去の配布ZIP（v0.1スケッチ、ケースv1.0/v1.1）。混用しないこと。
- `SHA256SUMS.txt`：収録ファイルの照合用ハッシュ。

## 現時点の完成度

電子回路およびUSB HIDは旧版で実機動作済み。v0.5は模擬入力で検証済み。R36Sでの操作感は未確認。ケースはv1.2のCAD/STL生成まで完了しているが、現物との嵌合、印刷強度、キーボードへの固定方法は未確定。UF2バイナリは収録していない。

本一式は過去の成果物と今回の整理・設定差分をまとめたもので、最終量産リリースではない。
