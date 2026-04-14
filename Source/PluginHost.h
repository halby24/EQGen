#pragma once
#include <JuceHeader.h>

//==============================================================================
// プラグインエディターを表示するウィンドウ
// setContentNonOwned でエディターへの参照を持つ（所有はしない）
//==============================================================================
class PluginEditorWindow final : public juce::DocumentWindow
{
public:
    explicit PluginEditorWindow(juce::AudioProcessorEditor& editor);
    ~PluginEditorWindow() override = default;

    void closeButtonPressed() override;
    bool wasClosed() const { return closed; }

private:
    bool closed = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditorWindow)
};

//==============================================================================
// VST3 プラグインのロードと管理
//==============================================================================
class PluginHost
{
public:
    PluginHost();
    ~PluginHost() = default;

    // VST3 をロードし、指定サンプルレート・ブロックサイズで初期化する
    bool loadPlugin(const juce::String& vstPath,
                    double sampleRate,
                    int    blockSize,
                    juce::String& errorMessage);

    // プラグインエディターを表示し、ユーザーが閉じるまで待機する
    // メインスレッドから呼ぶこと
    void showEditorAndWait();

    juce::AudioPluginInstance* getPlugin() const { return plugin.get(); }
    double getSampleRate() const { return sampleRate; }
    int    getBlockSize()  const { return blockSize; }

private:
    juce::AudioPluginFormatManager formatManager;
    std::unique_ptr<juce::AudioPluginInstance> plugin;
    double sampleRate = 48000.0;
    int    blockSize  = 512;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginHost)
};
