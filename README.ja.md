# EQGen

VST3 プラグイン（例: SoundID Reference）の周波数特性を測定し、Equalizer APO 用の GraphicEQ プロファイルを出力するコマンドラインツール。

## 仕組み

1. VST3 プラグインをロード
2. プラグインにインパルス信号を入力
3. インパルス応答を取得（レイテンシー補償込み）
4. FFT 解析で周波数特性を計算
5. Equalizer APO の `GraphicEQ` 形式でプロファイルを出力

## 必要条件

- Windows 10/11
- [Equalizer APO](https://sourceforge.net/projects/equalizerapo/)
- [CMake](https://cmake.org/) 3.22+
- C++17 コンパイラ (MSVC)

## ビルド

```bash
cmake -B build
cmake --build build --config Release
```

## 使い方

```bash
# 基本（デフォルトの SoundID Reference VST3 パスを使用）
EQGen

# GUI を表示してプロファイルを手動選択
EQGen --gui

# VST3 パスと出力ファイルを指定
EQGen --vst "D:\Plugins\SoundID.vst3" --output headphone_eq.txt

# 1/3 オクターブ平滑化を適用
EQGen --smooth 0.333

# フラット応答テスト（プラグインをバイパスして FFT コードを検証）
EQGen --test-flat
```

### オプション

| オプション | デフォルト値 | 説明 |
|-----------|------------|------|
| `--vst <path>` | `C:/Program Files/Common Files/VST3/SoundID Reference VST3 Plugin.vst3` | VST3 プラグインのパス |
| `--output <path>` | `eq_profile.txt` | 出力ファイルパス |
| `--samplerate <hz>` | `48000` | サンプルレート |
| `--blocksize <n>` | `512` | ブロックサイズ |
| `--irlength <n>` | `65536` | インパルス応答の長さ（サンプル数） |
| `--smooth <octaves>` | `0` | 周波数特性の平滑化幅（オクターブ、0 = 無効） |
| `--gui` | オフ | プラグインエディターを表示してプロファイルを手動選択 |
| `--help` | | ヘルプを表示 |
| `--test-flat` | オフ | プラグインなしでインパルスを直接解析（デバッグ用） |

## 出力形式

チャンネルごとの Equalizer APO `GraphicEQ` 形式:

```
Channel: L
Preamp: -2.3 dB
GraphicEQ: 20 -6.30; 21 -6.29; 22 -6.30; ...

Channel: R
Preamp: -2.1 dB
GraphicEQ: 20 -5.62; 21 -5.61; 22 -5.63; ...
```

Equalizer APO の `config.txt` に以下を追加:

```
Include: eq_profile.txt
```

## プロジェクト構成

```
EQGen/
├── Source/
│   ├── Main.cpp                # エントリーポイント & CLI 引数パース
│   ├── PluginHost.h/cpp        # VST3 プラグインのロード & GUI 管理
│   ├── ImpulseResponse.h/cpp   # インパルス応答の取得
│   ├── FrequencyAnalyzer.h/cpp # FFT 解析 & オクターブ平滑化
│   └── EQProfileWriter.h/cpp   # Equalizer APO プロファイル出力
├── profiles/                   # 生成された EQ プロファイル
├── CMakeLists.txt
└── README.md
```

## ライセンス

MIT
