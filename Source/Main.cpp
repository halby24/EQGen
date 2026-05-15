#include <JuceHeader.h>
#include "PluginHost.h"
#include "ImpulseResponse.h"
#include "FrequencyAnalyzer.h"
#include "EQProfileWriter.h"
#include <iostream>
#include <string>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

//==============================================================================
// コマンドライン引数のパース
//==============================================================================
struct AppOptions
{
    juce::String vstPath   = "C:/Program Files/Common Files/VST3/SoundID Reference VST3 Plugin.vst3";
    juce::String outputPath = "eq_profile.txt";
    double sampleRate       = 48000.0;
    int    blockSize        = 512;
    int    irLength         = 65536;   // 2^16 ≈ 1.37 秒 @ 48kHz
    double smoothingOctaves = 0.0;
    bool   showGui          = false;
    bool   showHelp         = false;
    bool   testFlat         = false;  // プラグインなしでインパルスをそのまま解析
};

static void printHelp(const char* progName)
{
    std::cout
        << "Usage: " << progName << " [options]\n\n"
        << "Options:\n"
        << "  --vst <path>        SoundID Reference VST3 パス\n"
        << "                      (デフォルト: C:/Program Files/Common Files/VST3/SoundID Reference VST3 Plugin.vst3)\n"
        << "  --output <path>     出力ファイルパス (デフォルト: eq_profile.txt)\n"
        << "  --samplerate <hz>   サンプルレート (デフォルト: 48000)\n"
        << "  --blocksize <n>     ブロックサイズ (デフォルト: 512)\n"
        << "  --irlength <n>      インパルス応答の長さ[サンプル] (デフォルト: 65536)\n"
        << "  --smooth <octaves>  周波数応答の平滑化幅[オクターブ] (デフォルト: 0 = 平滑化なし)\n"
        << "  --gui               プラグインエディターを表示してプロファイルを選択できるようにする\n"
        << "  --help              このヘルプを表示\n\n"
        << "例:\n"
        << "  " << progName << " --gui --output headphone_eq.txt\n"
        << "  " << progName << " --vst \"D:/Plugins/SoundID.vst3\" --smooth 0.333\n\n";
}

static AppOptions parseArgs(int argc, char* argv[])
{
    AppOptions opts;
    for (int i = 1; i < argc; ++i)
    {
        juce::String arg(argv[i]);

        auto next = [&]() -> juce::String {
            if (i + 1 < argc) return juce::String(argv[++i]);
            return {};
        };

        if      (arg == "--vst")        opts.vstPath         = next();
        else if (arg == "--output")     opts.outputPath      = next();
        else if (arg == "--samplerate") opts.sampleRate      = next().getDoubleValue();
        else if (arg == "--blocksize")  opts.blockSize       = next().getIntValue();
        else if (arg == "--irlength")   opts.irLength        = next().getIntValue();
        else if (arg == "--smooth")     opts.smoothingOctaves = next().getDoubleValue();
        else if (arg == "--gui")        opts.showGui         = true;
        else if (arg == "--help" || arg == "-h" || arg == "/?")
                                        opts.showHelp        = true;
        else if (arg == "--test-flat")  opts.testFlat        = true;
        else
        {
            std::cerr << "Unknown option: " << arg << "\n\n";
            printHelp(argv[0]);
            std::exit(1);
        }
    }
    return opts;
}

