#pragma once
#include <JuceHeader.h>
#include "FrequencyAnalyzer.h"
#include <vector>

//==============================================================================
// Equalizer APO 形式の EQ プロファイルを書き出す
//==============================================================================
class EQProfileWriter
{
public:
    struct ChannelProfile
    {
        juce::String channelName;
        std::vector<FreqPoint> freqResponse;
    };

    // GraphicEQ 形式で書き出す
    //   Preamp 行: 適用後の最大ゲインが -0.1 dB になるよう補正
    //   GraphicEQ 行: 各周波数ポイントのゲイン（dB）
    //
    // freqResponse : FrequencyAnalyzer::analyze() の出力
    // outputPath   : 書き出すファイルパス（例: "eq_profile.txt"）
    // dcNormalize  : true なら最低周波数ポイントを 0 dB に正規化する
    static bool writeGraphicEQ(const std::vector<FreqPoint>& freqResponse,
                                const juce::String&           outputPath,
                                bool                          dcNormalize = false);

    static bool writeGraphicEQ(const std::vector<ChannelProfile>& channelProfiles,
                                const juce::String&               outputPath,
                                bool                              dcNormalize = false);
};
