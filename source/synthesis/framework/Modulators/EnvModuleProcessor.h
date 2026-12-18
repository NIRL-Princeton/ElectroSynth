//
// Created by Davis Polito on 11/19/24.
//

#ifndef ELECTROSYNTH_ENVMODULEPROCESSOR_H
#define ELECTROSYNTH_ENVMODULEPROCESSOR_H
#include "ModulatorBase.h"
//
// Created by Davis Polito on 11/19/24.
//
    #include "PluginStateImpl_.h"
#include "Identifiers.h"

struct EnvParamHolder : public LEAFParams<_tEnvModule>
{
    EnvParamHolder(LEAF* leaf) : LEAFParams<_tEnvModule>(leaf)
    {
        add(velocity,
            attack,
            decay,
            sustain,
            release,
            leak,
            shape

            );
    }

    chowdsp::FloatParameter::Ptr envwatchparam {
        juce::ParameterID { "watch", 100 },
        "watch",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 1.0f, 0.5f),
        1.0f,
        all_params[EnvEventWatchFlag],
        [this] (float val) {
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
    chowdsp::FloatParameter::Ptr velocity {
        juce::ParameterID { "velocity", 100 },
        "Velocity Sensitivity",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 1.0f, 0.5f),
        0.5f,
        all_params[EnvVelocitySense],
        [this] (float val) {
            for (auto mod: modules) tEnvModule_setParameter(mod, EnvVelocitySense, val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    // Attack param
    chowdsp::TimeMsParameter::Ptr attack
    {
        juce::ParameterID { "attack", 100 },
            "Attack",
            chowdsp::ParamUtils::createNormalisableRange (0.0f, 20000.0f, 4000.f),
            6.0f,
            all_params[EnvParams::EnvAttack],
        [this] (float val) {
            //const auto range = chowdsp::ParamUtils::createNormalisableRange(0.0f, 20000.f, 4000.f);
            //const float ms = range.convertFrom0to1(val);
            for (auto mod : modules)
            {
                tEnvModule_setParameter(mod, EnvAttack, val);
            }
        }
    };

    // Decay param
    chowdsp::TimeMsParameter::Ptr decay {
        juce::ParameterID { "decay", 100 },
        "Decay",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 20000.0f, 4000.f),
        6.0f,
        all_params[EnvParams::EnvDecay],
        [this] (float val) {
            //const auto range = chowdsp::ParamUtils::createNormalisableRange(0.0f, 20000.f, 4000.f);
            //const float ms = range.convertFrom0to1(val);
            for (auto mod : modules)
            {
                tEnvModule_setParameter(mod,EnvDecay,val);
            }
        }
    };


    // Sustain param
    chowdsp::FloatParameter::Ptr sustain {
        juce::ParameterID { "sustain", 100 },
        "Sustain",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 1.0f, 0.5f),
        1.0f,
        all_params[EnvParams::EnvSustain],
        [this] (float val) {
            for (auto mod: modules) tEnvModule_setParameter(mod,EnvSustain,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    // Release param
    chowdsp::TimeMsParameter::Ptr release
    {
        juce::ParameterID { "release", 100 },
        "Release",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 20000.0f, 4000.f),
        6.0f,
        all_params[EnvParams::EnvRelease],
        [this] (float val){
            const auto range = chowdsp::ParamUtils::createNormalisableRange(0.0f, 20000.f, 4000.f);
            const float ms = range.convertFrom0to1(val);
            for (auto mod : modules)
            {
                tEnvModule_setParameter(mod, EnvRelease, val);
            }
        }
    };

    // Leak param
    chowdsp::FloatParameter::Ptr leak {
        juce::ParameterID { "leak", 100 },
        "Leak",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 1.0f, 0.5f),
        0.0f,
        all_params[EnvParams::EnvLeak],
        [this] (float val) {
            for (auto mod: modules) tEnvModule_setParameter(mod,EnvLeak,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    // Shape param
    chowdsp::FloatParameter::Ptr shape {
        juce::ParameterID { "shape", 100 },
        "Shape",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 1.0f, 0.5f),
        0.0f,
        all_params[EnvParams::EnvShape],
        [this] (float val) {
            for (auto mod: modules) tEnvModule_setParameter(mod,EnvShape,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };


};



class EnvModuleProcessor : public ModulatorStateBase<PluginStateImpl_<EnvParamHolder>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 146; //49 idle, 118 attack, 146 decay, 61 sustain, 117 release. times don't change when changing location of the expDecay table to DTCM-RAM. Same as having the table in SRAM
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    EnvModuleProcessor(electrosynth::SoundEngine* engine,juce::ValueTree&, LEAF* leaf, juce::UndoManager*);
    void getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill) override {}
    void prepareToPlay (int samplesPerBlock, double sampleRate ) override {}
    void releaseResources() override {}
    juce::AudioBuffer<float>* processMasterEnvelope();
    std::unique_ptr<SynthSection> createEditor() override
    {
        return std::make_unique<electrosynth::ParametersView>(state_, state_.params, state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString());
    }
    void process() override;
};

#endif //ELECTROSYNTH_ENVMODULEPROCESSOR_H
