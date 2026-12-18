//
// Created by Davis Polito on 1/27/25.
//

#ifndef ELECTORSYNTH_LFOMODULEPROCESSOR_H
#define ELECTORSYNTH_LFOMODULEPROCESSOR_H
#include "PluginStateImpl_.h"
#include "Identifiers.h"
#include "ModulatorBase.h"

struct LFOParamHolder : public LEAFParams<_tLFOModule>
{
    LFOParamHolder(LEAF* leaf) : LEAFParams(leaf)
    {
        add(rateParam, shapeParam, phaseParam, typeParam, lowOrHighParam, syncNoteOnParam);
    }

    std::function<void()> onCpuCycleCountChanged;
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
    // rate param
    chowdsp::FreqHzParameter::Ptr rateParam {
        juce::ParameterID { "rate", 100 },
        "Rate",
        chowdsp::ParamUtils::createNormalisableRange (0.0f,30.0f,2.f),
        2.0f,
        all_params[LFOParams::LFORateParam],
        [this] (float val) {
            for (auto mod: modules) tLFOModule_setParameter(mod,LFOParams::LFORateParam,val);
        }
    };

    // shape param
    chowdsp::FloatParameter::Ptr shapeParam {
        juce::ParameterID { "shape", 100 },
        "Shape",
        chowdsp::ParamUtils::createNormalisableRange (0.0f,1.f,0.5f),
        0.f,
        all_params[LFOParams::LFOShapeParam],
        [this] (float val) {
            for (auto mod: modules) tLFOModule_setParameter(mod,LFOParams::LFOShapeParam,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
    // phase param
    chowdsp::FloatParameter::Ptr phaseParam {
        juce::ParameterID { "phase", 100 },
        "Phase",
        chowdsp::ParamUtils::createNormalisableRange (0.0f,1.0f,0.5f),
        0.0f,
        all_params[LFOParams::LFOPhaseParam],
        [this] (float val) {
            for (auto mod: modules) tLFOModule_setParameter(mod,LFOParams::LFOPhaseParam,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
    // Release param
    chowdsp::ChoiceParameter::Ptr typeParam {
        juce::ParameterID { "oscType", 100 },
        "Waveform",
        all_params[LFOParams::LFOType],
        [this] (float val) {
            for (auto mod: modules)
                tLFOModule_setParameter(mod, LFOParams::LFOType, val);
            if (onCpuCycleCountChanged)
                onCpuCycleCountChanged();
        },
        juce::StringArray{"Sine/Triangle", "Saw/Square", "Sine", "Triangle", "SawUp", "SawDown", "Square"},
        0
    };

    // sync to note on param
    chowdsp::FloatParameter::Ptr lowOrHighParam {
        juce::ParameterID { "lowOrHigh", 100 },
        "Low or High",
        chowdsp::ParamUtils::createNormalisableRange (0.0f,1.f,0.5f, 1.f),
        0.f,
        all_params[LFOParams::LFOLowOrHighParam],
        [this] (float val) {
            for (auto mod: modules) tLFOModule_setParameter(mod,LFOParams::LFOLowOrHighParam,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };


    // sync to note on param
    chowdsp::FloatParameter::Ptr syncNoteOnParam {
        juce::ParameterID { "syncToNoteOn", 100 },
        "Sync To Note On",
        chowdsp::ParamUtils::createNormalisableRange (0.0f,1.f,0.5f, 1.f),
        0.f,
        all_params[LFOParams::LFOSyncNoteOnParam],
        [this] (float val) {
            for (auto mod: modules) tLFOModule_setParameter(mod,LFOParams::LFOSyncNoteOnParam,val);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

};

class LFOModuleProcessor: public ModulatorStateBase<PluginStateImpl_<LFOParamHolder >>
{
public:
    std::uint64_t getCpuCycleCount() const noexcept override {
        switch (state_.params.typeParam->getIndex()) {
            case 0:
                return 116;// Sine/Triangle
            case 1:
                return 85;// Saw/Square
            case 2:
                return 71;// Sine
            case 3:
                return 65;// Triangle
            case 4:
                return 80;// Saw Up
            case 5:
                return 81; // Saw Down
            case 6:
                return 72; // Pulse
            default:
                return 0;
        }
    }
    LFOModuleProcessor(electrosynth::SoundEngine* engine,juce::ValueTree&, LEAF* leaf,juce::UndoManager*);
    void getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill) override{};
    void prepareToPlay (int samplesPerBlock, double sampleRate ) override {}
    void releaseResources() override {}
    std::unique_ptr<SynthSection> createEditor() override
    {
        return std::make_unique<electrosynth::ParametersView>(state_, state_.params, state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString());
    }
    void process() override;

};

#endif //ELECTORSYNTH_LFOMODULEPROCESSOR_H
