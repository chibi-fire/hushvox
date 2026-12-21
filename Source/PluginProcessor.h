#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace hushvox
{

// 保存形式の版番号。パラメータの構成を変えたら上げる（要件 N-05）
inline constexpr int kStateVersion = 1;

// フェーズ0〜3 の骨組み：音は素通しし、出力音量だけを変えられる。
// ささやき化の処理はフェーズ2の試作で方式を決めてから実装する。
class HushVoxProcessor final : public juce::AudioProcessor
{
public:
    HushVoxProcessor();
    ~HushVoxProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return valueTreeState; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // 外部から来た状態データを検証し、既知のパラメータだけを持つ新しいツリーを作る（要件 S-03）
    juce::ValueTree makeSanitisedState (const juce::ValueTree& untrusted) const;

    juce::AudioProcessorValueTreeState valueTreeState;
    std::atomic<float>* outputGainDb = nullptr;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HushVoxProcessor)
};

} // namespace hushvox
