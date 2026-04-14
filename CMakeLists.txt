cmake_minimum_required(VERSION 3.22)
project(EQGen VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE を FetchContent で取得
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.7
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# コンソールアプリ (Windows では GUI サブシステムも使えるよう /SUBSYSTEM:CONSOLE)
juce_add_console_app(EQGen
    PRODUCT_NAME     "EQGen"
    COMPANY_NAME     "halby"
    VERSION          "0.1.0"
)

# JuceHeader.h を自動生成
juce_generate_juce_header(EQGen)

target_sources(EQGen PRIVATE
    Source/Main.cpp
    Source/PluginHost.cpp
    Source/ImpulseResponse.cpp
    Source/FrequencyAnalyzer.cpp
    Source/EQProfileWriter.cpp
)

target_compile_definitions(EQGen PRIVATE
    # VST3 ホスト有効化
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_VST=0
    # 不要な機能を無効化してビルドを軽くする
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CAMERA=0
    JUCE_MODAL_LOOPS_PERMITTED=1
)

# MSVC: UTF-8 ソースファイルとして扱う（日本語コメントの誤認識を防ぐ）
target_compile_options(EQGen PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)

target_link_libraries(EQGen PRIVATE
    juce::juce_core
    juce::juce_events
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_basics     # プラグインエディター表示に必要
    juce::juce_gui_extra
    juce::juce_recommended_warning_flags
    juce::juce_recommended_config_flags
)
