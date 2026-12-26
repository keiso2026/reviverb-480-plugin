# ReviVerb 480 ― デジタルリバーブ

JUCE 8 で作った、往年の高級デジタルリバーブを目指したエフェクトプラグインです。ReviVerb シリーズの1つです（シリーズ名は旧称「Retro Verb」から改名しました。経緯は修正履歴をご覧ください）。

## このプラグインについて

- **名前**: ReviVerb 480（メーカー名: keiso、プラグインコード: RV48）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **対応チャンネル**: モノラル入力／ステレオ入力対応、出力はステレオ
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## 特徴

看板は残響の立ち上がりを形作る **Shape / Spread** です。帯域制限のないクリーンで広い尾が、膨らんでから濃くなるような残響の輪郭を作れます。

- **Program**: Hall / Room / Plate / Ambience の4種。タンクのチューニングだけが切り替わります
- **モジュレーション**: ノブはありません。内部でランダムにゆっくり変動する微量のモジュレーション（周期的なうねりではない方式）だけが入っています
- **画面**: 暗いパネルに緑のLCD風表示を組み合わせた、往年のハードウェアリバーブのリモコンの雰囲気を取り入れたデザインです（操作はノブ方式で、配置はオリジナルです）
- ReviVerb 224 のような暗く揺れる「効かせる」リバーブではなく、きれいで均一な「空間を作る」リバーブを目指しています

## 商標について

本プラグインは、往年の高級デジタルリバーブに着想を得た**独自の作品**です。実機のメーカーと提携・公認の関係はなく、そのメーカーの製品でもありません。製品名・画面・この文書には、実機のメーカー名や製品名を使っていません。

## パラメーター

全パラメーターとも DAW からオートメーションできます。

| パラメーター | 範囲 | 初期値 | 説明 |
|---|---|---|---|
| Program | Hall / Room / Plate / Ambience | Hall | タンクのチューニングが切り替わります |
| Decay | 0.3〜20.0 秒（対数） | 2.8 秒 | メインコントロール。画面に秒数を数値表示 |
| Shape | 0〜100 % | 50 % | 残響の立ち上がりの輪郭。低いと最初から濃く、高いと膨らんでから濃くなります |
| Spread | 0〜100 % | 50 % | 立ち上がりが最大密度に達する速さ（100%で約50ms、0%で約1秒） |
| Pre-Delay | 0〜250 ms | 20 ms | リバーブが始まるまでの遅れ |
| Bass Decay | 0.25〜2.0 倍 | 1.0 倍 | 低域だけの残響時間の倍率 |
| Damping | 1〜20 kHz | 8 kHz | 尾の高域の減衰の速さ |
| Diffusion | 0〜100 % | 80 % | 尾の密度・滑らかさ |
| Mix | 0〜100 % | 100 % | ドライ／ウェットのバランス。センドで使う前提の初期値です。インサートで使うときは下げてください |
| Output | -24〜+12 dB | 0 dB | 最終音量 |
| ON/OFF | ON / OFF | ON | 切り替えは約40msのクロスフェードで、バイパス中もリバーブ回路は回り続けます |
| Preset | 下表の15種 | Init | 選んだときにだけ Program を含む各パラメーターへ反映されます |

## プリセット（Preset）

