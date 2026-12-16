#ifndef TUBEDISTORTIONMODULEPROCESSOR_H
#define TUBEDISTORTIONMODULEPROCESSOR_H

#include "TubeDistortionModule.h"
#include "PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "Processors/ProcessorBase.h"

struct TubeDistortionParams : public LEAFParams<_tTubeDistortionModule>
{
    TubeDistortionParams(LEAF* leaf) : LEAFParams<_tTubeDistortionModule>(leaf)
    {
        add(inputGain, offset, shape, outputGain, mix);
    }

    chowdsp::FloatParameter::Ptr envwatchparam {
        juce::ParameterID { "watch", 100 }, "watch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[0],
        [this](float) {},
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::GainDBParameter::Ptr inputGain {
        juce::ParameterID { "inputGain", 100 }, "Input Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.0f, 12.0f, 0.0f),
        0.0f, all_params[TubeDistortionInputGain],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortionModule_setParameter(module, TubeDistortionInputGain, value);
        }
    };

    chowdsp::FloatParameter::Ptr offset {
        juce::ParameterID { "offset", 100 }, "Offset",
        chowdsp::ParamUtils::createNormalisableRange(-1.0f, 1.0f, 0.0f),
        0.0f, all_params[TubeDistortionOffset],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortionModule_setParameter(module, TubeDistortionOffset, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr shape {
        juce::ParameterID { "shape", 100 }, "Shape",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[TubeDistortionShape],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortionModule_setParameter(module, TubeDistortionShape, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::GainDBParameter::Ptr outputGain {
        juce::ParameterID { "outputGain", 100 }, "Output Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.0f, 12.0f, 0.0f),
        0.0f, all_params[TubeDistortionOutputGain],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortionModule_setParameter(module, TubeDistortionOutputGain, value);
        }
    };

    chowdsp::FloatParameter::Ptr mix {
        juce::ParameterID { "mix", 100 }, "Mix",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[TubeDistortionMix],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortionModule_setParameter(module, TubeDistortionMix, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
};

class TubeDistortionModuleProcessor : public ProcessorStateBase<PluginStateImpl_<TubeDistortionParams>>
{
public:
    TubeDistortionModuleProcessor(electrosynth::SoundEngine* engine, const juce::ValueTree&, LEAF* leaf,
                                  juce::UndoManager*);

    electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept override {
        return electrosynth::audio::makeProcessorDescriptor();
    }
    void getNextAudioBlock(const juce::AudioSourceChannelInfo&) override {}
    void process() override;
    void prepareToPlay(int, double) override {}
    void releaseResources() override {}
    std::unique_ptr<SynthSection> createEditor() override {
        return std::make_unique<electrosynth::ParametersView>(
            state_, state_.params, state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString());
    }
};

#endif
