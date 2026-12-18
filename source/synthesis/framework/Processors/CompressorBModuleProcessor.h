//
// Created by Jeff Snyder on 1/7/26.
//

#ifndef COMPRESSORBMODULEPROCESSOR_H
#define COMPRESSORBMODULEPROCESSOR_H
#include "CompressorBModule.h"
#include "PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "Processors/ProcessorBase.h"


struct CompressorBParams : public LEAFParams<_tCompressorBModule >
{
    CompressorBParams(LEAF* leaf) : LEAFParams<_tCompressorBModule>(leaf)
    {
        add(inputGain,intensity, speed, outputGain, mix);
    }
    //add env watch param so that it isnt null
    chowdsp::FloatParameter::Ptr envwatchparam {
        juce::ParameterID { "watch", 100 },
        "watch",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 1.0f, 0.5f),
        1.0f,
        all_params[0],
        [this] (float val) {
            // for (auto mod: modules) mod->setterFunctions[EnvParams::EnvSustain](mod, val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
    chowdsp::GainDBParameter::Ptr inputGain {
        juce::ParameterID{"inputGain" , 100},
        "Input Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.0f, 12.f, 0.f),
        0.0f,
        all_params[CompressorBModuleParams::CompressorBInputGain],
        [this](float val)
        {
            for (auto mod: modules)
                tCompressorBModule_setParameter(mod,CompressorBInputGain,val);
        }
    };

    chowdsp::FloatParameter::Ptr intensity {
        juce::ParameterID{"intensity", 100},
        "Intensity",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f,
        all_params[CompressorBModuleParams::CompressorBIntensity],
        [this](float val)
        {for (auto mod: modules)
            tCompressorBModule_setParameter(mod,CompressorBIntensity,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
    chowdsp::FloatParameter::Ptr speed {
        juce::ParameterID{"speed", 100},
        "Speed",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f,
        all_params[CompressorBModuleParams::CompressorBSpeed],
        [this](float val)
        {for (auto mod: modules)    tCompressorBModule_setParameter(mod,CompressorBSpeed,val);
                                            },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
    chowdsp::GainDBParameter::Ptr outputGain {
        juce::ParameterID{"outputGain", 100},
        "Output Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.0f, 12.0f, 0.f),
        0.0f,
        all_params[CompressorBModuleParams::CompressorBOutputGain],
        [this](float val) {
            for (auto mod: modules)    tCompressorBModule_setParameter(mod,CompressorBOutputGain,val);
        },
    };
    chowdsp::FloatParameter::Ptr mix {
        juce::ParameterID{"mix", 100},
        "Mix",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f,
        all_params[CompressorBModuleParams::CompressorBMix],
        [this](float val)
        {for (auto mod: modules)    tCompressorBModule_setParameter(mod,CompressorBMix,val);
        },
    &chowdsp::ParamUtils::floatValToString,
    &chowdsp::ParamUtils::stringToFloatVal
};


};



class CompressorBModuleProcessor : public ProcessorStateBase<PluginStateImpl_<CompressorBParams>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 325; // 325 cycles for soft clip processing
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    CompressorBModuleProcessor(electrosynth::SoundEngine* engine,const juce::ValueTree&, LEAF* leaf,juce::UndoManager*);

    electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept override {
        return electrosynth::audio::makeProcessorDescriptor();
    }


    void getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill) override {}
    void process() override;
    void prepareToPlay (int samplesPerBlock, double sampleRate ) override {};
    void releaseResources() override {}
    std::unique_ptr<SynthSection> createEditor() override
    {
        return std::make_unique<electrosynth::ParametersView>(state_, state_.params, state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString());
    }
};

#endif //COMPRESSORBMODULEPROCESSOR_H
