#pragma once
#include <JuceHeader.h>

//==============================================================================
// VST3 プラグインにインパルスを入力し、インパルス応答を取得する
//==============================================================================
class ImpulseResponse
{
public:
    // plugin  : 準備済みの AudioPluginInstance
    // irLength: 取得するサンプル数（2の累乗推奨: 65536 など）
    // blockSize: processBlock のブロックサイズ
    //
    // 返値: レイテンシー込みで取得したインパルス応答バッファ
    static juce::AudioBuffer<float> capture(juce::AudioPluginInstance& plugin,
                                            int irLength,
                                            int blockSize);
};