| Preset | 変更される値 | 想定 |
|---|---|---|
| Init | Program=Hall、全パラメーターを初期値にリセット |  |
| Vocal Hall | Program=Hall / Decay 3.2 秒 / Shape 50 % | ボーカル用のホール |
| Studio Room | Program=Room / Decay 1.2 秒 | 狭めの録音室 |
| Bright Plate | Program=Plate / Decay 2.5 秒 / Damping 16 kHz | 明るいプレート |
| Ambience | Program=Ambience / Decay 0.6 秒 | 部屋の空気だけ足す |
| Vocal Plate | Program=Plate / Decay 2.4 秒 / Shape 35 % / Spread 45 % / Pre-Delay 30 ms / Bass Decay 0.85 倍 / Damping 12 kHz / Diffusion 75 % | ボーカル用のプレート |
| Snare Plate | Program=Plate / Decay 1.3 秒 / Shape 20 % / Spread 30 % / Pre-Delay 10 ms / Bass Decay 0.7 倍 / Damping 16 kHz / Diffusion 70 % | 短く明るいスネア用プレート |
| Fat Plate | Program=Plate / Decay 3.2 秒 / Shape 45 % / Spread 55 % / Pre-Delay 20 ms / Bass Decay 1.35 倍 / Damping 6.5 kHz / Diffusion 85 % | 太く暗めのプレート |
| Large Church | Program=Hall / Decay 7.0 秒 / Shape 70 % / Spread 75 % / Pre-Delay 40 ms / Bass Decay 1.5 倍 / Damping 5.5 kHz / Diffusion 90 % | 教会のような大きな空間 |
| Jazz Hall | Program=Hall / Decay 3.6 秒 / Shape 55 % / Spread 55 % / Pre-Delay 25 ms / Bass Decay 1.1 倍 / Damping 6 kHz / Diffusion 85 % | 温かめの中ホール |
| Music Club | Program=Room / Decay 1.7 秒 / Shape 30 % / Spread 40 % / Pre-Delay 15 ms / Bass Decay 1.0 倍 / Damping 7 kHz / Diffusion 75 % | ライブハウスの近さ |
| Wood Room | Program=Room / Decay 1.0 秒 / Shape 25 % / Spread 35 % / Pre-Delay 10 ms / Bass Decay 1.15 倍 / Damping 4.5 kHz / Diffusion 70 % | 木の部屋の柔らかさ |
| Small & Bright | Program=Room / Decay 0.85 秒 / Shape 20 % / Spread 30 % / Pre-Delay 5 ms / Bass Decay 0.75 倍 / Damping 17 kHz / Diffusion 65 % | 小さく明るい部屋 |
| Large Ambience | Program=Ambience / Decay 1.8 秒 / Shape 40 % / Spread 50 % / Pre-Delay 15 ms / Bass Decay 1.0 倍 / Damping 9 kHz / Diffusion 85 % | 空気感を足す大きめのアンビエンス |
| Parking Hall | Program=Hall / Decay 4.8 秒 / Shape 60 % / Spread 65 % / Pre-Delay 20 ms / Bass Decay 1.2 倍 / Damping 8 kHz / Diffusion 55 % | 硬く反射の立つコンクリート空間 |

- v1.1.0 で追加した10種の名前と用途は、実機のプログラム一覧（公開マニュアルの Halls／Rooms／Plates／Ambience バンクと Rich Plates の Vocal Plate）を参考にしていますが、パラメーター値は本プラグインのパラメーター体系に合わせて作ったオリジナルです（実機のプログラム別パラメーター値は公開されていません）。
- 新しい10種は Program／Decay／Shape／Spread／Pre-Delay／Bass Decay／Damping／Diffusion を設定します。Mix と Output はプリセットでは変更しません。

- Preset を選んだ後は各ノブは自由に動かせます。別の Preset に切り替えたときにだけ値が再設定されます。
- プロジェクトを読み込んだときに、保存されていたノブ位置がプリセットで上書きされることはありません。

## ユーザープリセット（v1.1.0〜）

自分で作った設定を名前を付けて保存できます。

- Preset メニューの下の方に **「User: ○○」** として表示されます（ファクトリープリセットとは区別して表示されます）。選ぶ操作はファクトリープリセットと同じです
- 保存：Preset メニューの **「Save Current as User Preset...」** から名前を入力します。同名がある場合は上書き確認が出ます
- 削除：Preset メニューの **「Delete User Preset...」** から選んで削除します（確認が出ます）
- 保存先はユーザーフォルダ内の `keiso/ReviVerb 480/User Presets/`（JSONファイル）で、DAWを閉じても残ります

## A/B 比較（v1.1.0〜／A→Bコピーは v1.2.0〜）

設定を編集中に、2つの設定を聴き比べるための機能です。Preset 表示の右にある **A / B ボタン**で切り替えます（選択中の方が光ります）。

- 編集中の設定は、今いる側のスロットに**自動で保持**されます。Bに切り替えると最初はAと同じ設定から始まるので、そこから変えて聴き比べられます
- Aに戻すと、Aで編集していた設定がそのまま再現されます
- AとBの間にある **「>」ボタン**を押すと、Aの内容をBへコピーできます（ツールチップ／アクセシブル名は「Copy A to B」）。Aが選択中の場合は、コピー前に今のライブ設定がAへ取り込まれます。まだAを使っていない場合も、今の設定でAを初期化してからBへコピーします
- コピーしても選択中のスロットは切り替わらず、今鳴っている設定も変わりません
- A/B の中身は DAW のプロジェクト保存にも一緒に残ります（プロジェクトを開き直しても比較が続きます）

