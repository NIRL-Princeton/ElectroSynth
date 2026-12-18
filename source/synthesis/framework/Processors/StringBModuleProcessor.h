#ifndef ELECTROSYNTH_STRINGBMODULEPROCESSOR_H
#define ELECTROSYNTH_STRINGBMODULEPROCESSOR_H

#include "StringBModule.h"
#include "../PluginStateImpl_.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "ProcessorBase.h"

struct StringBParams : public LEAFParams<_tStringBModule>
{
    StringBParams(LEAF* leaf) : LEAFParams<_tStringBModule>(leaf)
    {
        add(dampFreq, decay, targetLevel, levelSmooth, levelStrength,
            pickupPoint, levelMode, rippleGain, rippleDelay, pluckPosition);
    }

    chowdsp::FloatParameter::Ptr envwatchparam {
        juce::ParameterID { "watch", 100 }, "watch",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        1.0f, all_params[StringBEventWatchFlag],
        [](float) {},
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr dampFreq {
        juce::ParameterID { "dampFreq", 100 }, "Damping Frequency",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringBDampFreq],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBDampFreq, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr decay {
        juce::ParameterID { "decay", 100 }, "Decay",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringBDecay],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBDecay, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr targetLevel {
        juce::ParameterID { "targetLevel", 100 }, "Target Level",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringBTargetLevel],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBTargetLevel, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr levelSmooth {
        juce::ParameterID { "levelSmooth", 100 }, "Level Smooth",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringBLevelSmooth],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBLevelSmooth, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr levelStrength {
        juce::ParameterID { "levelStrength", 100 }, "Level Strength",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringBLevelStrength],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBLevelStrength, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr pickupPoint {
        juce::ParameterID { "pickupPoint", 100 }, "Pickup Point",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.9f, all_params[StringBPickupPoint],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBPickupPoint, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr levelMode {
        juce::ParameterID { "levelMode", 100 }, "Level Mode",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f, 1.0f),
        1.0f, all_params[StringBLevelMode],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBLevelMode, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr rippleGain {
        juce::ParameterID { "rippleGain", 100 }, "Ripple Gain",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.0f, all_params[StringBRippleGain],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBRippleGain, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr rippleDelay {
        juce::ParameterID { "rippleDelay", 100 }, "Ripple Delay",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.5f, all_params[StringBRippleDelay],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBRippleDelay, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };

    chowdsp::FloatParameter::Ptr pluckPosition {
        juce::ParameterID { "pluckPosition", 100 }, "Pluck Position",
        chowdsp::ParamUtils::createNormalisableRange(0.0f, 1.0f, 0.5f),
        0.8f, all_params[StringBPluckPosition],
        [this](float value) {
            for (auto module : modules)
                tStringBModule_setParameter(module, StringBPluckPosition, value);
        },
        &chowdsp::ParamUtils::floatValToString,
        &chowdsp::ParamUtils::stringToFloatVal
    };
};

class StringBModuleProcessor : public ProcessorStateBase<PluginStateImpl_<StringBParams>>
{
public:
    static constexpr std::uint64_t kCpuCycleCount = 2100; // 2100 cycles for string B oscillator processing
    std::uint64_t getCpuCycleCount() const noexcept override { return kCpuCycleCount; }

    StringBModuleProcessor(electrosynth::SoundEngine* engine, const juce::ValueTree& state,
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
