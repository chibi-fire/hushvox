#include "PluginProcessor.h"

#include <cmath>

namespace hushvox
{

namespace ParamID
{
    inline constexpr const char* outputGain = "outputGain";
}

namespace
{
    constexpr const char* kStateTag = "HushVoxState";
    constexpr const char* kVersionProp = "stateVersion";
    constexpr const char* kParamTag = "PARAM";

    // 状態データの上限。これを超えるものは不正とみなして読まない
    constexpr int kMaxStateBytes = 1 << 20;

    // XML から読んだ文字列が、数値として素直に解釈できる形かを確かめる
    bool looksLikeNumber (const juce::String& text)
    {
        const auto trimmed = text.trim();
        return trimmed.isNotEmpty() && trimmed.length() <= 32
               && trimmed.containsOnly ("0123456789+-.eE");
    }
}

HushVoxProcessor::HushVoxProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      valueTreeState (*this, nullptr, kStateTag, createParameterLayout())
{
    outputGainDb = valueTreeState.getRawParameterValue (ParamID::outputGain);
    jassert (outputGainDb != nullptr);
}

juce::AudioProcessorValueTreeState::ParameterLayout HushVoxProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // パラメータ ID は保存データの鍵になるので、一度公開したら変えない
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::outputGain, 1 },
        "Output",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    return layout;
}

void HushVoxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);

    // 50ms かけて音量を変え、つまみを動かしてもノイズが出ないようにする（要件 Q-05）
    outputGain.reset (sampleRate, 0.05);
    outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputGainDb->load()));
}

bool HushVoxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();

    // モノラル→モノラル、ステレオ→ステレオのみ（要件 I-03）
    if (in != out)
        return false;

    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void HushVoxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals; // デノーマルで CPU が重くならないようにする（要件 S-04）

    const int numInputs = getTotalNumInputChannels();
    const int numOutputs = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    const int numChannels = juce::jmin (numInputs, buffer.getNumChannels());

    for (int ch = numInputs; ch < numOutputs; ++ch)
        buffer.clear (ch, 0, numSamples);

    outputGain.setTargetValue (juce::Decibels::decibelsToGain (outputGainDb->load()));

    if (! outputGain.isSmoothing())
    {
        buffer.applyGain (0, numSamples, outputGain.getTargetValue());
        return;
    }

    for (int i = 0; i < numSamples; ++i)
    {
        const float gain = outputGain.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer (ch)[i] *= gain;
    }
}

juce::AudioProcessorEditor* HushVoxProcessor::createEditor()
{
    // フェーズ4までは JUCE 標準の汎用画面を使う（要件 G-03）
    return new juce::GenericAudioProcessorEditor (*this);
}

void HushVoxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = valueTreeState.copyState();
    state.setProperty (kVersionProp, kStateVersion, nullptr);

    if (const auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void HushVoxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // プロジェクトファイルから来るデータは外部入力として扱い、検証してから反映する（要件 S-03）
    if (data == nullptr || sizeInBytes <= 0 || sizeInBytes > kMaxStateBytes)
        return;

    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (kStateTag))
        return;

    const auto untrusted = juce::ValueTree::fromXml (*xml);
    if (! untrusted.isValid())
        return;

    valueTreeState.replaceState (makeSanitisedState (untrusted));
}

juce::ValueTree HushVoxProcessor::makeSanitisedState (const juce::ValueTree& untrusted) const
{
    // 新しい版で保存されたデータ（stateVersion が大きい）でも、知っているパラメータだけを読む。
    // 知らない子要素や属性は捨て、読めない値は初期値に戻す。
    juce::ValueTree clean (kStateTag);
    clean.setProperty (kVersionProp, kStateVersion, nullptr);

    for (auto* parameter : getParameters())
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter);
        if (ranged == nullptr)
            continue;

        const auto& range = ranged->getNormalisableRange();
        const auto id = ranged->getParameterID();
        float value = range.convertFrom0to1 (ranged->getDefaultValue());

        const auto child = untrusted.getChildWithProperty ("id", id);
        if (child.isValid() && child.hasType (kParamTag))
        {
            const auto text = child.getProperty ("value").toString();
            if (looksLikeNumber (text))
            {
                const double parsed = text.getDoubleValue();
                if (std::isfinite (parsed) && parsed >= range.start && parsed <= range.end)
                    value = range.snapToLegalValue (static_cast<float> (parsed));
            }
        }

        clean.appendChild (juce::ValueTree (kParamTag, { { "id", id }, { "value", value } }), nullptr);
    }

    return clean;
}

} // namespace hushvox

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new hushvox::HushVoxProcessor();
}
