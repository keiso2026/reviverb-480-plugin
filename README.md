# Retro Verb 480 ― デジタルリバーブ

JUCE 8 で作った、往年の高級デジタルリバーブ（Lexicon 480L タイプ）を目指したエフェクトプラグインです。Retro Verb シリーズの1つです。

## このプラグインについて

- **名前**: Retro Verb 480（メーカー名: keiso、プラグインコード: RV48）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **対応チャンネル**: モノラル入力／ステレオ入力対応、出力はステレオ
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## 特徴

看板は残響の立ち上がりを形作る **Shape / Spread** です。帯域制限のないクリーンで広い尾が、膨らんでから濃くなるような残響の輪郭を作れます。

- **Program**: Hall / Room / Plate / Ambience の4種。タンクのチューニングだけが切り替わります
- **モジュレーション**: ノブはありません。内部でランダムにゆっくり変動する微量のモジュレーション（周期的なうねりではない方式）だけが入っています
- Retro Verb 224 のような暗く揺れる「効かせる」リバーブではなく、きれいで均一な「空間を作る」リバーブを目指しています

## 商標について

本プラグインは、クラシックな Lexicon 480L デジタルリバーブに着想を得た**独自の作品**です。Lexicon（Harman）と提携・公認の関係はなく、Lexicon の製品でもありません。製品名・画面には「Lexicon」「480L」を使わず、「480L タイプ」などの表現は音の傾向を説明するための記述的な表現です。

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
| Preset | 下表の5種 | Init | 選んだときにだけ Program を含む各パラメーターへ反映されます |

## プリセット（Preset）

| Preset | 変更される値 | 想定 |
|---|---|---|
| Init | Program=Hall、全パラメーターを初期値にリセット |  |
| Vocal Hall | Program=Hall / Decay 3.2 秒 / Shape 50 % | ボーカル用のホール |
| Studio Room | Program=Room / Decay 1.2 秒 | 狭めの録音室 |
| Bright Plate | Program=Plate / Decay 2.5 秒 / Damping 16 kHz | 明るいプレート |
| Ambience | Program=Ambience / Decay 0.6 秒 | 部屋の空気だけ足す |

- Preset を選んだ後は各ノブは自由に動かせます。別の Preset に切り替えたときにだけ値が再設定されます。
- プロジェクトを読み込んだときに、保存されていたノブ位置がプリセットで上書きされることはありません。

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
2. ページ下部の **Artifacts** から `RetroVerb480-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `Retro Verb 480.vst3`
   - `Retro Verb 480.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `Retro Verb 480.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `Retro Verb 480.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

ターミナルで次の2行を実行してください。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Retro Verb 480.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Retro Verb 480.component"
```

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **Retro Verb 480**（keiso 製）が表示されれば成功です
3. Program の切り替え、Decay／Shape／Spread の効き、ON/OFF でプチノイズが出ないかを確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── LICENSE                   AGPL-3.0 全文
├── SPEC.md                   確定仕様書 v1.0
├── Source/
│   ├── Verb480Reverb.h         リバーブ本体（DSP：Shape/Spread＋ランダムモジュレーション）
│   ├── PluginProcessor.h/.cpp  パラメーター／プリセット／入出力処理
│   └── PluginEditor.h/.cpp     画面（ロータリー9個＋Program/Presetコンボ＋ON/OFF＋バージョン表示）
├── Test/
│   └── TestMain.cpp            DSPサニティテスト（任意ビルド、製品には含まれません）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.0.0（2026-12-03）初版
