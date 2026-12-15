//
// Created by Davis Polito on 11/19/24.
//

#ifndef ELECTROSYNTH_MODULATORBASE_H
#define ELECTROSYNTH_MODULATORBASE_H
#include "PluginStateImpl_.h"
#include "leaf.h"
#include "ParameterView/ParametersView.h"
#include "ModuleBase.h"
#include "sound_engine.h"

namespace electrosynth {
    class SoundEngine;
}

class ModulatorBase : public ModuleBase
{
public:
    explicit ModulatorBase( electrosynth::SoundEngine* engine,LEAF* leaf,juce::ValueTree& tree, juce::UndoManager* um = nullptr) :
        ModuleBase(engine, leaf, tree) {}

    ~ModulatorBase() override = default;

    electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept override {
        return electrosynth::audio::makeGeneratorDescriptor();
    }

    void tick() override {
        process();
    }

    virtual void process() = 0;
    virtual void getStateInformation (MemoryBlock &destData)=0;
    virtual void setStateInformation (const void *data, int sizeInBytes)=0;
};


template <typename PluginStateType>
class ModulatorStateBase : public ModulatorBase{
public :
    ModulatorStateBase(electrosynth::SoundEngine* engine, LEAF* leaf, juce::ValueTree& tree, juce::UndoManager* um = nullptr)
    : ModulatorBase(engine, leaf, tree, um),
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
        ModulatorBase::tick();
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

#endif //ELECTROSYNTH_MODULATORBASE_H
