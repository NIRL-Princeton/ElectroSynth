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
        add(inputGain, offset, drive, warmth, aura, outputGain, mix);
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

    chowdsp::FloatParameter::Ptr drive {
        juce::ParameterID { "drive", 100 }, "Drive",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[TubeDistortionDrive],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortionModule_setParameter(module, TubeDistortionDrive, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr warmth {
        juce::ParameterID { "warmth", 100 }, "Warmth",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[TubeDistortionWarmth],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortionModule_setParameter(module, TubeDistortionWarmth, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr aura {
        juce::ParameterID { "aura", 100 }, "Aura",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[TubeDistortionAura],
        [this](float value) {
            for (auto module : modules)
                tTubeDistortionModule_setParameter(module, TubeDistortionAura, value);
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
    static constexpr std::uint64_t kCpuCycleCount = 1405; //depends on drive level, from 231 at drive 0 to 1405 at drive 1.0
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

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
