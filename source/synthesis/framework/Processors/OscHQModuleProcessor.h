//
// Created by Davis Polito on 8/8/24.
//

#ifndef ELECTROSYNTH_OSCWITHSYNCMODULEPROCESSOR_H
#define ELECTROSYNTH_OSCWITHSYNCMODULEPROCESSOR_H
#include "OscHQModule.h"
#include "../PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "ProcessorBase.h"
#include "leaf-midi.h"
#include "sound_engine.h"
#include "leaf-tables.h"
#include <cmath>

namespace electrosynth{
    namespace utils
    {
        float stringToHarmonicVal(const juce::String &s);
        juce::String harmonicValToString(float harmonic);
    }
}


//template <typename ParameterState,  typename T>
//class PluginStateImpl_ : public chowdsp::PluginStateImpl<ParameterState>
//{
//    static_assert (std::is_base_of_v<LEAFParams<T>, ParameterState>, "ParameterState must be a chowdsp::ParamHolder!");
//
//    PluginStateImpl_(T t, juce::AudioProcessor * proc,  juce::UndoManager* um = nullptr) : chowdsp::PluginStateImpl<ParameterState> (proc, um)
//    {
//        this->params(t);
//    }
//};
//typedef enum {
//    OscHQMidiPitch,
//    OscHQHarmonic,
//    OscHQPitchOffset,
//    OscHQPitchFine,
//    OscHQFreqOffset,
//    OscHQShapeParam,
//    OscHQAmpParam,
//    OscHQGlide,
//    OscStepped,
//    OscHQSyncMode,
//    OscHQSyncIn,
//    OscHQType,
//    OscHQNumParams
//} OscHQParamID;

// constexpr std::array<const char*, 13> OscParamNames = {
//     "",       // OscHQMidiPitch
//     "harmonic",           // OscHQHarmonic
//     "pitch",              // OscHQPitchOffset
//     "pitchfine",         // OscHQPitchFine
//     "freqoffset",        // OscHQFreqOffset
//     "shape",              // OscHQShapeParam
//     "amp",                // OscHQAmpParam
//     "glide",              // OscHQGlide
//     "harmonicStepped",    // OscStepped
//     "",                   // OscHQSyncMode (undefined in your parameters)
//     "",                   // OscHQSyncIn (undefined in your parameters)
//     "oscType",            // OscHQType
//     ""                    // OscHQNumParams (typically represents the count, no corresponding parameter)
// };

// enum FlagOscHQTypes{
//     OscHQTypeSawSquare = 1,
//     OscHQTypeSineTri = 2,
//     OscHQTypeSaw = 4,
//     OscHQTypePulse = 8,
//     OscHQTypeSine = 16,
//     OscHQTypeTri = 32
// } ;

