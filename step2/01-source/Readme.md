#  概要

今回使用したベースプロジェクトは、Infineon社のModusToolboxを使用して生成したものです。
本リポジトリではベースプロジェクトを再配布していないため、必要な場合は以下の手順に従って作成してください。

# 使用ツール

本資料作成時には、ModusTool 3.9を使用しました。
https://softwaretools.infineon.com/tools/com.ifx.tb.tool.modustoolbox から入手ください



# ベースプロジェクト作成手順
Modus Toolbox Dashboardを起動します。

以下の図のように1.Target IDEにIAR Embedded Workbench を選択し、2.Launch Project Creatorを起動します。
するとボード選択画面になるので、[PSOC Control BSPs]-[KIT_PSC1M3_EVK]を選択し、Nextをクリックします。
 ![Project Creatorを起動](./images/picture01.png)


次に使用する評価ボードを選択します。
PSOC Control BSPsのKIT_PSC1M3_EVKを選択し、Nextをクリックします。
 ![評価ボードの選択](./images/picture02.png) 


次にベースとなるプロジェクトを選択します。
Getting StartedのEmpty PSOC C1 Appを選択し、Createをクリックします。
 ![ベースプロジェクト選択](./images/picture03.png) 

これでベースとなるプロジェクトを作成することができます。


