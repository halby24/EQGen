#include "FrequencyAnalyzer.h"
#include <cmath>
#include <algorithm>

namespace
{
    // 最大の 2 の累乗 (FFT サイズ) を求める
    int prevPowerOfTwo(int n)
    {
        int p = 1;
        while (p * 2 <= n) p *= 2;
        return p;
    }

} // namespace

std::vector<FreqPoint> FrequencyAnalyzer::analyze(const juce::AudioBuffer<float>& ir,
                                                   double sampleRate,
                                                   int    channel,
                                                   int    numPoints,
                                                   double smoothingOctaves)
{
    jassert(channel >= 0 && channel < ir.getNumChannels());
    if (channel < 0 || channel >= ir.getNumChannels())
        return {};

    const int irSamples = ir.getNumSamples();
    const int fftSize   = prevPowerOfTwo(irSamples);

    // FFT オーダー
    const int fftOrder = static_cast<int>(std::round(std::log2(fftSize)));
    juce::dsp::FFT fft(fftOrder);

    // FFT 入力バッファ: [real0, imag0, real1, imag1, ...] の形式
    // JUCE FFT は 2 * fftSize の配列を要求する
    std::vector<float> fftData(fftSize * 2, 0.0f);

    // IR データをコピー
    std::vector<float> windowed(fftSize, 0.0f);
    const float* irPtr = ir.getReadPointer(channel);
    const int    copyLen = std::min(fftSize, irSamples);
    std::copy(irPtr, irPtr + copyLen, windowed.begin());

    // fftData の前半 [0..fftSize-1] に実数サンプルを連続で詰める
    // 後半 [fftSize..2*fftSize-1] は変換後の出力用にゼロのまま残す
    std::copy(windowed.begin(), windowed.end(), fftData.begin());

    // 順方向 FFT
    // performRealOnlyForwardTransform の入出力フォーマット:
    //   入力: fftData[0..fftSize-1] に実数サンプル（連続、非インターリーブ）
    //   出力フォーマット（JUCE packed format）:
    //   fftData[0]   = DC 実部
    //   fftData[1]   = Nyquist 実部（偶数長 FFT の場合）
    //   fftData[2k]  = bin k 実部 (k=1..N/2-1)
    //   fftData[2k+1]= bin k 虚部
    fft.performRealOnlyForwardTransform(fftData.data()); // デフォルト(false)で全ビン計算

    // 各ビンの振幅を計算
    const int numBins = fftSize / 2 + 1;
    std::vector<double> magnitudes(numBins);

    // DC ビン (index 0)
    magnitudes[0] = std::abs(static_cast<double>(fftData[0]));
    // Nyquist ビン (JUCE は index 1 に packed)
    magnitudes[numBins - 1] = std::abs(static_cast<double>(fftData[1]));
    // 中間ビン
    for (int k = 1; k < numBins - 1; ++k)
    {
        const double re = fftData[k * 2];
        const double im = fftData[k * 2 + 1];
        magnitudes[k] = std::sqrt(re * re + im * im);
    }

    // --- 対数等間隔の周波数ポイントで補間 ---
    const double freqMin = 20.0;
    const double freqMax = 20000.0;

    std::vector<FreqPoint> result;
    result.reserve(numPoints);

    for (int i = 0; i < numPoints; ++i)
    {
        // 対数スケールで周波数を計算
        const double t    = static_cast<double>(i) / (numPoints - 1);
        const double freq = freqMin * std::pow(freqMax / freqMin, t);

        // 対応するビン番号（連続値）
        const double binFloat = freq * fftSize / sampleRate;
        const int    binLow   = static_cast<int>(std::floor(binFloat));
        const int    binHigh  = binLow + 1;
        const double frac     = binFloat - binLow;

        double mag = 0.0;
        if (binLow >= 0 && binHigh < numBins)
        {
            // 線形補間
            mag = magnitudes[binLow] * (1.0 - frac) + magnitudes[binHigh] * frac;
        }
        else if (binLow >= 0 && binLow < numBins)
        {
            mag = magnitudes[binLow];
        }

        const double gainDb = (mag > 1e-10)
            ? 20.0 * std::log10(mag)
            : -120.0; // 無音に近い場合

        result.push_back({ freq, gainDb });
    }

    // --- オクターブ平滑化 ---
    if (smoothingOctaves > 0.0)
    {
        std::vector<FreqPoint> smoothed = result;
        for (int i = 0; i < numPoints; ++i)
        {
            const double centerFreq = result[i].freqHz;
            const double loFreq     = centerFreq / std::pow(2.0, smoothingOctaves * 0.5);
            const double hiFreq     = centerFreq * std::pow(2.0, smoothingOctaves * 0.5);

            double sum   = 0.0;
            int    count = 0;
            for (int j = 0; j < numPoints; ++j)
            {
                if (result[j].freqHz >= loFreq && result[j].freqHz <= hiFreq)
                {
                    sum += result[j].gainDb;
                    ++count;
                }
            }
            if (count > 0)
                smoothed[i].gainDb = sum / count;
        }
        result = std::move(smoothed);
    }

    return result;
}
