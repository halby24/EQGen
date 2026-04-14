#include "PluginHost.h"

//==============================================================================
// PluginEditorWindow
//==============================================================================
PluginEditorWindow::PluginEditorWindow(juce::AudioProcessorEditor& editor)
    : DocumentWindow(
        "SoundID Reference",
        juce::Colours::darkgrey,
        DocumentWindow::allButtons)
{
    setUsingNativeTitleBar(true);
    // 所有権なし（エディターのライフタイムは呼び出し元が管理する）
    setContentNonOwned(&editor, true);

    const int w = editor.getWidth()  > 0 ? editor.getWidth()  : 800;
    const int h = editor.getHeight() > 0 ? editor.getHeight() : 600;
    centreWithSize(w, h);
    setVisible(true);
    toFront(true);
}

void PluginEditorWindow::closeButtonPressed()
{
    closed = true;
    setVisible(false);
}

//==============================================================================
// PluginHost
//==============================================================================
PluginHost::PluginHost()
{
    formatManager.addDefaultFormats();
}

bool PluginHost::loadPlugin(const juce::String& vstPath,
                            double sRate,
                            int    bSize,
                            juce::String& errorMessage)
{
    sampleRate = sRate;
    blockSize  = bSize;

    // VST3 フォーマットからプラグイン記述子を取得
    juce::OwnedArray<juce::PluginDescription> descriptions;

    for (int i = 0; i < formatManager.getNumFormats(); ++i)
    {
        auto* fmt = formatManager.getFormat(i);
        if (fmt->getName() == "VST3")
        {
            fmt->findAllTypesForFile(descriptions, vstPath);
            break;
        }
    }

    if (descriptions.isEmpty())
    {
        errorMessage = "VST3 ファイルからプラグイン情報を読み取れませんでした: " + vstPath;
        return false;
    }

    // 最初の記述子でインスタンス生成
    plugin = formatManager.createPluginInstance(
        *descriptions[0], sampleRate, blockSize, errorMessage);

    if (plugin == nullptr)
        return false;

    plugin->setPlayConfigDetails(2, 2, sampleRate, blockSize);
    plugin->prepareToPlay(sampleRate, blockSize);

    return true;
}

void PluginHost::showEditorAndWait()
{
    if (plugin == nullptr)
        return;

    // エディターを作成（所有権はこちらが持つ）
    std::unique_ptr<juce::AudioProcessorEditor> editor(plugin->createEditorIfNeeded());

    if (editor == nullptr)
    {
        std::cout << "[WARN] このプラグインはエディターをサポートしていません。\n"
                  << "       プロファイル選択をスキップします。\n";
        return;
    }

    // ウィンドウを作成（エディターは非所有）
    auto window = std::make_unique<PluginEditorWindow>(*editor);

    std::cout << "[INFO] プラグインエディターが開きました。\n"
              << "       SoundID Reference でキャリブレーションプロファイルを選択し、\n"
              << "       ウィンドウを閉じてください...\n";

    // ウィンドウが閉じられるまでメッセージループを回す
    while (!window->wasClosed())
        juce::MessageManager::getInstance()->runDispatchLoopUntil(100);

    // 正しい破棄順序:
    // 1. ウィンドウを破棄（コンテンツは非所有なので editor は消えない）
    window.reset();

    // 2. プラグインにエディターが削除されることを通知
    plugin->editorBeingDeleted(editor.get());

    // 3. エディターを破棄
    editor.reset();

    std::cout << "[INFO] エディターが閉じられました。処理を続行します...\n";
}