//==============================================================================
// エントリーポイント
//==============================================================================
int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // JUCE GUI 初期化（プラグインエディター表示に必要）
    juce::ScopedJuceInitialiser_GUI juceInit;

    const AppOptions opts = parseArgs(argc, argv);

    if (opts.showHelp)
    {
        printHelp(argv[0]);
        return 0;
    }

    std::cout << "=== EQGen - SoundID Reference → Equalizer APO ===\n\n";

    // --test-flat: プラグインなしでインパルスを直接 FFT にかける
    // これがフラットになれば FFT コードは正常、ならなければ FFT コードのバグ
    if (opts.testFlat)
    {
        std::cout << "[TEST] フラット応答テスト (プラグインなし)\n";
        std::cout << "[INFO] SR    : " << opts.sampleRate << " Hz\n";
        std::cout << "[INFO] IR 長 : " << opts.irLength   << " samples\n\n";

        juce::AudioBuffer<float> impulse(2, opts.irLength);
        impulse.clear();
        impulse.setSample(0, 0, 1.0f);
        impulse.setSample(1, 0, 1.0f);

        auto freqResponse = FrequencyAnalyzer::analyze(impulse, opts.sampleRate, 0, 1000, 0.0);

        if (!EQProfileWriter::writeGraphicEQ(freqResponse, opts.outputPath, false))
        {
            std::cerr << "[ERROR] 書き出し失敗: " << opts.outputPath << "\n";
            return 1;
        }

        double minGain =  1e9, maxGain = -1e9;
        for (const auto& pt : freqResponse)
        {
            minGain = std::min(minGain, pt.gainDb);
            maxGain = std::max(maxGain, pt.gainDb);
        }

        std::cout << "  出力: " << opts.outputPath << "\n";
        std::cout << "  ゲイン範囲: " << juce::String(minGain, 2)
                  << " ~ " << juce::String(maxGain, 2) << " dB\n";
        std::cout << "  ※ 理想値: 全帯域 0 dB\n";
        return 0;
    }

    std::cout << "[INFO] VST3  : " << opts.vstPath    << "\n";
    std::cout << "[INFO] 出力  : " << opts.outputPath << "\n";
    std::cout << "[INFO] SR    : " << opts.sampleRate << " Hz\n";
    std::cout << "[INFO] IR 長 : " << opts.irLength   << " samples\n\n";

    // 1. プラグインをロード
    PluginHost host;
    juce::String errorMsg;

    std::cout << "[STEP 1/4] プラグインをロード中..." << std::flush;

    if (!host.loadPlugin(opts.vstPath, opts.sampleRate, opts.blockSize, errorMsg))
    {
        std::cerr << "\n[ERROR] プラグインのロードに失敗しました:\n  " << errorMsg << "\n";
        return 1;
    }
    std::cout << " OK\n";
    std::cout << "  プラグイン: " << host.getPlugin()->getName() << "\n";
    std::cout << "  レイテンシー: " << host.getPlugin()->getLatencySamples() << " samples\n\n";

    // 2. 必要なら GUI を表示してプロファイルを選択させる
    if (opts.showGui)
    {
        std::cout << "[STEP 2/4] プラグインエディターを表示中...\n";
        host.showEditorAndWait();
    }
    else
    {
        std::cout << "[STEP 2/4] GUI なし（--gui オプションでプロファイルを手動選択できます）\n";
    }

    // 3. インパルス応答を取得
    std::cout << "\n[STEP 3/4] インパルス応答を取得中..." << std::flush;
    auto ir = ImpulseResponse::capture(*host.getPlugin(), opts.irLength, opts.blockSize);
    std::cout << " OK (" << ir.getNumSamples() << " samples)\n";

    // 4. 周波数解析 → EQ プロファイル書き出し
    std::cout << "\n[STEP 4/4] 周波数解析中..." << std::flush;
    auto leftResponse = FrequencyAnalyzer::analyze(ir, opts.sampleRate,
                                                   0,
                                                   1000,
                                                   opts.smoothingOctaves);
    auto rightResponse = FrequencyAnalyzer::analyze(ir, opts.sampleRate,
                                                    1,
                                                    1000,
                                                    opts.smoothingOctaves);
    std::cout << " OK (L/R 各 " << leftResponse.size() << " ポイント)\n";

    std::cout << "  書き出し中: " << opts.outputPath << "..." << std::flush;
    if (!EQProfileWriter::writeGraphicEQ({
            { "L", leftResponse },
            { "R", rightResponse }
        }, opts.outputPath))
    {
        std::cerr << "\n[ERROR] ファイルの書き出しに失敗しました: " << opts.outputPath << "\n";
        return 1;
    }
    std::cout << " OK\n\n";

    // 5. 完了レポート
    double minGain =  1e9, maxGain = -1e9;
    auto updateRange = [&](const std::vector<FreqPoint>& response)
    {
        for (const auto& pt : response)
        {
            minGain = std::min(minGain, pt.gainDb);
            maxGain = std::max(maxGain, pt.gainDb);
        }
    };
    updateRange(leftResponse);
    updateRange(rightResponse);
    std::cout << "=== 完了 ===\n";
    std::cout << "  ゲイン範囲  : " << juce::String(minGain, 1) << " 〜 "
              << juce::String(maxGain, 1) << " dB\n";
    std::cout << "  出力ファイル: " << opts.outputPath << "\n\n";
    std::cout << "Equalizer APO の config.txt に以下を追加してください:\n";
    std::cout << "  Include: " << opts.outputPath << "\n";

    return 0;
}
