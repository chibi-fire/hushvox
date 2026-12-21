# 音作りの試作（フェーズ2）

C++ に移す前に、Python でささやき化の方式と各パラメータの初期値を決めるための場所です。

## 準備

```powershell
py -3.12 -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
```

## 試験素材

`samples/` に WAV を置きます。**このフォルダは Git に入りません**（歌声合成ソフトの利用規約への配慮と容量のため）。PC 間では USB メモリなどで受け渡します。

用意する素材（詳細は Drive の `claude/projects/hushvox/requirements.md` 13章）：

| ファイル名の例 | 内容 |
|---|---|
| `cevio_<声>_default.wav` | CeVIO、息成分デフォルト |
| `cevio_<声>_breath.wav` | CeVIO、息成分を高めた版（同じフレーズ） |
| `voisona_<声>_default.wav` | VoiSona、息成分デフォルト |
| `voisona_<声>_breath.wav` | VoiSona、息成分を高めた版（同じフレーズ） |

フレーズは 10〜20 秒程度で、高い音・低い音、伸ばす母音、サ行・シャ行、破裂音（パ・タ・カ行）、無音の区間を含めます。

## 比べる方式

| 方式 | 内容 |
|---|---|
| STFT 包絡方式（第一候補） | FFT で振幅スペクトルを出し、ケプストラム平滑化で包絡だけを取り出して、ノイズのスペクトルに掛ける |
| LPC 方式 | 線形予測で声道フィルターを推定し、残差（声帯の音）をノイズに差し替える |
