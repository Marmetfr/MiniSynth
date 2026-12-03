#include "PluginProcessor.h"
#include "PluginEditor.h"

// ---------- Son d'une note ----------
struct MiniSound : public juce::SynthesiserSound
{
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

// ---------- Voix (une note jouée) ----------
class MiniVoice : public juce::SynthesiserVoice
{
public:
    MiniVoice(juce::AudioProcessorValueTreeState& state) : apvts(state) {}

    bool canPlaySound(juce::SynthesiserSound* s) override
    {
        return dynamic_cast<MiniSound*>(s) != nullptr;
    }

    void startNote(int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        frequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);
        level = velocity;
        phase = 0.0;

        juce::ADSR::Parameters p;
        p.attack  = apvts.getRawParameterValue("attack")->load();
        p.decay   = 0.1f;
        p.sustain = 0.8f;
        p.release = apvts.getRawParameterValue("release")->load();
        adsr.setSampleRate(getSampleRate());
        adsr.setParameters(p);
        adsr.noteOn();
    }

    void stopNote(float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            juce::ADSR::Parameters p;
            p.attack  = apvts.getRawParameterValue("attack")->load();
            p.decay   = 0.1f;
            p.sustain = 0.8f;
            p.release = apvts.getRawParameterValue("release")->load();
            adsr.setParameters(p);
            adsr.noteOff();
        }
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved(int) override {}
    void controllerMoved(int, int) override {}

    void renderNextBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override
    {
        if (!isVoiceActive())
            return;

        const int wave = (int) apvts.getRawParameterValue("wave")->load();
        const float volume = apvts.getRawParameterValue("volume")->load();
        const double increment = frequency / getSampleRate();

        for (int i = 0; i < numSamples; ++i)
        {
            float s = 0.0f;
            const float p = (float) phase;

            switch (wave)
            {
                case 0: s = std::sin(p * juce::MathConstants<float>::twoPi); break;       // Sinus
                case 1: s = p < 0.5f ? 1.0f : -1.0f; break;                               // Carré
                case 2: s = 2.0f * p - 1.0f; break;                                       // Dent de scie
                case 3: s = 4.0f * std::abs(p - 0.5f) - 1.0f; break;                      // Triangle
            }

            const float env = adsr.getNextSample();
            const float out = s * env * level * volume * 0.3f;

            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.addSample(ch, startSample + i, out);

            phase += increment;
            if (phase >= 1.0) phase -= 1.0;

            if (!adsr.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::ADSR adsr;
    double phase = 0.0;
    double frequency = 440.0;
    float level = 0.0f;
};

// ---------- Processeur ----------
juce::AudioProcessorValueTreeState::ParameterLayout MiniSynthProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"wave", 1}, "Forme d'onde",
        juce::StringArray{"Sinus", "Carre", "Dent de scie", "Triangle"}, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"volume", 1}, "Volume",
        juce::NormalisableRange<float>(0.0f, 1.0f), 0.7f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"attack", 1}, "Attaque",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.5f), 0.01f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"release", 1}, "Relachement",
        juce::NormalisableRange<float>(0.01f, 3.0f, 0.001f, 0.5f), 0.2f));

    return { params.begin(), params.end() };
}

MiniSynthProcessor::MiniSynthProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < 8; ++i)
        synth.addVoice(new MiniVoice(apvts));
    synth.addSound(new MiniSound());
}

void MiniSynthProcessor::prepareToPlay(double sampleRate, int)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);
}

bool MiniSynthProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MiniSynthProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    synth.renderNextBlock(buffer, midi, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* MiniSynthProcessor::createEditor()
{
    return new MiniSynthEditor(*this);
}

void MiniSynthProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MiniSynthProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MiniSynthProcessor();
}
