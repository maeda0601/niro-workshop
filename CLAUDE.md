# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## このリポジトリについて

研修（ワークショップ）用のリポジトリ。コードは `datalogger/datalogger.ino`（研修課題の本体）だけで、lint と自動テストの仕組みはない。動作は実機で確認する。

- `CLAUDE.template.md` … **新規プロジェクトへコピーして使う雛形**。このリポジトリ自体への指示ではないので、`<< >>` の箇所は埋めずに残す
- `okf_summary.md` … Open Knowledge Format（OKF）v0.3 の仕様まとめ。雛形の「ファイル整理の仕様」はこれを根拠にしているため、仕様に関わる内容を直すときは両方を揃える
- `課題.txt` … 研修課題（下記）

## 研修課題：スタンドアロン型データロガー

ESP32 WROOM 開発ボードで温度・湿度・気圧・照度を測り、OLED に 3 秒ごとに表示し、SD カードに 10 分ごとに記録する。Wi-Fi のない環境で動かすため、時刻は RTC モジュールから取る。部品と結線の正本は `課題.txt`。

実装時に見落としやすい点：

- SD カードの SPI は CLK が GPIO 13（ESP32 の VSPI 既定の 18 ではない）。CS=27、MOSI=23、MISO=19 とあわせてピンを明示して初期化する
- ENV III・RTC・OLED は同じ I2C バス（SDA=21、SCL=22）を共有する。ENV III の位置は、他の I2C センサーに差し替えられる想定
- 照度センサーは GPIO 34 のアナログ入力で、**暗いほど電圧が高い**（室内 約 0.7V、手で覆うと 約 2.9V）。最大 3 個まで増やせる（追加分は GPIO 35、32）
- RTC は I2C アドレス `0x51`（PCF8563 系と判断。DS1307/DS3231 の `0x68` ではない）。ほかの実機の応答は OLED `0x3C`、SHT30 `0x44`、QMP6988 `0x70`
- タッチセンサー（GPIO 4、タッチ時 High）は、SD カードを保護するために書き込みを一時保留する用途
- USB 電圧モニター（100kΩ と 47kΩ の分圧）は GPIO 33 のアナログ入力（ADC1）

## ビルドと書き込み

Arduino CLI と `esp32:esp32` コアを使う。ライブラリは `U8g2` と `M5Unit-ENV`。

```powershell
arduino-cli lib install U8g2 M5Unit-ENV
```

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32 datalogger
```

```powershell
arduino-cli upload --fqbn esp32:esp32:esp32 -p COM6 datalogger
```

ポート番号は環境で変わる（`arduino-cli board list` で確認）。シリアルは 115200bps で、`R`（すぐに記録）、`D`（今日の記録を表示）、`T 年 月 日 曜日 時 分 秒`（RTC の設定。日曜=0）を受け付ける。

## プログラムの構成

- 記録はいったんメモリの待ち行列（144 件）に入れてから SD カードへ書く。保留中や書き込み失敗のときは行列に残り、再開時や次の表示更新で書き直す。電源を切ると消える
- タッチするたびに保留と再開が切り替わる。カードを抜き差しできるように、書き込みのたびにマウントして閉じる
- 記録は毎時 00、10、20…分の区切り。ファイルは日ごとの `/YYYYMMDD.csv`

## 文書の書き方

- 説明・回答・コードコメントは日本語で書く
- 知識をまとめる Markdown は OKF v0.3 に従う（1 ファイル 1 コンセプト、YAML フロントマターに `type` 必須）。`CLAUDE.md` などの指示ファイルにはフロントマターを付けない。詳しい規則は `CLAUDE.template.md` の「ファイル整理の仕様」を参照
- `okf_summary.md` の内容に意味のある変更をしたら、`generated.at` を更新する
