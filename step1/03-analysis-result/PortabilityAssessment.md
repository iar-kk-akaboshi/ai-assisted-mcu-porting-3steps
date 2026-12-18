# 8051互換マイコン から Infineon PSC1M3 への移植性評価

## 1. Executive Summary

**Evidence:** 移植元プロジェクトは C8051F560 / EW8051 の 8051 ツールチェーンを指定しています。対象コードは SFR の直接操作、8051 向けコンパイラ拡張、Timer2 ISR、UART0、ADC0、GPIO 設定を含みます。[P.ewp](../01-source/P.ewp#L7) [P.ewp](../01-source/P.ewp#L254) [8051device.h](../01-source/8051device.h#L13) [main.c](../01-source/main.c#L19)

**Assessment:** アプリケーションの一部ロジックや文字列出力処理は再利用候補ですが、周辺機能と起動・割込み処理は ModusToolbox PDL に合わせた置換が必要です。単純な再コンパイル移植はできません。PSC1M3 の実際の PDL API・ボード配線・クロック条件は提供資料から確認できず、適合性は未検証です。

| 項目 | 結果 |
|---|---|
| 移植 readiness | **22 / 100** |
| Grade | **D**（本報告の評価区分では 50 点未満） |
| 信頼度 | **Medium** |
| 判定の範囲 | 指示書で指定された4ソースファイルと `P.ewp` の静的確認。PSC1M3 向けビルド・実機検証は未実施。 |

### Major Risks

1. 8051 SFR アドレス・ページ・周辺レジスタに強く結合している。
2. EW8051 固有の宣言、割込み指定、固定ベクタ、起動フックを使用している。
3. `int` 幅、union の表現、ハードウェア依存の delay / Timer2 設定が移植時の動作差を生みうる。

### Major Opportunities

1. `uart_puts`、数値整形、条件判定など、周辺レジスタから分離しやすい処理が存在する。
2. PSC1M3 PDL の呼び出しを小さな GPIO/UART/ADC/Timer 層にまとめ、アプリケーション層との境界を設けられる。
3. 条件判定関数とテスト用 `TEST_MODE` 分岐を足掛かりに、ハードウェア非依存テストを拡張できる。

## 2. Fact

### 2.1 対象範囲とインベントリ

| Fact | 根拠 |
|---|---|
| 指示書指定の C ソースは2ファイル、ヘッダーは2ファイル。 | [main.c](../01-source/main.c), [main_uart.c](../01-source/main_uart.c), [main_uart.h](../01-source/main_uart.h), [8051device.h](../01-source/8051device.h) |
| 合計物理行数は477行。空行および行頭がコメントの行を除いた単純集計は314行（行内コメントは残る）。 | 上記4ファイルを行単位で集計。厳密な論理LOCではない。 |
| C の主要モジュールは `main` と UART/周辺処理を含む `main_uart` の2つ。 | [main.c](../01-source/main.c#L17), [main_uart.c](../01-source/main_uart.c#L77) |
| `main.c` は初期化、メインループ、ボタン・ADC・出力処理を持つ。 | [main.c](../01-source/main.c#L17) [main.c](../01-source/main.c#L89) |
| `main_uart.c` は UART、Timer2 ISR、ADC 読み出し、delay、日付受信処理を持つ。 | [main_uart.c](../01-source/main_uart.c#L64) [main_uart.c](../01-source/main_uart.c#L128) [main_uart.c](../01-source/main_uart.c#L164) [main_uart.c](../01-source/main_uart.c#L183) |
| `P.eww` は `P.ewp` と `UnitTest.ewp` を参照する。指示書どおり UnitTest は評価対象外とした。 | [P.eww](../01-source/P.eww#L3) 指示書の対象範囲 |
| `P.ewp` の toolchain は `8051`、device は `C8051F560`、リンカ設定は C8051F560 用 `.xcl` を参照する。 | [P.ewp](../01-source/P.ewp#L7) [P.ewp](../01-source/P.ewp#L254) [P.ewp](../01-source/P.ewp#L832) |

#### コード分類

| 分類 | Fact |
|---|---|
| Application | `main.c` のメインループ、押しボタン処理、計算・UART表示。`main_uart.c` にも日付処理などのアプリケーションロジックがある。 |
| Driver | GPIO/UART/ADC/Timer 初期化とアクセス、ISR、SFR 定義。 |
| Middleware | 対象4ファイル内では検出されず。 |
| RTOS | 対象4ファイル内では RTOS API / RTOS ヘッダーを検出せず。 |
| Generated Code | 生成コードと判定できる根拠は確認できず、**不明**。 |
| Third Party Library | 対象4ファイル内ではライブラリ使用を確認できず。 |

### 2.2 CPU・ツールチェーン依存

| Fact | Count / Evidence |
|---|---|
| `8051device.h` に SFR オブジェクトが34個ある（単独レジスタ宣言30個、union を使うビットフィールドレジスタ宣言4個）。 | [8051device.h](../01-source/8051device.h#L16) [8051device.h](../01-source/8051device.h#L47) |
| SFR 宣言は `__sfr`、`__no_init`、`volatile`、`@ address` を使用する。 | [8051device.h](../01-source/8051device.h#L16) |
| IAR 8051 向け拡張として `__near_func`、`__root`、`__interrupt`、`#pragma vector` を確認。 | [main_uart.c](../01-source/main_uart.c#L30) [main_uart.c](../01-source/main_uart.c#L164) |
| `SFRPAGE` の切り替え、固定割込みベクタ `0x2B`、8051 のポート/SFR 名を使用する。 | [main.c](../01-source/main.c#L19) [main_uart.c](../01-source/main_uart.c#L164) [8051device.h](../01-source/8051device.h#L27) |
| ASM、レジスタバンク操作、CPU intrinsic の使用は対象4ファイル内では検出されず。 | 対象4ファイルの静的確認。 |
| `__far`、`__attribute__`、独自リンカセクション指定はソース内では検出されず。 | 対象4ファイルの静的確認。プロジェクトのリンカ設定自体は C8051F560 用。 |

### 2.3 周辺機能依存

| 種別 | 観測された使用 |
|---|---|
| GPIO | P0.4/P0.5、P1.3/P1.4、P2.0 の設定・読み書き。3ポートを参照。 |
| UART | UART0、115200 baud の設定式、送受信フラグと SBUF0 の直接アクセス。 |
| ADC | ADC0、P2.0 / AIN16 選択、変換開始・完了待ち、結果読み出し。 |
| Timer | Timer2 の reload/counter、割込み有効化と ISR。 |
| その他 | 内部クロック設定、クロスバー設定、watchdog 無効化。 |
| SPI / I2C / DMA / CAN / USB / Ethernet / PWM | 対象4ファイル内では使用を検出せず。システム全体で未使用という意味ではない。 |

根拠: [main.c](../01-source/main.c#L22) [main.c](../01-source/main.c#L28) [main.c](../01-source/main.c#L43) [main.c](../01-source/main.c#L51) [main.c](../01-source/main.c#L61) [main.c](../01-source/main.c#L67) [main_uart.c](../01-source/main_uart.c#L80) [main_uart.c](../01-source/main_uart.c#L164) [main_uart.c](../01-source/main_uart.c#L183)

### 2.4 型・変換・データレイアウト

| Fact | Evidence |
|---|---|
| 使用型は `char`、`unsigned char`、`short`、`unsigned short`、`int`、`unsigned int`、`unsigned long`。`long long` と `<stdint.h>` の固定幅整数型は検出されず。 | [main_uart.c](../01-source/main_uart.c#L36) [main_uart.c](../01-source/main_uart.c#L45) [main_uart.h](../01-source/main_uart.h#L28) |
| `sizeof`、`enum`、`#pragma pack`、`__packed`、`aligned` 指定は検出されず。 | 対象4ファイルの静的確認。 |
| アプリケーションの日付データに1個の union があり、`unsigned long` と `day/month/year` の構造体を重ねている。ヘッダーの extern 宣言は同じデータ宣言に対応する。 | [main_uart.c](../01-source/main_uart.c#L45) [main_uart.h](../01-source/main_uart.h#L35) |
| `8051device.h` に SFR 用 union/bitfield 定義が4個ある。 | [8051device.h](../01-source/8051device.h#L47) [8051device.h](../01-source/8051device.h#L56) [8051device.h](../01-source/8051device.h#L65) [8051device.h](../01-source/8051device.h#L74) |
| 明示キャストによる `unsigned long` → `unsigned char` の切り出しがある。 | [main.c](../01-source/main.c#L55) |
| `~a`、シフト、ビット演算、整数定数を使った計算がある。 | [main_uart.c](../01-source/main_uart.c#L139) [main_uart.c](../01-source/main_uart.c#L199) [main.c](../01-source/main.c#L64) |
| 電圧・照度計算は整数演算。 | [main.c](../01-source/main.c#L97) [main.c](../01-source/main.c#L98) |
| ポインタを整数へ、または整数をポインタへ変換するコード、ポインタのシリアライズ、関数ポインタは検出されず。 | 対象4ファイルの静的確認。 |

#### 暗黙変換・型変換の個別確認

Count は変換が観測された式/呼び出しサイト数（全ての言語上の昇格を数えた数ではない）。

| 分類 | Count / Fact | Impact / Recommended Fix |
|---|---|---|
| Signed/Unsigned Conversion | 1 箇所: `~a == 0x0003`。 | 整数昇格後の符号・幅に依存する。条件の意図を確定し、必要な幅と符号を明示する。 |
| Integer Narrowing Conversion | 3 箇所: UART reload 値の2 byte 取り出し、DATE コマンド文字の `unsigned char` 化。 | 意図した切り捨て範囲を確認し、固定幅型と範囲チェックを明示する。 |
| Integer Promotion | 3 箇所の主な式群: `~a`、シフト、ビットマスク。 | 8-bit/16-bit 値と整数定数の昇格規則をターゲットコンパイラで確認する。 |
| Arithmetic Conversion | 3 箇所: UART reload 式、電圧計算、照度計算。 | 中間値の幅・上限・丸めを検証し、固定幅型を使用する。 |
| Function Argument Conversion | 7 呼び出しサイト: `judge_condition`、`uart_put_uint`、`uart_put_uint_padded` の呼び出し。 | `unsigned int` / `unsigned short` / `unsigned char` から引数型への変換と範囲を確認する。 |
| Function Return Conversion | 0 件の不一致を検出。`judge_condition()` は `int`、`read_adc0()` は `unsigned int` を返す。 | 既知の戻り型不一致はない。ツールチェーン警告で再確認する。 |
| Float → Integer / Integer → Float | 0 件を検出。 | 浮動小数点変換に起因するリスクは本範囲では確認されない。 |
| Enum Conversion | 0 件を検出。 | enum 型の変換リスクは本範囲では確認されない。 |
| Pointer → Integer / Integer → Pointer | 0 件を検出。 | ポインタ表現変換リスクは本範囲では確認されない。 |

**構造体レイアウトの観測:** 定義上の構造体は、日付用1個と SFR bitfield 用4個の計5個。日付 union は受信バイトを `alldata` のシフトで組み立て、別メンバーの `date_t` として参照するため、バイト順・型幅・配置の確認が必要。[main_uart.c](../01-source/main_uart.c#L45) [main_uart.c](../01-source/main_uart.c#L138)

| Structure | Count | Padding Risk | Alignment Risk | Endianness Risk | 移行影響 / 推奨 |
|---|---:|---|---|---|---|
| `date_t` を持つ日付 union | 1 | Medium（配置未検証） | Medium（`unsigned short` を含む） | High（`unsigned long` overlay と byte shift を併用） | 固定 byte 配列と明示的 encode/decode に置換し、wire format をテストする。 |
| SFR bitfield union | 4 | 評価不能（実レジスタ定義に従う必要あり） | 評価不能 | Medium（bitfield の配置・割当は処理系依存） | PDL の register/API を使用し、独自 bitfield map を移植しない。 |
| **合計** | **5 structures** | **High 件数: 0（差異未検証）** | **High 件数: 0（差異未検証）** | **High 件数: 1** | PSC1M3 上の sizeof/offsetof と通信表現を確認する。 |

### 2.5 時間依存・アーキテクチャ・テスト性

| Fact | Evidence |
|---|---|
| `delay()` は `ms` と固定回数のループによるソフトウェア待ち。 | [main_uart.c](../01-source/main_uart.c#L64) |
| UART 送信および ADC 変換完了をポーリングで待つ。 | [main_uart.c](../01-source/main_uart.c#L80) [main_uart.c](../01-source/main_uart.c#L186) |
| Timer2 の reload 値、ISR 内のカウンタ、LED toggle がある。 | [main.c](../01-source/main.c#L67) [main_uart.c](../01-source/main_uart.c#L164) |
| `main.c` が周辺初期化とアプリケーション制御を担い、`main_uart.c` が UART/ADC/Timer とアプリケーション日付処理を同居させる。明示的な HAL 層はない。 | [main.c](../01-source/main.c#L19) [main_uart.c](../01-source/main_uart.c#L128) |
| グローバル変数を複数使用する。SFR への直接アクセスもある。 | [main_uart.c](../01-source/main_uart.c#L36) [8051device.h](../01-source/8051device.h#L16) |
| `judge_condition()` は引数を受けて値を返し、関数内でハードウェアアクセスを行わない。UART 実装には `TEST_MODE` による置換点がある。 | [main_uart.c](../01-source/main_uart.c#L77) [main_uart.c](../01-source/main_uart.c#L199) |

### 2.6 セキュリティ関連の観測

**Fact:** 対象4ファイルでは、ネットワーク処理、暗号処理、認証、動的メモリ確保、ポインタ整数変換は検出されません。UART受信は固定長コマンドと4バイトデータの処理です。[main_uart.c](../01-source/main_uart.c#L128)

**Fact:** UART送信フラグと ADC 完了フラグを無期限ポーリングする経路があります。[main_uart.c](../01-source/main_uart.c#L80) [main_uart.c](../01-source/main_uart.c#L188)

## 3. Assessment

### 3.1 移植性とリスク

| 項目 | Evidence | Reason / Assessment |
|---|---|---|
| CPU依存 | SFR 宣言34個、`SFRPAGE`、固定ベクタ、EW8051 拡張。 | 8051固有のアドレス空間・割込み・コンパイラ機能に依存する。Cortex-M0でソース再利用できる範囲は限定的。 |
| 周辺機能 | GPIO/UART0/ADC0/Timer2 をレジスタ直接操作。 | 周辺機能の初期化・読み書き・割込みを PSC1M3 PDL の該当APIへ置き換える必要がある。PSC1M3側の具体的な API/ピン構成との対応は不明。 |
| ツールチェーン | `__sfr`、`__near_func`、`__root`、`__interrupt`、`#pragma vector`。 | EW8051 から IAR EWARM へのコンパイル互換性はない。起動処理・ISR・SFR 定義をターゲット方式に置き換える必要がある。 |
| 基本型・暗黙変換 | 幅を明示しない `int`/`unsigned int`、`~a`、シフト、算術式。 | ターゲット間の型幅・整数昇格・符号変換差をコンパイラで確認する必要がある。特に `judge_condition()` の `~a == 0x0003` は型幅に依存するため、意図する条件を仕様化してから固定幅型で書き直す。 |
| 明示的な縮小変換 | UART reload 値の byte 取り出し等。 | 明示キャストがあっても、値域・意図した桁切り捨ての確認が必要。 |
| 構造体/union | 日付データの union overlay、SFR bitfield。 | union 表現、endianness、bitfield 割当順、alignment/padding の差を確認する。日付データは wire format を明示的な byte 配列と encode/decode 関数にするのが安全。 |
| タイミング | 固定ループ delay、Timer2 reload 値、CPU/周辺クロックを使う設定。 | クロックや周辺クロック源が変われば delay/周期/baud が同じとは限らない。PDL timer/clock 設定と実測で再設定する必要がある。 |
| アーキテクチャ | 明示的 HAL がなく、初期化とアプリケーション制御が混在。 | 既存モジュール分割はあるが、アプリケーションの単体移植性・保守性は低い。HAL 化率は**推定しない**（指示書 Rule-007）。 |
| テスト容易性 | グローバル状態と直接 SFR 依存の一方、`judge_condition()` と `TEST_MODE` がある。 | 純粋ロジックはテスト可能だが、周辺・ISR・状態遷移の mock 化には依存注入またはドライバ境界が必要。UnitTest の内容/実行結果は評価対象外。 |
| セキュリティ/堅牢性 | ネットワーク等は未検出。無期限ポーリングあり。 | 明白なメモリ破壊経路は観測範囲で確認できないが、脅威モデル・UART入力仕様・故障時要求がないため製品全体のセキュリティ評価は**評価不能**。ポーリング停止時の応答性・復帰動作を仕様化する。 |

### 3.2 RTOS とターゲットドライバ適合性

- **RTOS:** Fact として RTOS API は未検出。指示書に従い、RTOS 利用有無の評価は **評価不能**（対象4ファイル外の構成は未確認）。
- **ドライバ互換性:** 以下の Low は「現ソース実装をそのまま再利用できる度合い」。ターゲットの周辺機能の有無や個別 PDL API の存在を示すものではない。

| ドライバ | 評価 | Evidence / 理由 |
|---|---|---|
| GPIO | Low | ポートモード/クロスバー/SFR を直接設定。[main.c](../01-source/main.c#L28) |
| UART | Low | UART0 SFR、専用 baud generator、送受信フラグを直接操作。[main.c](../01-source/main.c#L51) [main_uart.c](../01-source/main_uart.c#L80) |
| ADC | Low | ADC0 レジスタと変換フラグを直接操作。[main.c](../01-source/main.c#L61) [main_uart.c](../01-source/main_uart.c#L183) |
| Timer | Low | Timer2 reload、割込みベクタ、SFRを直接使用。[main.c](../01-source/main.c#L67) [main_uart.c](../01-source/main_uart.c#L164) |
| SPI / I2C / PWM / DMA / CAN | 評価対象の使用なし | 対象4ファイル内に使用を検出せず。ターゲット対応状況は不明。 |

### 3.3 SDK 適合性

**Fact:** 移植先の SDK は ModusToolbox、ドライバは PDL を使用するという指示がある。対象コードには PDL 呼び出しがなく、EW8051 用 `8051device.h` が含まれる。[8051device.h](../01-source/8051device.h#L13) [main.c](../01-source/main.c#L10)

**Assessment:** 現状の SDK 適合性は Low。PSC1M3 PDL による driver 実装、IAR EWARM 用 startup/ISR、ピン/クロック設定、ビルド構成を新たに確認・作成する必要がある。ModusToolbox/PDL のバージョン、実機ボード、対象ピン、周辺 API の構成は不明。

## 4. Confidence Rating

| カテゴリ | 信頼度 | 理由 |
|---|---|---|
| コードインベントリ/CPU依存 | High | 対象ファイルと `P.ewp` の具体的な宣言・設定を確認。 |
| 周辺機能依存 | High | 直接アクセスするレジスタ・関数を確認。 |
| ツールチェーン依存 | High | EW8051 用拡張と 8051 プロジェクト設定を確認。 |
| 型/構造体リスク | Medium | 宣言と演算は確認したが、両コンパイラの実際の型幅・配置・生成コードは未検証。 |
| アーキテクチャ/テスト性 | Medium | 静的構造は確認したが、UnitTest・実行挙動・設計要件は対象外/未提供。 |
| PSC1M3 PDL 適合性 | Low | PDL/API、ボード、ピン、SDK構成が提示されていない。 |
| 総合 | Medium | 移植元の依存関係は明確だが、移植先 API と実機条件の確認が残る。 |

## 5. Score Breakdown

点数は移植 readiness（高いほど既存資産を再利用しやすい）の評価。指示書に数値採点基準・Grade境界の指定がないため、以下の点数と Grade は明示した根拠に基づく本報告内の判定区分であり、規格値ではない。点数の算術合計は22/100。Grade は A: 85–100、B: 70–84、C: 50–69、D: 0–49 と定義。

| カテゴリ | 得点 | 根拠 |
|---|---:|---|
| CPU Dependency | 2 / 20 | ASMは検出されないが、SFR 34個、8051固有拡張、固定ISRベクタがある。 |
| Peripheral Dependency | 2 / 20 | GPIO/UART/ADC/Timerを直接レジスタ操作し、ターゲットドライバへ置換が必要。 |
| Toolchain Dependency | 1 / 15 | EW8051固有構文と C8051F560 向けリンカ設定が明確。 |
| Type Safety | 6 / 15 | 固定幅型なし、日付 union/bitfield/型幅依存式がある。一方、明示キャストも一部にある。 |
| Software Architecture | 6 / 15 | 2つのCモジュールはあるが、明示的HALがなく、周辺処理とアプリケーション処理が混在。 |
| Testability | 4 / 10 | 純粋な条件判定と `TEST_MODE` の置換点はあるが、グローバル状態・直接SFR依存が残る。 |
| ModusToolbox Compatibility | 1 / 5 | PDL使用指示に対し、現ソースは8051直接アクセスであり、PDL移行を確認できない。 |

## 6. AI Automation Potential

**総合自動化率: 評価不能。** ターゲット PDL API、機能要件、テスト基準、実測した AI 支援実績がないため、根拠のある割合を算出できない。**HAL-ization rate は推定しない。**

| 作業 | 定性的評価 | Evidence / 制約 |
|---|---|---|
| 型変換 | Medium | 型宣言は特定可能だが、型幅・境界条件を確定してから変換する必要がある。 |
| 暗黙変換の修正 | Medium | `~a`、算術式、関数引数変換などを特定できるが、期待動作の仕様が必要。 |
| HAL/PDL 変換 | Low | レジスタ置換案の作成は支援可能だが、API/ピン/クロック条件が不明で自動確定できない。 |
| Driver 抽象化 | Medium | GPIO/UART/ADC/Timer の境界候補は明らかだが、ターゲット設計が必要。 |
| コメント/ドキュメント生成 | High | 既存の処理・構成に基づく草案生成は可能。事実確認は人手で必要。 |
| テスト生成 | Medium | `judge_condition()` 等は候補になるが、意図・期待値とハードウェアモックが不足。 |

## 7. Migration Effort

| 項目 | 結果 |
|---|---|
| 現行手法の工数 | **評価不能** |
| AI支援時の工数 | **評価不能** |
| 削減率 | **評価不能** |

理由: ターゲットボード、PDL/ModusToolbox のバージョンと構成、要求タイミング、機能/受入テスト、製品品質要件が提示されていない。コード規模だけから PM 数や削減率を算出すると、確認できない作業量を推測することになる。  
**参考値: 詳細レビューにより変動**（数値推定は評価不能）。

## 8. Recommendations

### Priority-1 — 8051 周辺アクセスを PSC1M3 PDL に置換する

- **Issue:** GPIO/UART/ADC/Timer、クロック、watchdog を SFR で直接制御。
- **Evidence:** [main.c](../01-source/main.c#L19) [main.c](../01-source/main.c#L28) [main.c](../01-source/main.c#L51) [main.c](../01-source/main.c#L61) [main_uart.c](../01-source/main_uart.c#L183)
- **Impact:** Cortex-M0 のレジスタ/割込み/周辺構成と互換性がない。
- **Recommended Fix:** PDL と対象ボードのピン/クロック資料を確定し、各周辺の初期化・read/write・ISR をターゲット driver に置換する。PDL 呼び出しを application から分離する。
- **Expected Benefit:** ターゲット依存コードを局所化し、動作確認と後続保守を可能にする。

### Priority-2 — コンパイラ固有起動処理と割込みを移行する

- **Issue:** EW8051 固有の SFR 宣言、startup hook、ISR構文、固定ベクタを使用。
- **Evidence:** [8051device.h](../01-source/8051device.h#L13) [main_uart.c](../01-source/main_uart.c#L30) [main_uart.c](../01-source/main_uart.c#L164) [P.ewp](../01-source/P.ewp#L7)
- **Impact:** IAR EWARM/PSC1M3 のビルド環境では現状の宣言・ベクタ設定をそのまま使えない。
- **Recommended Fix:** 対象ツールチェーンの startup/interrupt 機構と PDL の ISR 登録方法に置き換え、警告を有効にしてビルドする。
- **Expected Benefit:** 対象コンパイラでの確実なビルドと割込み動作の検証が可能になる。

### Priority-3 — 型幅・通信フォーマット・タイミングを明示する

- **Issue:** `int` 等の基本型、日付 union overlay、ビットフィールド、固定ループ delay、タイマ定数に依存。
- **Evidence:** [main_uart.c](../01-source/main_uart.c#L45) [main_uart.c](../01-source/main_uart.c#L64) [main_uart.c](../01-source/main_uart.c#L139) [main_uart.c](../01-source/main_uart.c#L199) [main.c](../01-source/main.c#L67)
- **Impact:** ABI/endianness/整数昇格/クロック差で値・通信表現・周期が変わるおそれがある。実際の差異は両ツールチェーンで検証されておらず不明。
- **Recommended Fix:** 適切な固定幅整数型を使い、DATE の encode/decode を明示的な byte 配列で定義する。`judge_condition()` の仕様を確定し、bitfield 依存を避ける。ソフトウェア delay を仕様化した timer/PDL 待ちへ置き換え、ADC/UART/Timer の完了待ちに timeout と異常時処理を設ける。
- **Expected Benefit:** コンパイラ・CPU・クロックに依存した振る舞いを減らし、境界条件と異常系をテスト可能にする。

### 推奨する移植検証順

1. PSC1M3 ボード、ModusToolbox/PDL版、ピン・クロック・周辺仕様を確定。
2. ターゲット最小ビルドと起動/割込みを確認。
3. GPIO、UART、ADC、Timer を個別に移植し、実機で信号/周期/値を測定。
4. 日付プロトコル、型境界、エラー/timeout を単体・結合テスト。
5. RAM/Flash 使用量と負荷を測定。提供されたメモリ容量だけでは収容可否は評価不能。

## 9. Appendix

### 評価上の制約

- 対象範囲は指示書で指定された `main.c`、`main_uart.c`、`main_uart.h`、`8051device.h` と `P.ewp`/`P.eww` の確認に限定。
- `UnitTest` は指示書に従い評価対象外。実行結果、実機ログ、ビルド結果は確認していない。
- PSC1M3 の具体的な PDL/API、基板回路、ピン割当、クロック、割込み優先度、要求仕様、セキュリティ脅威モデルは不明。
- 「未検出」はこの評価範囲のソースに見当たらないという意味であり、製品全体に存在しないことの証明ではない。
- 工数・自動化率・HAL化率は観測データがないため数値化していない。HAL化率は指示書 Rule-007 に従い推定していない。

### 主な参照

- [main.c](../01-source/main.c)
- [main_uart.c](../01-source/main_uart.c)
- [main_uart.h](../01-source/main_uart.h)
- [8051device.h](../01-source/8051device.h)
- [P.eww](../01-source/P.eww)
- [P.ewp](../01-source/P.ewp)
