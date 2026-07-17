# M5StampS3 BAT BLE TFT Text Display

PCで入力した文字をBLEでM5StampS3 BATへ送り、SPI接続の小型TFT LCDに表示するPlatformIOプロジェクトです。

## 想定部品

- M5Stack M5StampS3 BAT
- `1.28"TFT" ver1.0 240*240 IC:GC9A01` と印字されたSPI TFT LCD
- ブレッドボード
- ジャンプワイヤ
- USB-Cケーブル

このLCDはGC9A01コントローラの240x240 TFTです。LCD側の `SDA` はSPIの `MOSI`、`SCL` はSPIの `SCK` として使います。

表示は黒背景に緑文字のコマンドライン風です。日本語はLovyanGFXの `efontJA_16` を使ってUTF-8で描画します。ひらがな、カタカナ、基本的な漢字は表示できる想定ですが、すべての漢字や絵文字まで保証されるわけではありません。

この1.28インチGC9A01 LCDは円形表示なので、文字は四隅に描かず、円の内側に収まる中央の安全領域だけに表示します。

## 配線

LCD側のピン名は、基板に印字されている `VCC`, `GND`, `DIN`, `CLK`, `CS`, `DC`, `RST`, `BL` を見てください。ピンヘッダ版仕様書では、キャリア側 `J_LCD1` は `VCC,GND,DIN,CLK,CS,DC,RST,BL` の順です。

| M5StampS3 BAT | LCD | 意味 |
| --- | --- | --- |
| `3V3` | `VCC` | 電源 |
| `GND` | `GND` | GND |
| `G5` / `GPIO5` | `DIN` / `SDA` | SPIデータ / MOSI |
| `G6` / `GPIO6` | `CLK` / `SCL` | SPIクロック / SCK |
| `G7` / `GPIO7` | `CS` | チップ選択 |
| `G4` / `GPIO4` | `DC` | データ/コマンド |
| `G8` / `GPIO8` | `RST` | リセット |
| `G9` / `GPIO9` | `BL` / `BLK` | バックライト |

TFT LCDは3.3V系のものが多いので、最初は `VCC` をM5StampS3 BATの `3V3` に繋いでください。LCDモジュール側に `5V` 対応と明記されている場合だけ `5V` も候補になります。

タスク選択用の3ボタンは、各ボタンの片側をGPIO、もう片側を `GND` に繋ぎます。内部プルアップを使うので抵抗は不要です。

| M5StampS3 BAT | ボタン | 動作 |
| --- | --- | --- |
| `G1` / `GPIO1` | `SW_MAIN` / Button 1 | 選択を上へ |
| `G2` / `GPIO2` | `SW_A` / Button 2 | 選択を下へ |
| `G3` / `GPIO3` | `SW_B` / Button 3 | 選択中タスクをクリア |

## 書き込み

VS CodeのPlatformIOでこのフォルダを開き、PlatformIOの `Upload` を実行してください。

ターミナルから実行する場合:

```sh
~/.platformio/penv/bin/pio run -t upload
```

M5StampS3 BATで書き込みモードに入りにくい場合は、USB接続後に `PWR` ボタンを約3秒長押ししてから書き込みます。

シリアルログを見る場合:

```sh
~/.platformio/penv/bin/pio device monitor
```

## PCから文字を送る

初回だけPythonライブラリを入れます。すでにこのフォルダでは `.venv` を作ってあります。

```sh
source .venv/bin/activate
python -m pip install -r requirements.txt
```

M5StampS3 BATを書き込んでLCDに `>READY` と出ている状態で:

```sh
python scripts/send_text_ble.py
```

1回だけ送る場合:

```sh
python scripts/send_text_ble.py --once "Hello M5Stamp"
```

日本語テスト:

```sh
python scripts/send_text_ble.py --once "こんにちは M5Stamp 日本語テスト"
```

TPOD Shard表示テスト:

```sh
python scripts/send_text_ble.py --once "TPODSHARD|write||今日|>ADDED TASK|円形LCDを最大限活かすテスト"
```

