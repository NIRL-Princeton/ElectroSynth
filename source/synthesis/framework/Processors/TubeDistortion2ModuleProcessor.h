#ifndef TUBEDISTORTION2MODULEPROCESSOR_H
#define TUBEDISTORTION2MODULEPROCESSOR_H

#include "TubeDistortion2Module.h"
#include "PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "Processors/ProcessorBase.h"

struct TubeDistortion2Params : public LEAFParams<_tTubeDistortion2Module>
{
    TubeDistortion2Params(LEAF* leaf) : LEAFParams<_tTubeDistortion2Module>(leaf)
    {
        add(inputGain, offset, tube, outputGain, mix);
    }

    chowdsp::FloatParameter::Ptr envwatchparam {
        juce::ParameterID { "watch", 100 }, "watch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[0],
        [this](float) {},
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr inputGain {
        juce::ParameterID { "inputGain", 100 }, "Input Gain",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[TubeDistortion2InputGain],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortion2Module_setParameter(module, TubeDistortion2InputGain, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr offset {
        juce::ParameterID { "offset", 100 }, "Offset",
        chowdsp::ParamUtils::createNormalisableRange(-1.0f, 1.0f, 0.0f),
        0.0f, all_params[TubeDistortion2Offset],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortion2Module_setParameter(module, TubeDistortion2Offset, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr tube {
        juce::ParameterID { "tube", 100 }, "Tube",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[TubeDistortion2Tube],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortion2Module_setParameter(module, TubeDistortion2Tube, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };


    chowdsp::GainDBParameter::Ptr outputGain {
        juce::ParameterID { "outputGain", 100 }, "Output Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.0f, 12.0f, 0.0f),
        0.0f, all_params[TubeDistortion2OutputGain],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortion2Module_setParameter(module, TubeDistortion2OutputGain, value);
        }
    };

    chowdsp::FloatParameter::Ptr mix {
        juce::ParameterID { "mix", 100 }, "Mix",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[TubeDistortion2Mix],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortion2Module_setParameter(module, TubeDistortion2Mix, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
};

class TubeDistortion2ModuleProcessor : public ProcessorStateBase<PluginStateImpl_<TubeDistortion2Params>>
{
public:
   static constexpr std::uint64_t kCpuCycleCount = 282; //depends on "tube" level, actually lower levels are slightly more expensive.
   std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    TubeDistortion2ModuleProcessor(electrosynth::SoundEngine* engine, const juce::ValueTree&, LEAF* leaf,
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
