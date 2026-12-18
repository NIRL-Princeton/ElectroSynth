#ifndef WAVEFOLDERMODULEPROCESSOR_H
#define WAVEFOLDERMODULEPROCESSOR_H

#include "WavefolderModule.h"
#include "PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "Processors/ProcessorBase.h"

struct WavefolderParams : public LEAFParams<_tWavefolderModule>
{
    WavefolderParams(LEAF* leaf) : LEAFParams<_tWavefolderModule>(leaf)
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
        0.0f, all_params[WavefolderInputGain],
        [this](float value) {
            for (auto module : modules)
                tWavefolderModule_setParameter(module, WavefolderInputGain, value);
        }
    };

    chowdsp::FloatParameter::Ptr offset {
        juce::ParameterID { "offset", 100 }, "Offset",
        chowdsp::ParamUtils::createNormalisableRange(-1.0f, 1.0f, 0.0f),
        0.0f, all_params[WavefolderOffset],
        [this](float value) {
            for (auto module : modules)
                tWavefolderModule_setParameter(module, WavefolderOffset, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr shape {
        juce::ParameterID { "shape", 100 }, "Shape",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[WavefolderShape],
        [this](float value) {
            for (auto module : modules)
                tWavefolderModule_setParameter(module, WavefolderShape, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::GainDBParameter::Ptr outputGain {
        juce::ParameterID { "outputGain", 100 }, "Output Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.0f, 12.0f, 0.0f),
        0.0f, all_params[WavefolderOutputGain],
        [this](float value) {
            for (auto module : modules)
                tWavefolderModule_setParameter(module, WavefolderOutputGain, value);
        }
    };

    chowdsp::FloatParameter::Ptr mix {
        juce::ParameterID { "mix", 100 }, "Mix",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[WavefolderMix],
        [this](float value) {
            for (auto module : modules)
                tWavefolderModule_setParameter(module, WavefolderMix, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
};

class WavefolderModuleProcessor : public ProcessorStateBase<PluginStateImpl_<WavefolderParams>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 209; // 209 cycles for wavefolder processing
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    WavefolderModuleProcessor(electrosynth::SoundEngine* engine, const juce::ValueTree&, LEAF* leaf,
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
