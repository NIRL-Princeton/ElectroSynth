#ifndef ELECTROSYNTH_STRINGCMODULEPROCESSOR_H
#define ELECTROSYNTH_STRINGCMODULEPROCESSOR_H

#include "StringCModule.h"
#include "../PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "ProcessorBase.h"

struct StringCParams : public LEAFParams<_tStringCModule>
{
    StringCParams(LEAF* leaf) : LEAFParams<_tStringCModule>(leaf)
    {
        add(dampFreq, decay, targetLevel, levelSmooth, levelStrength,
            pickupPoint, levelMode, rippleGain, rippleDelay, pluckPosition);
    }

    chowdsp::FloatParameter::Ptr envwatchparam {
        juce::ParameterID { "watch", 100 }, "watch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[StringCEventWatchFlag],
        [](float) {},
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr dampFreq {
        juce::ParameterID { "dampFreq", 100 }, "Damping Frequency",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringCDampFreq],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCDampFreq, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr decay {
        juce::ParameterID { "decay", 100 }, "Decay",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringCDecay],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCDecay, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr targetLevel {
        juce::ParameterID { "targetLevel", 100 }, "Target Level",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringCTargetLevel],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCTargetLevel, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr levelSmooth {
        juce::ParameterID { "levelSmooth", 100 }, "Level Smooth",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringCLevelSmooth],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCLevelSmooth, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr levelStrength {
        juce::ParameterID { "levelStrength", 100 }, "Level Strength",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringCLevelStrength],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCLevelStrength, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr pickupPoint {
        juce::ParameterID { "pickupPoint", 100 }, "Pickup Point",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.9f, all_params[StringCPickupPoint],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCPickupPoint, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr levelMode {
        juce::ParameterID { "levelMode", 100 }, "Level Mode",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f, 1.0f),
        1.0f, all_params[StringCLevelMode],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCLevelMode, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr rippleGain {
        juce::ParameterID { "rippleGain", 100 }, "Ripple Gain",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.0f, all_params[StringCRippleGain],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCRippleGain, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr rippleDelay {
        juce::ParameterID { "rippleDelay", 100 }, "Ripple Delay",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringCRippleDelay],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCRippleDelay, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr pluckPosition {
        juce::ParameterID { "pluckPosition", 100 }, "Pluck Position",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.8f, all_params[StringCPluckPosition],
        [this](float value) {
            for (auto module : modules)
                tStringCModule_setParameter(module, StringCPluckPosition, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
};

class StringCModuleProcessor : public ProcessorStateBase<PluginStateImpl_<StringCParams>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 2100; // 2100 cycles for string C oscillator processing
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    StringCModuleProcessor(electrosynth::SoundEngine* engine, const juce::ValueTree& state,
                           LEAF* leaf, juce::UndoManager* undoManager)
        : ProcessorStateBase(engine, leaf, state, undoManager) {}

    electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept override {
        return electrosynth::audio::makeProcessorDescriptor();
    }
    void process() override;
    void prepareToPlay(int, double) override {}
    void releaseResources() override {}
    std::unique_ptr<SynthSection> createEditor() override {
        return std::make_unique<electrosynth::ParametersView>(
            state_, state_.params,
            state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString());
    }

    chowdsp::ScopedCallbackList callbacks;
};

#endif
