//
// Created by Davis Polito on 11/19/24.
//

#ifndef ELECTROSYNTH_PROCESSORBASE_H
#define ELECTROSYNTH_PROCESSORBASE_H
#include "ModuleBase.h"
#include "ParameterView/ParametersView.h"
#include "PluginStateImpl_.h"
#include "leaf.h"
#include "sound_engine.h"

namespace electrosynth {
    class SoundEngine;
}
class ProcessorBase : public ModuleBase
{
public:
    explicit ProcessorBase(electrosynth::SoundEngine* engine, LEAF* leaf, const juce::ValueTree& tree, juce::UndoManager* um = nullptr)
        : ModuleBase(engine, leaf, tree) {}

    ~ProcessorBase() override = default;

    void tick() override {
        process();
    }

    virtual void process() = 0;
    virtual electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept = 0; // expose AudioNode
    virtual void getStateInformation (MemoryBlock &destData)=0;
    virtual void setStateInformation (const void *data, int sizeInBytes)=0;
};


template <typename PluginStateType>
class ProcessorStateBase : public ProcessorBase {
public :
    ProcessorStateBase(electrosynth::SoundEngine* engine,LEAF* leaf, const juce::ValueTree& tree, juce::UndoManager* um = nullptr)
    : ProcessorBase(engine,leaf, tree, um),
          state_(leaf,um)
    {
    if (!state.hasProperty(IDs::uuid))
        state.setProperty(IDs::uuid, int(state_.params.headers[0]->uniqueID), nullptr);
    const auto persistentUuid = state.getProperty(IDs::uuid).toString().getIntValue();
    if (persistentUuid > 0) {
        for (auto* header : state_.params.headers)
            if (header != nullptr)
                header->uniqueID = static_cast<uint32_t>(persistentUuid);
        if (leaf != nullptr)
            leaf->uuid = juce::jmax(leaf->uuid, static_cast<unsigned int>(persistentUuid));
    }
    name = state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString();
    procArray = &state_.params.headers;
    if(state.isValid())
        chowdsp::Serialization::deserialize<chowdsp::XMLSerializer>(state.createXml(),state_);
    applyParameterSetters(state_.params);
    ::prepareParameterSmoothers (state_.params, engine != nullptr ? engine->getSampleRate() : 48000.0);
    }
    void tick() override
    {
        processParameterSmoothers (state_.params);
        ProcessorBase::tick();
    }
    void prepareParameterSmoothers (double sampleRate) override
    {
        ::prepareParameterSmoothers (state_.params, sampleRate);
    }
    void setModuleSampleRate (double sampleRate) override
    {
        ::setModuleSampleRates (state_.params, static_cast<float> (sampleRate));
    }
    PluginStateType state_;
    void getStateInformation(MemoryBlock &destData) override {
        state_.serialize(destData);
    }
    void setStateInformation (const void *data, int sizeInBytes) override {
        state_.deserialize (juce::MemoryBlock { data, (size_t) sizeInBytes });
    }
};

#endif //ELECTROSYNTH_PROCESSORBASE_H
