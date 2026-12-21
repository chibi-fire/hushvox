# HushVox — 歌声合成ソフトの歌声をささやき声にする VST3 エフェクト
cmake_minimum_required(VERSION 3.22)

project(HushVox VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# VC++ ランタイムを静的リンクし、配布先に再頒布パッケージを要求しない
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE は Git サブモジュールで版を固定する（要件 S-06）。現在 9.0.7
add_subdirectory(JUCE)

juce_add_plugin(HushVox
    COMPANY_NAME "chibi-fire"
    BUNDLE_ID "com.chibifire.hushvox"
    PLUGIN_MANUFACTURER_CODE Chbf
    PLUGIN_CODE Hsvx
    PRODUCT_NAME "HushVox"
    FORMATS VST3 Standalone          # Standalone は開発中の確認用（配布しない）
    VST3_CATEGORIES Fx
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)   # Program Files への配置は手動で行う（管理者権限が要るため）

set(HUSHVOX_SOURCES
    Source/PluginProcessor.cpp)

target_sources(HushVox PRIVATE ${HUSHVOX_SOURCES})

target_compile_definitions(HushVox
    PUBLIC
        # 通信・外部連携の機能はすべて無効にする（要件 S-01）
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(HushVox
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# セキュリティ系のコンパイル・リンクオプション（要件 S-05）
if(MSVC)
    # ソースは UTF-8。指定しないと日本語版 Windows では Shift-JIS として読まれ、
    # 日本語コメントが次の行を巻き込んでビルドが壊れる
    target_compile_options(HushVox PRIVATE /utf-8 /guard:cf)
    # /sdl は自前のソースにだけかける（JUCE 本体に厳格な検査をかけるとビルドが通らない場合があるため）
    set_source_files_properties(${HUSHVOX_SOURCES} PROPERTIES COMPILE_OPTIONS "/sdl")
    foreach(format_target HushVox_VST3 HushVox_Standalone)
        if(TARGET ${format_target})
            target_link_options(${format_target} PRIVATE /guard:cf /DYNAMICBASE /NXCOMPAT)
        endif()
    endforeach()
endif()
