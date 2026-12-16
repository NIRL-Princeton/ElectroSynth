#ifndef ELECTROSYNTH_MIDIPITCHCONTROLMODULEPROCESSOR_H
#define ELECTROSYNTH_MIDIPITCHCONTROLMODULEPROCESSOR_H

#include "MIDIPitchControlModule.h"
#include "ModulatorBase.h"
#include "PluginStateImpl_.h"
#include "Identifiers.h"

struct MIDIPitchControlParamHolder : public LEAFParams<_tMIDIPitchControlModule>
{
    MIDIPitchControlParamHolder(LEAF* leaf) : LEAFParams<_tMIDIPitchControlModule>(leaf)
    {
        add(ccParam, ccVal);
    }

    chowdsp::FloatParameter::Ptr controlwatchparam {
        juce::ParameterID { "watch", 100 }, "watch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[MIDIPitchControlEventWatchFlag],
        [](float) {},
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr ccParam {
        juce::ParameterID { "ccParam", 100 }, "Which CC number controls this modulation source",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 16.0f, 8.0f, 1.0f),
        0.0f, all_params[MIDIPitchControlCCParam],
        [this](float value) {
            for (auto module : modules)
                tMIDIPitchControlModule_setParameter(module, MIDIPitchControlCCParam, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr ccVal {
        juce::ParameterID { "ccValue", 100 }, "Control Value",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.0f, all_params[MIDIPitchControlCCValue],
        [this](float value) {
            for (auto module : modules)
                tMIDIPitchControlModule_setParameter(module, MIDIPitchControlCCValue, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
};

class MIDIPitchControlModuleProcessor
    : public ModulatorStateBase<PluginStateImpl_<MIDIPitchControlParamHolder>>
{
public:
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
