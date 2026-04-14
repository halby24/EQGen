#pragma once
#include <JuceHeader.h>
#include <vector>

//==============================================================================
// 周波数 [Hz] と dB ゲインのペア
//==============================================================================
struct FreqPoint
{
    double freqHz;
    double gainDb;
};

//==============================================================================
// インパルス応答を FFT にかけて周波数応答（dB）を取得する
//==============================================================================
class FrequencyAnalyzer
{
public:
    // ir         : ImpulseResponse::capture() の出力
    // sampleRate : プラグインのサンプルレート
    // channel    : 解析するチャンネル番号
    // numPoints  : 出力する周波数ポイント数（対数等間隔, 20〜20000 Hz）
    // smoothingOctaves: 平滑化幅（オクターブ単位。0 なら平滑化なし）
    //
    // 返値: FreqPoint の配列
    static std::vector<FreqPoint> analyze(const juce::AudioBuffer<float>& ir,
                                          double sampleRate,
                                          int    channel           = 0,
                                          int    numPoints         = 1000,
                                          double smoothingOctaves  = 0.0);
};
