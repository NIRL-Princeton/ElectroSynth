//
// Created by Jeff Snyder on 12/9/26.
//

#ifndef ELECTORSYNTH_WESTCOASTOSCMODULEPROCESSOR_H
#define ELECTORSYNTH_WESTCOASTOSCMODULEPROCESSOR_H

#include "WestCoastOscModule.h"
#include "../PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "ProcessorBase.h"
//#include "leaf-midi.h"
namespace electrosynth{
    namespace utils
    {
        float stringToHarmonicVal(const juce::String &s);
        juce::String harmonicValToString(float harmonic);
    }
}

struct WCOscParamHolder : public LEAFParams<_tWCOscModule >
{
    WCOscParamHolder(LEAF* leaf) : LEAFParams<_tWCOscModule>(leaf)
    {

        add(harmonic, pitchFine, timbre, amp, gain);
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



    //add env watch param so that it isnt null
    chowdsp::FloatParameter::Ptr harmonic {
        juce::ParameterID { "harmonic", 100 },
        "harmonic",
        chowdsp::ParamUtils::createNormalisableRange (-15.0f, 15.0f, 0.0f, 1.0f),
        0.0f,
        all_params[WCOscHarmonic],
        [this] (float val) {
            {
                for (auto mod : modules)
                    tWCOscModule_setParameter(mod,WCOscHarmonic,val);
            }
        },
        &electrosynth::utils::harmonicValToString,
        &electrosynth::utils::stringToHarmonicVal,
    };

    //add env watch param so that it isnt null
    chowdsp::FloatParameter::Ptr pitchFine {
        juce::ParameterID { "pitchFine", 100 },
        "pitchFine",
        chowdsp::ParamUtils::createNormalisableRange (-1.0f, 1.0f, 0.0f),
        0.0f,
        all_params[WCOscPitchFine],
        [this] (float val) {
            for (auto mod : modules)
            {
                tWCOscModule_setParameter(mod,WCOscPitchFine,val);
            }
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    //add env watch param so that it isnt null
    chowdsp::FloatParameter::Ptr pitch {
        juce::ParameterID { "pitch", 100 },
        "pitch",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 127.0f, 60.0f),
        60.f,
        all_params[WCOscPitch],
        [this] (float val) {
            for (auto mod : modules)
            {
                tWCOscModule_setParameter(mod,WCOscPitch,val);
            }
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    //add env watch param so that it isnt null
    chowdsp::FloatParameter::Ptr timbre {
        juce::ParameterID { "timbre", 100 },
        "timbre",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 1.0f, 0.5f),
        0.0f,
        all_params[WCOscTimbre],
        [this] (float val) {
            for (auto mod : modules)
            {
                tWCOscModule_setParameter(mod,WCOscTimbre,val);
            }
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    //add env watch param so that it isnt null
    chowdsp::FloatParameter::Ptr amp {
        juce::ParameterID { "amp", 100 },
        "amp",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 1.0f, 0.5f),
        1.0f,
        all_params[WCOscAmp],
        [this] (float val) {
            for (auto mod : modules)
            {
                tWCOscModule_setParameter(mod,WCOscAmp,val);
            }
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::GainDBParameter::Ptr gain
   {
       juce::ParameterID{"gain" , 100},
       "Gain",
       chowdsp::ParamUtils::createNormalisableRange(-10000.f, 12.f ,0.f),
       0.f,
       all_params[WCOscParams::WCOscGain],
       [this]( float val)
       {for (auto mod : modules)
           tWCOscModule_setParameter(mod,WCOscGain,val);
       }
   };

};
class WCOscModuleProcessor : public ProcessorStateBase<PluginStateImpl_<WCOscParamHolder>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 330;
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    WCOscModuleProcessor(electrosynth::SoundEngine* engine,const juce::ValueTree&, LEAF* leaf,juce::UndoManager*);

    void getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill) override {}
    void process() override;
    void prepareToPlay (int samplesPerBlock, double sampleRate ) override {};
    void releaseResources() override {}

    electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept override {
        return electrosynth::audio::makeGeneratorDescriptor();
    }

    //void processAudioBlock (juce::AudioBuffer<float>& buffer) override {};
//    bool acceptsMidi() const override
//    {
//       return true;
    std::unique_ptr<SynthSection> createEditor() override
    {
        return std::make_unique<electrosynth::ParametersView>(state_, state_.params, state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString());
    }
   // juce::AudioProcessorEditor* createEditor() override {return new electrosynth::ParametersViewEditor{*this,vstate.getProperty(IDs::type).toString() + vstate.getProperty(IDs::uuid).toString()};};
    chowdsp::ScopedCallbackList callbacks;

    //uint8_t noVoicesSounding = 1;
};


#endif //ELECTORSYNTH_WESTCOASTOSCMODULEPROCESSOR_H
