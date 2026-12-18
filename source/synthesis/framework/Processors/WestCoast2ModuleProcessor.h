//
// Created by Jeff Snyder on 12/9/26.
//

#ifndef ELECTORSYNTH_WESTCOAST2MODULEPROCESSOR_H
#define ELECTORSYNTH_WESTCOAST2MODULEPROCESSOR_H

#include "WestCoast2Module.h"
#include "../PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "ProcessorBase.h"

namespace electrosynth {
namespace utils {
    float stringToHarmonicVal(const juce::String& s);
    juce::String harmonicValToString(float harmonic);
}
}

struct WCOsc2ParamHolder : public LEAFParams<_tWCOsc2Module>
{
    WCOsc2ParamHolder(LEAF* leaf) : LEAFParams<_tWCOsc2Module>(leaf)
    {
        add(harmonic, pitchFine, even,odd, amp, gain);
    }

    chowdsp::FloatParameter::Ptr envwatchparam {
        juce::ParameterID { "watch", 100 },
        "watch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f,
        all_params[0],
        [this](float val) {},
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr harmonic {
        juce::ParameterID { "harmonic", 100 },
        "harmonic",
        chowdsp::ParamUtils::createNormalisableRange(-15.0f, 15.0f, 0.0f, 1.0f),
        0.0f,
        all_params[WCOsc2Harmonic],
        [this](float val) {
            for (auto mod : modules)
                tWCOsc2Module_setParameter(mod, WCOsc2Harmonic, val);
        },
        &electrosynth::utils::harmonicValToString,
        &electrosynth::utils::stringToHarmonicVal
    };

    chowdsp::FloatParameter::Ptr pitchFine {
        juce::ParameterID { "pitchFine", 100 },
        "pitchFine",
        chowdsp::ParamUtils::createNormalisableRange(-1.0f, 1.0f, 0.0f),
        0.0f,
        all_params[WCOsc2PitchFine],
        [this](float val) {
            for (auto mod : modules)
                tWCOsc2Module_setParameter(mod, WCOsc2PitchFine, val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr pitch {
        juce::ParameterID { "pitch", 100 },
        "pitch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 127.0f, 60.0f),
        60.0f,
        all_params[WCOsc2Pitch],
        [this](float val) {
            for (auto mod : modules)
                tWCOsc2Module_setParameter(mod, WCOsc2Pitch, val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr even {
        juce::ParameterID { "even", 100 },
        "even",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.0f,
        all_params[WCOsc2Even],
        [this](float val) {
            for (auto mod : modules)
                tWCOsc2Module_setParameter(mod, WCOsc2Even, val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr odd {
        juce::ParameterID { "odd", 100 },
        "odd",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.0f,
        all_params[WCOsc2Odd],
        [this](float val) {
            for (auto mod : modules)
                    tWCOsc2Module_setParameter(mod, WCOsc2Odd, val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr amp {
        juce::ParameterID { "amp", 100 },
        "amp",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f,
        all_params[WCOsc2Amp],
        [this](float val) {
            for (auto mod : modules)
                tWCOsc2Module_setParameter(mod, WCOsc2Amp, val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::GainDBParameter::Ptr gain {
        juce::ParameterID { "gain", 100 },
        "Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.0f, 12.0f, 0.0f),
        0.0f,
        all_params[WCOsc2Gain],
        [this](float val) {
            for (auto mod : modules)
                tWCOsc2Module_setParameter(mod, WCOsc2Gain, val);
        }
    };
};

class WCOsc2ModuleProcessor : public ProcessorStateBase<PluginStateImpl_<WCOsc2ParamHolder>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 390; //varies from 350 to 400.
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    WCOsc2ModuleProcessor(electrosynth::SoundEngine* engine, const juce::ValueTree&, LEAF* leaf,
                          juce::UndoManager*);

    void getNextAudioBlock(const juce::AudioSourceChannelInfo&) override {}
    void process() override;
    void prepareToPlay(int, double) override {}
    void releaseResources() override {}

    electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept override {
        return electrosynth::audio::makeGeneratorDescriptor();
    }

    std::unique_ptr<SynthSection> createEditor() override {
        return std::make_unique<electrosynth::ParametersView>(
            state_, state_.params, state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString());
    }

    chowdsp::ScopedCallbackList callbacks;
};

#endif // ELECTORSYNTH_WESTCOAST2MODULEPROCESSOR_H
