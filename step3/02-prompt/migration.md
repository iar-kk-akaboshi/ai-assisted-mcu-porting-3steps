<!--
Copyright (c) 2026 Hiroki Akaboshi <hiroki.akaboshi@qt.io>
SPDX-License-Identifier: MIT

Licensed under the MIT License.
See ../01-source/LICENSE for the full license text.

This software is provided "AS IS", without warranty of any kind.
-->

作業指示書


# 移植前プログラム
##  移植前プログラムの概要
もともと、8051で動いていたプロジェクトがあります。その仕様はこのようになっています。
1. 使用ペリフェラル（8051互換MCU）
ADC：フォトトランジスタ（照度センサー）
GPIO (INPUT)：タクトスイッチ
GPIO (OUTPUT)：LED
TIMER：10ms周期タイマー
UART：115200bps（8bit / パリティなし / ストップビット1bit / フロー制御なし）

2. 機能仕様
LED点滅制御
10msタイマーの割り込み（またはカウント）を利用し、500ms周期（※点灯500ms・消灯500ms、または500msごとに反転）でLEDを点滅させる。
照度計測
ADCに照度センサー「NJL7502L」を接続する（電源電圧：3.3V、負荷抵抗：1kΩ、ADC分解能：12bit）。
照度［lx］は以下の計算式で算出する。
照度＝Vadc[mV]x100/(33xR[kΩ])
スイッチ入力・UART送信
スイッチ押下（立ち下がりエッジ：1→0）を検出すると、内部変数 sw_count をインクリメントし、現在のカウンタ値と照度と日付情報（YYYYMMDD)をUARTへ出力する。
チャタリング防止のため、スイッチ押下を検出してUART出力を行った後、一定の遅延時間（デバウンス処理）を設ける。
UART受信・日時設定
文字列 "DATE" を受信すると、後続の4バイトを読み込み、day、month、year を設定する。
データ構造（リトルエンディアン）：day（1バイト）、month（1バイト）、year（2バイト：下位バイト、上位バイトの順）
 → これは変数に記録した値を出力している（初期値は2026年11月01日）

 3. 動作クロック
8051マイコンは内蔵クロックで動作しており、24MHz動作となります。


##  移植前プログラム
   フォルダ../../step1/01-source にEW8051でビルドできる形で用意しています。
	使用しているEW8051は<EW8051_INSTALL_DIR>にあります。


# 移植先
## 移植先マイコンおよび評価ボード
移植先のマイコンはInfineon社のPSC1M3FBLGQ0AT（これ以降、 PSC1M3と呼びます）です。
評価ボードはKIT-PSC1M3-EVKです。

## 使用する環境
コンパイラやリンカはEWARM 9.70.4（<EWARM_INSTALL_DIR>)を使用します。

## 移植先プロジェクト
PSC1M3のベースとなるプロジェクトは作成済みです。../../step3/01-base-project (not included; add the target project)にあります。
EWARMのワークスペースファイルがP.eww、プロジェクトファイルがP.ewpです。
ビルドする場合にはiarbuildを使うことでそのままビルドできる状態です（Debug構成を使ってください）

ビルド方法は以下にて実施できます。
<EWARM_INSTALL_DIR>\common\bin\iarbuild.exe P.ewp -build Debug


## ピン割当て
UART     TX P1.2
UART     RX P1.3
GPIO（OUTPUT） 	 P4.4  → LED点滅
ADC（INPUT）   P2.2   → 照度センサー「NJL7502L」
GPIO（INPUT） 	P2.6   →スイッチ接続（プルアップで接続）

## 移植方針
移植前のプログラムは直接ペリフェラルのレジスタをアクセスしていましたが、PDLドライバを使用してください。
・動作クロックは48MHzにしてください
・タイマ割り込みはSysTickタイマの割り込みを使ってください
・低消費電力などの考慮は不要です
・UARTの出力フォーマットなどは移植前のプログラムと同じ形式とする
・ADCの読み込みなどは移植前のプログラムと同じとする
・デバウンスの移植前のプログラムと同等の時間を確保する




## 成果物
../../step3/01-base-project (not included; add the target project)のプロジェクトを直接変更してください。必要があればファイルなども追加してもOKです。
- 変更したソースコード
- 追加したソースコード
- 修正内容の一覧
- 使用したPDL API一覧
- 残課題一覧

# 仕事の進め方
## お願い事項
いきなりソースコードを変更しないこと。
最初に以下を報告すること。

- ソース構成の分析結果
- 8051依存コード一覧
- 移植方針
- 使用予定PDL API
- 修正対象ファイル一覧

レビュー承認後に実装すること。

## 移植完了条件
- Debug 構成でビルド成功： エラーがゼロ
- LEDが500ms周期でON/OFFを繰り返す
- スイッチ押下時にUART出力
- DATEコマンドで変数値（year/month/day)を更新
- ADC値から照度を計算

## PDL 
PDLドライバの一覧はさきほど作成したので、以下に格納しています。
	../../step2/03-analysis-result/PDL_function_list.md


## 重要
移植前コードの動作を維持することを最優先とする。

独自仕様の追加や設計変更は行わないこと。

不明点がある場合は推測で実装せず、
移植前ソースの解析結果と懸念事項を報告すること。

