//
// Created by Davis Polito on 7/11/25.
//

#ifndef VCAMODULEPROCESSOR_H
#define VCAMODULEPROCESSOR_H
#include "PluginStateImpl_.h"
#include "VCAModule.h"
#include "ParameterView/ParametersView.h"
#include "Identifiers.h"
#include "mapping.h"
#include "ProcessorBase.h"
#include <atomic>
#include <cstdint>

class SynthBase;

enum RoutingMode {
    Master = 1 << 0,
    Lane_1 = 1 << 1,
    Lane_2 = 1 << 2,
    Lane_3 = 1 << 3,
    No_Output = 1 << 4,
};

struct RoutingParams : public LEAFParams<_tVCAModule> {
    RoutingParams(LEAF *leaf) : LEAFParams(leaf) {

        add(gainparam, routing);
        int i= 0;
        for (auto& ptr : all_params[VCAParams::VCAAudioInput]) {
            *ptr = &audio_in[i++];

        }
    }

    chowdsp::GainDBParameter::Ptr gainparam{
        juce::ParameterID{"gain", 100},
        "Gain",
        chowdsp::ParamUtils::createNormalisableRange (-10000.f,12.f,0.f),
        0.f,
        all_params[VCAParams::VCAGain],
        [this](float val) {
            for (auto mod: modules)
                //mod->header.setterFunctions[VCAParams::VCAGain](mod, val);
                tVCAModule_setParameter(mod, VCAGain, val);
            //harmonic->range.interval = val;
            // DBG("amp [0 - 1] " + juce::String(val) + ".. .... stepped pitch actual " + juce::String(modules[0]->pStepped));
        }
    };

    chowdsp::EnumChoiceParameter<RoutingMode>::Ptr routing {
        juce::ParameterID{"reffundamental", 100},
                "RefFundamental",
                RoutingMode::Master,
                all_params[VCAParams::VCARouting],
                [this](float val) {
                    // for (auto mod: modules) {
                    //     //mod->setterFunctions[VCAParams::VCAGain](mod,val);
                    //     //harmonic->range.interval = val;
                    //     // DBG("amp [0 - 1] " + juce::String(val) + ".. .... stepped pitch actual " + juce::String(modules[0]->pStepped));
                    // }
                }
                    ,
                    std::initializer_list<std::pair<char, char> >{{'_', ' '}}
                };
    std::array<std::atomic<float>,MAX_NUM_VOICES> audio_in{0.f};
    };


class RoutingProcessor : public ProcessorStateBase<PluginStateImpl_<RoutingParams> > {
    public:
    RoutingProcessor(electrosynth::SoundEngine* engine, SynthBase* synthBase, const juce::ValueTree&, LEAF* leaf, juce::UndoManager *um);
    electrosynth::audio::NodeDescriptor getAudioNodeDescriptor() const noexcept override {
        return electrosynth::audio::makeSystemProcessorDescriptor();
    }
    void getNextAudioBlock(const juce::AudioSourceChannelInfo &bufferToFill) override {
    }

    void process() override {};

    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &);
    int getRoutingIndex() const noexcept;
    bool routesToNoOutput() const noexcept;

    void prepareToPlay(int samplesPerBlock, double sampleRate) override {
    };

    void releaseResources() override {
    }

    std::unique_ptr<SynthSection> createEditor() override;
    void synchronizeRoutingState() noexcept;
    std::uint64_t getInstanceId() const noexcept { return instance_id_; }
    chowdsp::ScopedCallbackList callbacks;
    // std::array<leaf::tAudioRouting,MAX_NUM_VOICES> audio_routings;
    int curr_lane = 0;
    juce::AudioBuffer<float> *audio_out = nullptr;
    SynthBase* synthBase_ = nullptr;

private:
    std::uint64_t instance_id_ = 0;
};

namespace routing_detail {
template <typename Processor>
std::unique_ptr<Processor> takeIfInstanceMatches(std::unique_ptr<Processor>& slot,
                                                  std::uint64_t expectedInstanceId) {
    if (slot == nullptr || slot->getInstanceId() != expectedInstanceId)
        return {};

    return std::move(slot);
}
}


#endif //VCAMODULEPROCESSOR_H