`TPODSHARD|状態|優先度|期限|ステータス|タスク本文` の形式で送ると、上部に顔文字風のビット顔、その下に常時コンソール、下部にタスク本文を表示します。ステータスは `>READY`, `>LISTENING`, `>ADDED TASK` や検索結果などを入れる場所です。長いステータスは横スクロールします。タスク本文に改行を入れると、アプリ側のタスク欄のように複数タスクを積み上げて表示します。受け取ったタスク一覧はM5StampS3 BAT内に保存され、BLE未接続や再起動後も最後の一覧を表示します。

macOSでBluetoothの許可を求められたら、VS Codeまたはターミナルに許可を与えてください。

Codex内の実行環境からBLE送信すると、macOSのBluetoothプライバシー制御でPythonが強制終了することがあります。その場合はVS Codeのターミナル、または通常のターミナル.appから上のコマンドを実行し、`システム設定 > プライバシーとセキュリティ > Bluetooth` で実行元アプリを許可してください。

## 画面が出ない/崩れる場合

現在の設定は `GC9A01` / `240x240` です。画面が一部だけ光る場合は、まず `SDA` と `SCL` の配線を確認してください。

```ini
-D DISPLAY_GC9A01
-D TFT_WIDTH=240
-D TFT_HEIGHT=240
-D TFT_MEMORY_WIDTH=240
-D TFT_MEMORY_HEIGHT=240
```

画面の向きだけ違う場合は、`TFT_ROTATION` を `0`, `1`, `2`, `3` のどれかに変えてから再書き込みしてください。

```ini
-D TFT_ROTATION=0
```

色だけがおかしい場合は、`TFT_INVERT` または `TFT_RGB_ORDER` を試します。

```ini
-D TFT_INVERT=1
-D TFT_RGB_ORDER=1
```

このLCDでは黒背景・緑文字にするため `TFT_INVERT=1` を使っています。`TFT_INVERT=0` だと白背景・紫文字のように反転して見える場合があります。

## 現在のピン設定

`platformio.ini` のここで変更できます。

```ini
-D TFT_RST_PIN=8   ; GPIO8 = M5StampS3 BAT G8 / LCD RST
-D TFT_CS_PIN=7    ; GPIO7 = M5StampS3 BAT G7 / LCD CS
-D TFT_DC_PIN=4    ; GPIO4 = M5StampS3 BAT G4 / LCD DC
-D TFT_MOSI_PIN=5  ; GPIO5 = M5StampS3 BAT G5 / LCD DIN
-D TFT_SCLK_PIN=6  ; GPIO6 = M5StampS3 BAT G6 / LCD CLK
-D TFT_BLK_PIN=9   ; GPIO9 = M5StampS3 BAT G9 / LCD BL
-D TFT_BLK_ACTIVE=1
-D BUTTON_PREV_PIN=1
-D BUTTON_NEXT_PIN=2
-D BUTTON_CLEAR_PIN=3
```

## PDMマイクのUSBシリアルテスト

最初の確認用に、通常のLCD/BLEファームとは別の `m5stack-stamps3-bat-pdm-test` 環境を用意しています。このテストファームはPDMマイクを読み取り、USBシリアルでPCへ16kHz/16bit/mono PCMを送ります。

配線は、今のLCDと3ボタンを避けるため次を使います。

| M5StampS3 BAT | PDMマイク | 意味 |
| --- | --- | --- |
| `3V3` | `VDD` / `3V` | 電源 |
| `GND` | `GND` | GND |
| `G10` / `GPIO10` | `CLK` / `BCLK` / `SCK` | PDMクロック |
| `G11` / `GPIO11` | `DAT` / `DOUT` / `DATA` | PDMデータ |
| `GND` | `SEL` / `L/R` | 左チャンネル選択。音が出ない場合は `3V3` 側も試す |

書き込み:

```sh
~/.platformio/penv/bin/platformio run -e m5stack-stamps3-bat-pdm-test -t upload
```

PC側で受信して音量メーターを見つつWAV保存:

```sh
python3 -m pip install -r requirements.txt
python3 scripts/pdm_mic_serial_test.py --seconds 10 --out pdm_mic_test.wav
```

声を出したときに `rms` / `peak` とバーが大きく動けば、PDMマイク入力とUSB転送はOKです。通常のLCD/BLE表示へ戻すときは、通常環境を書き込み直します。

```sh
~/.platformio/penv/bin/platformio run -e m5stack-stamps3-bat -t upload
```
