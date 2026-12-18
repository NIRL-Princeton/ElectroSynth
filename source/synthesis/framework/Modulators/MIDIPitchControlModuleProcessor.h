#ifndef ELECTROSYNTH_MIDIPITCHCONTROLMODULEPROCESSOR_H
#define ELECTROSYNTH_MIDIPITCHCONTROLMODULEPROCESSOR_H

#include "MIDIPitchControlModule.h"
#include "ModulatorBase.h"
#include "PluginStateImpl_.h"
#include "Identifiers.h"

struct MIDIPitchControlParamHolder : public LEAFParams<_tMIDIPitchControlModule>
{
public:
    MIDIPitchControlParamHolder(LEAF* leaf) : LEAFParams<_tMIDIPitchControlModule>(leaf)
    {
        add(min, max);
    }

    chowdsp::FloatParameter::Ptr controlwatchparam {
        juce::ParameterID { "watch", 100 }, "watch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[MIDIPitchControlEventWatchFlag],
        [](float) {},
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr pitch {
        juce::ParameterID { "pitch", 100 }, "Pitch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 127.0f, 60.0f, 1.0f),
        0.0f, all_params[MIDIPitchControlPitch],
        [this](float value) {
            for (auto module : modules)
                tMIDIPitchControlModule_setParameter(module, MIDIPitchControlPitch, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr min {
        juce::ParameterID { "min", 100 }, "Minimum Pitch",
            chowdsp::ParamUtils::createNormalisableRange(0.0f, 127.0f, 60.0f, 1.0f),
        0.0f, all_params[MIDIPitchControlMin],
        [this](float value) {
            for (auto module : modules)
                tMIDIPitchControlModule_setParameter(module, MIDIPitchControlMin, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr max {
        juce::ParameterID { "max", 100 }, "Maximum Pitch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 127.0f, 60.0f, 1.0f),
        127.0f, all_params[MIDIPitchControlMax],
        [this](float value) {
            for (auto module : modules)
                tMIDIPitchControlModule_setParameter(module, MIDIPitchControlMax, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
};

class MIDIPitchControlModuleProcessor
    : public ModulatorStateBase<PluginStateImpl_<MIDIPitchControlParamHolder>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 40; // 40 cycles for MIDI pitch control processing
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    MIDIPitchControlModuleProcessor(electrosynth::SoundEngine* engine, juce::ValueTree& state,
                                    LEAF* leaf, juce::UndoManager* undoManager);
    void getNextAudioBlock(const juce::AudioSourceChannelInfo&) override {}
    void prepareToPlay(int, double) override {}
    void releaseResources() override {}
    juce::AudioBuffer<float>* processMasterEnvelope();
    std::unique_ptr<SynthSection> createEditor() override {
        return std::make_unique<electrosynth::ParametersView>(
            state_, state_.params,
            state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString());
    }
    void process() override;
};

#endif