## ライセンス（Licence）

Copyright (C) 2026 keiso

本プロジェクトは **GNU Affero General Public License v3.0（AGPL-3.0）** の下で公開されています。全文はリポジトリ直下の `LICENSE` ファイルをご覧ください。

- 本プロジェクトは JUCE 8 を使用しており、その利用形態は JUCE の AGPLv3 オープンソースライセンスです。
- 本プラグインに対応するソースコード（Corresponding Source）は、このリポジトリそのものです。

## ビルドの仕組み

このプロジェクトを GitHub に置くと、`.github/workflows/build-mac.yml` により GitHub の Mac（macos-15-intel ランナー、ユニバーサルバイナリ）が自動でビルドします。JUCE 本体はビルド時に自動でダウンロードされます。ワークフローには、ビルド後に `vtool` で最低 macOS バージョン（minos）を Intel／Apple Silicon 別に確認し、読めなかった場合（空欄・解析不能）も含めて上限（Intel 10.13／Apple Silicon 11.0）を超えたら失敗させるステップが含まれています。

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」
- 緑色のチェックマークが付けば成功です

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `ReviVerb480-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `ReviVerb 480.vst3`
   - `ReviVerb 480.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `ReviVerb 480.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `ReviVerb 480.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

ターミナルで次の2行を実行してください。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ReviVerb 480.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ReviVerb 480.component"
```


#### 毎回コマンドを入力しなくて済む方法（Automator のフォルダアクション）

一度設定しておくと、プラグインをコピー先フォルダへ入れた時点で隔離属性が自動で外れるので、上のコマンドを毎回入力しなくて済みます。

1. Automator を起動し、新規書類で「フォルダアクション」を選びます
2. 画面上部で、対象フォルダに `~/Library/Audio/Plug-Ins/VST3` を指定します
3. 左側のライブラリから「シェルスクリプトを実行」を右側へドラッグします
4. シェルは `/bin/bash`、**入力の引き渡し方法は「引数として」に変更**します（「stdinへ」のままだとファイル名が渡らず、動きません）
5. スクリプト欄に次を貼り付けます

```sh
for f in "$@"
do
    case "$f" in
        *.vst3|*.component)
            xattr -dr com.apple.quarantine "$f"
            ;;
    esac