struct OscHQParams : public LEAFParams<_tOscHQModule >
{
    OscHQParams(LEAF* leaf) : LEAFParams<_tOscHQModule>(leaf)
    {
       add(harmonic, pitchOffset, pitchFine, freqOffset, octave, shape, oscType, syncMode, amp, gain);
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

    chowdsp::FloatParameter::Ptr harmonic {
        juce::ParameterID{"harmonic" , 100},
        "Harmonic",
        chowdsp::ParamUtils::createNormalisableRange(-15.f, 15.f, 0.f, 1.f),
        0.f,
        all_params[OscHQParamID::OscHQHarmonic],
        [this](float val){
            for (auto mod : modules)
                tOscHQModule_setParameter(mod,OscHQHarmonic,val);
        //DBG("harm [0 - 1]" + juce::String(val) + " .. .  harm actual Val" + juce::String(modules[0]->harmonicMultiplier));
        },
        &electrosynth::utils::harmonicValToString,
        &electrosynth::utils::stringToHarmonicVal
    };
    chowdsp::FloatParameter::Ptr pitchOffset {
        juce::ParameterID{"pitch" , 100},
        "Pitch",
        chowdsp::ParamUtils::createNormalisableRange(-12.f, 12.f, 0.f,1.f),
        0.0f,
        all_params[OscHQParamID::OscHQPitchOffset],
        [this](float val)
        { for (auto mod : modules)
                tOscHQModule_setParameter(mod,OscHQPitchOffset,val);
        //DBG("pitch [0 - 1] " + juce::String(val)  + " ... pitch actual " + juce::String(modules[0]->pitchOffset));
       },

        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr pitchFine {
        juce::ParameterID{"pitchfine" , 100},
        "Pitch Fine",
        chowdsp::ParamUtils::createNormalisableRange(-1.f, 1.f,0.f),
        0.f,
        all_params[OscHQParamID::OscHQPitchFine],
        [this]( float val)
        {for (auto mod : modules)
            tOscHQModule_setParameter(mod,OscHQPitchFine,val);
        //DBG("fine [0 - 1] " + juce::String(val) + " ..... fine actual " + juce::String(modules[0]->fine));
    },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FreqHzParameter::Ptr freqOffset {
        juce::ParameterID{"freqoffset" , 100},
        "Freq Offset",
        chowdsp::ParamUtils::createNormalisableRange(-2000.f, 2000.f,0.f, 1.f),
        0.0f,
        all_params[OscHQParamID::OscHQFreqOffset],
        [this]( float val)
        {for (auto mod : modules)
            tOscHQModule_setParameter(mod,OscHQFreqOffset,val);
            //DBG("freq [0 - 1] " + juce::String(val) + " .... freq actual Val" + juce::String(modules[0]->freqOffset));
        }
    };

    chowdsp::FloatParameter::Ptr shape{
            juce::ParameterID{"shape" , 100},
            "Shape",
            chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.f ,0.5f),
            0.f,
            all_params[OscHQParamID::OscHQShapeParam],
            [this]( float val)
            {
                for (auto mod : modules)
                    tOscHQModule_setParameter(mod,OscHQShapeParam,val);
            //DBG("sghape [0 - 1]" + juce::String(val) + ".... cant see actual val");
            },
            &chowdsp::ParamUtils::floatValToString,
            &chowdsp::ParamUtils::stringToFloatVal
        };

    chowdsp::ChoiceParameter::Ptr oscType{
        juce::ParameterID{"oscType", 100},
        "Waveform",
        all_params[OscHQParamID::OscHQType],
        [this](float val) {
            for (auto mod : modules)
                tOscHQModule_setParameter(mod, OscHQType, val);
        },
        juce::StringArray{"Saw/Square", "Sine/Triangle", "Saw", "Pulse", "Sine", "Triangle"},
        0
    };

    chowdsp::GainDBParameter::Ptr gain
    {
        juce::ParameterID{"gain" , 100},
        "Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.f, 12.f ,0.f),
         0.f,
        all_params[OscHQParamID::OscHQGainParam],
        [this]( float val)
        {
            for (auto mod : modules)
                tOscHQModule_setParameter(mod, OscHQGainParam, val);
        }
    };

    chowdsp::FloatParameter::Ptr syncMode{
        juce::ParameterID{"syncMode" , 100},
        "Sync Mode",
        chowdsp::ParamUtils::createNormalisableRange(0.f, 1.f, 0.5f, 1.0f),
        1.0f,
        all_params[OscHQParamID::OscHQSyncMode],

        [this]( float val)
        {for (auto mod : modules)
            tOscHQModule_setParameter(mod,OscHQSyncMode,val);
            //DBG("syncMode [0 - 1] " + juce::String(val) + ".. .... syncMode actual " + juce::String(modules[0]->syncMode));
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr amp{
        juce::ParameterID{"amp" , 100},
        "Amp",
        chowdsp::ParamUtils::createNormalisableRange(0.f, 1.f, 0.5f),
        1.0f,
        all_params[OscHQParamID::OscHQAmp],
        [this]( float val)
        {for (auto mod : modules)
            tOscHQModule_setParameter(mod,OscHQAmp,val);
            //DBG("amp [0 - 1] " + juce::String(val) + ".. .... amp actual " + juce::String(modules[0]->amp));
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr octave{
    juce::ParameterID{"octave" , 100},
    "Octave",
    chowdsp::ParamUtils::createNormalisableRange(-2.f, 2.f, 0.0f, 1.f),
    0.f,
    all_params[OscHQParamID::OscHQOctave],
    [this]( float val)
    {for (auto mod : modules)
        tOscHQModule_setParameter(mod,OscHQOctave,val);
        //DBG("amp [0 - 1] " + juce::String(val) + ".. .... amp actual " + juce::String(modules[0]->amp));
    },
    &chowdsp::ParamUtils::floatValToString,
    &chowdsp::ParamUtils::stringToFloatVal
};







};
class OscHQModuleProcessor : public ProcessorStateBase<PluginStateImpl_<OscHQParams>>
{
public:
    OscHQModuleProcessor(electrosynth::SoundEngine* engine,const juce::ValueTree&, LEAF* leaf,juce::UndoManager*);

    electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept override {
        return electrosynth::audio::makeProcessorDescriptor();
    }

    void getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill) override {}
    void process () override;
    void prepareToPlay (int samplesPerBlock, double sampleRate ) override {};
    void releaseResources() override {}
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

    uint8_t noVoicesSounding = 1;

};

#endif //ELECTROSYNTH_OSCWITHSYNCMODULEPROCESSOR_H
