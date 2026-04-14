#include "ImpulseResponse.h"

juce::AudioBuffer<float> ImpulseResponse::capture(juce::AudioPluginInstance& plugin,
                                                   int irLength,
                                                   int blockSize)
{
    const int numChannels = 2;
    juce::MidiBuffer emptyMidi;

    // --- ウォームアップ: プラグインの内部状態を安定させる ---
    // 一部のプラグインは最初の数ブロックで初期化処理を行う
    {
        juce::AudioBuffer<float> warmup(numChannels, blockSize);
        const int warmupBlocks = 256; // 約 (256 * 512) / 48000 ≈ 2.7 秒分
        for (int b = 0; b < warmupBlocks; ++b)
        {
            warmup.clear();
            plugin.processBlock(warmup, emptyMidi);
        }
    }

    // --- プラグインのレイテンシーを考慮した取得長を計算 ---
    const int latency      = plugin.getLatencySamples();
    const int captureTotal = irLength + latency;

    juce::AudioBuffer<float> rawOutput(numChannels, captureTotal);
    rawOutput.clear();

    int outputPos    = 0;
    bool impulseSent = false;

    juce::AudioBuffer<float> block(numChannels, blockSize);

    while (outputPos < captureTotal)
    {
        block.clear();

        // 最初のブロックの先頭にインパルス（振幅 1.0）を送る
        if (!impulseSent)
        {
            block.setSample(0, 0, 1.0f);
            block.setSample(1, 0, 1.0f);
            impulseSent = true;
        }

        juce::MidiBuffer midi;
        plugin.processBlock(block, midi);

        // 取得先にコピー
        const int remaining    = captureTotal - outputPos;
        const int samplesToCopy = std::min(blockSize, remaining);

        for (int ch = 0; ch < numChannels; ++ch)
            rawOutput.copyFrom(ch, outputPos, block, ch, 0, samplesToCopy);

        outputPos += samplesToCopy;
    }

    // レイテンシー補償のために先頭を切り落とすと、線形位相 FIR のプリリンギングを
    // 失って周波数特性が崩れる。測定した波形をそのまま返して FFT にかける。
    return rawOutput;
}
