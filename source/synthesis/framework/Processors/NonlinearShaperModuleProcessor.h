#ifndef NONLINEARSHAPERMODULEPROCESSOR_H
#define NONLINEARSHAPERMODULEPROCESSOR_H

#include "NonlinearShaperModule.h"
#include "PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "Processors/ProcessorBase.h"

struct NonlinearShaperParams : public LEAFParams<_tNonlinearShaperModule>
{
    NonlinearShaperParams(LEAF* leaf) : LEAFParams<_tNonlinearShaperModule>(leaf)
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
        0.0f, all_params[NonlinearShaperInputGain],
        [this](float value) {
            for (auto module : modules)
                tNonlinearShaperModule_setParameter(module, NonlinearShaperInputGain, value);
        }
    };

    chowdsp::FloatParameter::Ptr offset {
        juce::ParameterID { "offset", 100 }, "Offset",
        chowdsp::ParamUtils::createNormalisableRange(-1.0f, 1.0f, 0.0f),
        0.0f, all_params[NonlinearShaperOffset],
        [this](float value) {
            for (auto module : modules)
                tNonlinearShaperModule_setParameter(module, NonlinearShaperOffset, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr shape {
        juce::ParameterID { "shape", 100 }, "Shape",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[NonlinearShaperShape],
        [this](float value) {
            for (auto module : modules)
                tNonlinearShaperModule_setParameter(module, NonlinearShaperShape, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::GainDBParameter::Ptr outputGain {
        juce::ParameterID { "outputGain", 100 }, "Output Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.0f, 12.0f, 0.0f),
        0.0f, all_params[NonlinearShaperOutputGain],
        [this](float value) {
            for (auto module : modules)
                tNonlinearShaperModule_setParameter(module, NonlinearShaperOutputGain, value);
        }
    };

    chowdsp::FloatParameter::Ptr mix {
        juce::ParameterID { "mix", 100 }, "Mix",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[NonlinearShaperMix],
        [this](float value) {
            for (auto module : modules)
                tNonlinearShaperModule_setParameter(module, NonlinearShaperMix, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
};

class NonlinearShaperModuleProcessor : public ProcessorStateBase<PluginStateImpl_<NonlinearShaperParams>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 1000;
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    NonlinearShaperModuleProcessor(electrosynth::SoundEngine* engine, const juce::ValueTree&, LEAF* leaf,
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
