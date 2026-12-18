//
// Created by Jeff Snyder on 1/7/26.
//

#ifndef COMPRESSORAMODULEPROCESSOR_H
#define COMPRESSORAMODULEPROCESSOR_H
#include "CompressorAModule.h"
#include "PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "Processors/ProcessorBase.h"


struct CompressorAParams : public LEAFParams<_tCompressorAModule >
{
    CompressorAParams(LEAF* leaf) : LEAFParams<_tCompressorAModule>(leaf)
    {
        add(inputGain,threshold,ratio, attack, release, outputGain, mix);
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
        all_params[CompressorAModuleParams::CompressorAInputGain],
        [this](float val)
        {
            for (auto mod: modules)
                tCompressorAModule_setParameter(mod,CompressorAInputGain,val);
        }
    };

    chowdsp::FloatParameter::Ptr  threshold   {
        juce::ParameterID{"threshold", 100},
        "Threshold",
        chowdsp::ParamUtils::createNormalisableRange(-12.0f, 0.f, -6.0f),
        -6.0f,
        all_params[CompressorAModuleParams::CompressorAThreshold],
        [this](float val)
        {
            for (auto mod: modules)
                tCompressorAModule_setParameter(mod,CompressorAThreshold,val);
        },
        &chowdsp::ParamUtils::floatValToString,
&chowdsp::ParamUtils::stringToFloatVal
    };
    chowdsp::FloatParameter::Ptr ratio {
        juce::ParameterID{"ratio", 100},
        "Ratio",
        chowdsp::ParamUtils::createNormalisableRange(1.0f, 13.0f, 7.0f),
        3.0f,
        all_params[CompressorAModuleParams::CompressorARatio],
        [this](float val)
        {for (auto mod: modules)    tCompressorAModule_setParameter(mod,CompressorARatio,val);
                                            },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
    chowdsp::FloatParameter::Ptr attack {
        juce::ParameterID{"attack", 100},
        "Attack",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1000.0f, 500.0f),
        20.0f,
        all_params[CompressorAModuleParams::CompressorAAttack],
        [this](float val)
        {for (auto mod: modules)    tCompressorAModule_setParameter(mod,CompressorAAttack,val);
        },
&chowdsp::ParamUtils::floatValToString,
&chowdsp::ParamUtils::stringToFloatVal
};
    chowdsp::FloatParameter::Ptr release    {
        juce::ParameterID{"release", 100},
        "Release",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1000.0f, 500.0f),
        20.0f,
        all_params[CompressorAModuleParams::CompressorARelease],
        [this](float val)
        {for (auto mod: modules)    tCompressorAModule_setParameter(mod,CompressorARelease,val);
        },
&chowdsp::ParamUtils::floatValToString,
&chowdsp::ParamUtils::stringToFloatVal
};
    chowdsp::GainDBParameter::Ptr outputGain {
        juce::ParameterID{"outputGain", 100},
        "Output Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.0f, 12.0f, 0.f),
        0.0f,
        all_params[CompressorAModuleParams::CompressorAOutputGain],
        [this](float val) {
            for (auto mod: modules)    tCompressorAModule_setParameter(mod,CompressorAOutputGain,val);
        },
    };
    chowdsp::FloatParameter::Ptr mix {
        juce::ParameterID{"mix", 100},
        "Mix",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f,
        all_params[CompressorAModuleParams::CompressorAMix],
        [this](float val)
        {for (auto mod: modules)    tCompressorAModule_setParameter(mod,CompressorAMix,val);
        },
    &chowdsp::ParamUtils::floatValToString,
    &chowdsp::ParamUtils::stringToFloatVal
};


};



class CompressorAModuleProcessor : public ProcessorStateBase<PluginStateImpl_<CompressorAParams>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 195; // 195 cycles for the compressor module.
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    CompressorAModuleProcessor(electrosynth::SoundEngine* engine,const juce::ValueTree&, LEAF* leaf,juce::UndoManager*);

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

#endif //COMPRESSORAMODULEPROCESSOR_H
