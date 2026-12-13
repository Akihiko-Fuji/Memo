# RP2350 Joystick Mouse Kit

**2026-12-12 / 製作・保守資料一式**

XIAO RP2350とOPEN-SMART 4ピンアナログジョイスティックを用いた、カーソル移動専用の有線USB HIDデバイス。クリック・スクロール・外付けボタンは実装しない。小型キーボード脇への組込みを想定し、操作部と制御基板を分離した構成とする。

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

- `firmware/RP2350_Joystick_Mouse/RP2350_Joystick_Mouse.ino`：v0.3-rc1。180°回転した組込み向けの設定。回転後の実機動作は未確認。
- `firmware/reference/v0.2/RP2350_Joystick_Mouse/RP2350_Joystick_Mouse.ino`：実機で操作感が良好と報告された設定の再構成版。回転前の向き。
- `3dp/v1.2/joystick_case_left.stl`、`joystick_case_right.stl`：ケース最新版の既存STL。
- `3dp/v1.2/joystick_case.scad`：編集用OpenSCADデータ。
- `hardware/`：写真、実測寸法、配線図、メーカー提供回路図・サンプル。
- `archive/`：過去の配布ZIP（v0.1スケッチ、ケースv1.0/v1.1）。混用しないこと。
- `SHA256SUMS.txt`：収録ファイルの照合用ハッシュ。

## 現時点の完成度

電子回路およびUSB HIDは実機動作済み。v0.2相当の速度調整はユーザー確認済み。今回収録の180°反転版は実機未確認。ケースはv1.2のCAD/STL生成まで完了しているが、現物との嵌合、印刷強度、キーボードへの固定方法は未確定。書き込み済みUF2バイナリは提供されていないため収録していない。

本一式は過去の成果物と今回の整理・設定差分をまとめたもので、最終量産リリースではない。
