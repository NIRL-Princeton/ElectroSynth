// Created by Davis Polito on 8/8/24.
//

#ifndef ELECTROSYNTH_FILTERMODULEPROCESSOR_H
#define ELECTROSYNTH_FILTERMODULEPROCESSOR_H
#include "FilterModule.h"
#include "PluginStateImpl_.h"
#include "ParameterView/FxModuleTemplateView.h"
#include "Identifiers.h"
#include "Processors/ProcessorBase.h"

// FilterModuleProcessor.h creates a struct of type <_tFiltModule>, which is defined in FilterModule.h,
// to represent a filter module, and defines each knob



// creating the parameters associated with a filter module [cutoff, Q, and amp]
struct FilterParams : public LEAFParams<_tFiltModule > {
    FilterParams(LEAF* leaf) : LEAFParams<_tFiltModule>(leaf) {
        add(cutoff,Q,filterType,keyFollow, gain,  filtMix);
    }


    std::function<void()> onCpuCycleCountChanged;



    //add env watch param so that it isn't null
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
    //add midipitch
    chowdsp::FloatParameter::Ptr midiPitch {
        juce::ParameterID { "midiPitch", 100 },
        "midiPitch",
        chowdsp::ParamUtils::createNormalisableRange (0.0f, 1.0f, 0.5f),
        1.0f,
        all_params[FiltMidiPitch],
        [this] (float val) {
            // for (auto mod: modules) mod->setterFunctions[EnvParams::EnvSustain](mod, val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    // this is where the knob labeled "Cutoff" is created
    chowdsp::FreqHzParameter::Ptr cutoff {
        juce::ParameterID{"cutoff" , 100},
        "Cutoff",
        chowdsp::ParamUtils::createNormalisableRange(20.0f, 19000.f, 1000.f),
        1000.f,
        all_params[FiltParams::FiltCutoff],
        [this](float val)
        {for (auto mod: modules) tFiltModule_setParameter(mod,FiltCutoff,val);
            //DBG("Filt [0 - 1]" + juce::String(val) + " .. .  Filt actual Val" + juce::String(modules[0]->cutoffKnob));
            //printf("Cutoff knob: %f\n", val);
        }
    };

    // this is where the knob labeled "Q" is created
    chowdsp::FloatParameter::Ptr Q {
        juce::ParameterID{"resonance", 100},
        "Q",
        chowdsp::ParamUtils::createNormalisableRange(0.1f, 1.0f, 0.5f),
        0.5f,
        all_params[FiltParams::FiltResonance],
        [this](float val)
        {
            for (auto mod: modules)  tFiltModule_setParameter(mod,FiltResonance,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };



    chowdsp::ChoiceParameter::Ptr filterType {
        juce::ParameterID{"filterType", 100},
        "Filter Type",
        all_params[FiltParams::FiltType],
        [this](float val)
        {
            for (auto mod: modules)
                tFiltModule_setParameter(mod, FiltType, val);
                if (onCpuCycleCountChanged)
                onCpuCycleCountChanged();
        },
        juce::StringArray{"Lowpass", "Highpass", "Bandpass", "Diode Lowpass",
                          "Peak", "High Shelf", "Low Shelf", "Notch", "Ladder Lowpass"},
        0
    };

    chowdsp::FloatParameter::Ptr keyFollow {
        juce::ParameterID{"keyfollow", 100},
        "Keyfollow",
        chowdsp::ParamUtils::createNormalisableRange(0.f, 1.0f, 0.5f),
        0.f,
        all_params[FiltParams::FiltKeyfollow],
        [this](float val)
        {
            for (auto mod: modules)  tFiltModule_setParameter(mod,FiltKeyfollow,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };


    // this is where the knob labeled "Gain" is created
    chowdsp::GainDBParameter::Ptr gain {
        juce::ParameterID{"gain", 100},
        "Gain",
        chowdsp::ParamUtils::createNormalisableRange(-10000.f, 12.0f, 0.0f),
        0.f,
        all_params[FiltParams::FiltGain],
        [this](float val)
        {
            for (auto mod: modules) tFiltModule_setParameter(mod,FiltGain,val);
        },
    };



    chowdsp::FloatParameter::Ptr filtMix {
        juce::ParameterID{"filtMix", 100},
        "Mix",
        chowdsp::ParamUtils::createNormalisableRange(0.f, 1.0f, 0.5f),
        1.f,
        all_params[FiltParams::FiltMix],
        [this](float val)
        {
            for (auto mod: modules)  tFiltModule_setParameter(mod,FiltMix,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

};

class FilterModuleProcessor : public ProcessorStateBase<PluginStateImpl_<FilterParams>> {
public:
    std::uint64_t getCpuCycleCount() const noexcept override {
        switch (state_.params.filterType->getIndex()) {
            case 0:
                return 550;// Lowpass
            case 1:
                return 550;// Highpass
            case 2:
                return 550;// Bandpass
            case 3:
                return 1120;// Diode Lowpass
            case 4:
                return 660;// Peak
            case 5:
                return 525; // Highshelf
            case 6:
                return 525; // Lowshelf
            case 7:
                return 610; // Notch
            case 8:
                return 1126; // Ladder Lowpass
            default:
                return 0;
        }
    }
    FilterModuleProcessor(electrosynth::SoundEngine* engine,const juce::ValueTree&, LEAF* leaf,juce::UndoManager*);
    electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept override {
        return electrosynth::audio::makeProcessorDescriptor();
    }
    void getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill) override {}
    void process () override;
    void prepareToPlay (int samplesPerBlock, double sampleRate ) override {
        // filterTransitionSamples_ = juce::jmax(
        //     1, juce::roundToInt(sampleRate * kFilterTypeTransitionSeconds));
        // for (auto* module : state_.params.modules)
        //     tFiltModule_setSampleRate(module, (float)sampleRate); // this sets the samplerate to 512 Hz -Matt
    };
    void releaseResources() override {}
    std::unique_ptr<SynthSection> createEditor() override {
        auto name = state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString();
        // Filter can live in either lane: horizontal ParametersView as a sound
        // module, vertical FxModuleTemplateView as an effect module (FX panel).
        if (state.hasType(IDs::SOUNDMODULE))
            return std::make_unique<electrosynth::ParametersView>(state_, state_.params, name);
        return std::make_unique<electrosynth::FxModuleTemplateView>(state_, state_.params, name);
    }

private:
    //static constexpr double kFilterTypeTransitionSeconds = 0.005;
    //int currentFilterType_ = FiltTypeLowpass;
    //int filterTransitionSamples_ = 220;
};

#endif //ELECTROSYNTH_OSCILLATORMODULEPROCESSOR_H