done
```

6. 名前を付けて保存します（例：`VST3検疫解除`）
7. AU（`.component`）も使う場合は、対象フォルダを `~/Library/Audio/Plug-Ins/Components` にした同じフォルダアクションをもう1つ作ります

注意：このフォルダへ入れた `.vst3` / `.component` は、出所を問わず自動で隔離属性が外れます。自分でビルドしたものや、信頼できる入手先のものだけを入れてください。DAW で認識されないときは、上のコマンドを手動で実行してください。

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **ReviVerb 480**（keiso 製）が表示されれば成功です
3. Program の切り替え、Decay／Shape／Spread の効き、ON/OFF でプチノイズが出ないか、ノブをいじった後に表示中のプリセットを選び直して値が戻るかを確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── LICENSE                   AGPL-3.0 全文
├── SPEC.md                   確定仕様書 v1.0
├── Source/
│   ├── Verb480Reverb.h         リバーブ本体（DSP：Shape/Spread＋ランダムモジュレーション）
│   ├── ParameterSnapshot.h     ユーザープリセット／A/B比較のスナップショット処理
│   ├── PluginProcessor.h/.cpp  パラメーター／プリセット／入出力処理
│   └── PluginEditor.h/.cpp     画面（ロータリー9個＋Program/Preset LCD表示＋ON/OFF＋A/B＋バージョン表示）
├── Test/
│   └── TestMain.cpp            DSP＋エディタシーケンスのテスト（任意ビルド、製品には含まれません）
├── Tools/
│   └── CaptureMain.cpp         UIキャプチャ生成（任意ビルド、製品には含まれません）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.3.0（2026-12-26）画面デザイン刷新＋プリセット再選択修正 ― ソースのみ・未ビルド（Macビルドは別途指示待ち）

- 画面を刷新しました（720 x 420）。暗いチャコールパネル＋四隅のネジ、緑のLCD風表示（Program／Preset と上段ノブの値）、大文字・字間広めのラベル、赤LED（選択中のA/BとON）で、往年のハードウェアリバーブのリモコンの雰囲気を取り入れつつ、操作はノブのままで配置はオリジナルです
- Program／Preset の選択は、LCD表示をクリックしてメニューから選ぶ方式に変えました。表示中のプリセットを選び直すと、そのプリセットの値に戻るようになりました（従来は選び直しても何も起きませんでした）
- 成果物（Artifacts）の名前を `RetroVerb480-macOS` から `ReviVerb480-macOS` に変えました（中身のプラグインファイル名は変わりません）
- 公開テキスト内の実機のメーカー名・製品名の表記を、一般的な表現に置き換えました
- 音・パラメーター・保存形式は変わっていません。旧プロジェクトはそのまま開けます
- この版はまだ GitHub へ上げておらず、Mac ビルドもしていません（DAW 確認もこれからです）

### v1.2.1（2026-12-07）A→Bコピーボタンの表示修正

- A→Bコピーボタンの文字「→」（U+2192）が DAW 上で「...」と表示されてしまう問題を修正しました（v1.2.0 を Studio One で確認して判明）。ボタンの文字を **「>」** に変更し、幅も 22 → 28 px に広げました
- セレクタ行の合計は 638（上限648）で、ウィンドウサイズは 680 x 380 のままです。音や機能は v1.2.0 から変わりません
- 2026-12-07 に Mac ビルド済みで、DAW 上で「>」表示と右下の v1.2.1 表示を確認済みです

### v1.2.0（2026-12-03）A→Bコピーボタン

- A/Bボタンの間に、Aの内容をBへコピーする **→ ボタン**を追加しました。Aが選択中の場合は今のライブ設定をAへ取り込んでからコピーし、Aが未初期化の場合も今の設定で初期化してからコピーします
- コピーでは選択中のスロットも現在の音も変わりません。コピーされたBは、従来通り DAW のプロジェクト保存にも残ります
- ボタン追加に合わせて Preset コンボを 168 → 144 に狭め、セレクタ行の合計は 632（上限648）です。ウィンドウサイズは 680 x 380 のままです
- 2026-12-07 に Mac ビルド済みです（ReviVerb 480 として GitHub に公開）

### 改名（2026-12-03）「Retro Verb 480」→「ReviVerb 480」― ソースのみ・未ビルド

- シリーズ名「Retro Verb」が実在する他社製品の名前と紛らわしいため、シリーズ全体を「ReviVerb」に改名しました。本プラグインも「ReviVerb 480」になります
- 変わるのは表示名だけです：プラグイン名・画面タイトル・成果物名（`ReviVerb 480.vst3`／`ReviVerb 480.component`）・ユーザープリセットの保存先フォルダ（`keiso/ReviVerb 480/User Presets/`）
- プラグインコード（RV48）・メーカーコード（Keis）・バンドルIDは変えていないので、DAW からは従来と同じプラグインとして認識されます。音やパラメーターも変わりません
- バージョンは 1.1.0 のままです。この改名はまだビルドしていません（GitHub には旧名「Retro Verb 480」の v1.1.0 ビルドが載っています）。次回ビルドから新名で出ます

### v1.1.0（2026-12-03）プリセット追加＋ユーザープリセット／A/B比較 ― ソースのみ・未ビルド（ビルドは指示待ち）

- プリセットを5種から15種に増やしました（Vocal Plate／Snare Plate／Fat Plate／Large Church／Jazz Hall／Music Club／Wood Room／Small & Bright／Large Ambience／Parking Hall を追加。うち Vocal Plate はボーカル用のプレート設定）
- ユーザープリセット保存機能を追加しました（Preset メニュー内に「User: ○○」と区別して表示、保存／削除つき）
- A/B比較機能を追加しました（編集中の設定をA/B両スロットに自動保持しボタン1つで切替、DAWプロジェクト保存にも残ります）
- リバーブ共通修正を入れました（Pre-Delay は時間を滑らかに動かす方式をやめて旧新2タップの90msクロスフェードに変更、他のパラメーターのスムージングを120msへ延長、Program 切替に50ms＋50msのウェットフェードを追加）
- この版はまだ GitHub へ上げておらず、Mac ビルドもしていません

### v1.0.0（2026-12-03）初版
