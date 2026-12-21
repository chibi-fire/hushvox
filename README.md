# HushVox

歌声合成ソフト（CeVIO・VoiSona など）の歌声を、ささやき声やハスキー声に変える VST3 エフェクトプラグインです。Windows 64bit／Studio One での利用を想定しています。

> **開発中です。** 現在はフェーズ0（環境構築）で、音は素通しされます。

## 仕組み

声は「声帯の音（音源）」と「喉や口の形（声道のフィルター）」の組み合わせでできています。ささやき声は、声帯が振動せず、音源が息のノイズに置き換わった声です。

HushVox は入力から声道の形だけを取り出し、声帯の音の代わりにノイズで鳴らし直します。元の声との混ぜ具合を変えることで、ブレシー → ハスキー → ささやきを連続的に作れます。EQ だけでは倍音（音程感）が残るため、この方法をとっています。

## ビルド方法

必要なもの：Visual Studio 2022 以降（C++ によるデスクトップ開発）、CMake 3.22 以降、Git

```powershell
git clone --recurse-submodules https://github.com/chibi-fire/hushvox.git
cd hushvox
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

できあがった `build\HushVox_artefacts\Release\VST3\HushVox.vst3` を `C:\Program Files\Common Files\VST3\` にコピーし、Studio One でプラグインを再スキャンしてください。

## フォルダ構成

| 場所 | 中身 |
|---|---|
| `Source/` | プラグイン本体（C++ / JUCE 9） |
| `JUCE/` | JUCE（Git サブモジュールで版を固定） |
| `prototype/` | 音作りの試作（Python）。試験素材の音源はリポジトリに含めません |
| `.github/workflows/` | 自動ビルドと pluginval による検証 |

## セキュリティ方針

- ネットワーク通信をしません（テレメトリー・自動更新・ライセンス認証なし）
- 外部ファイルを読み込みません
- プロジェクトから設定を読み込むときは、すべての値を検証し、不正な値は初期値に戻します
- push のたびに pluginval（プラグイン検証ツール）を最も厳しいレベルで実行します
- コード署名はしていません

## ライセンス

GNU Affero General Public License v3.0（AGPLv3）。JUCE 9 を AGPLv3 のもとで利用しています。JUCE に同梱の VST3 SDK は MIT ライセンスです。

「VST」は Steinberg Media Technologies GmbH の商標です。
