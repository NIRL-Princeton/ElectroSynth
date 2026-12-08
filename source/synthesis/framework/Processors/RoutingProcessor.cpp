//
// Created by Davis Polito on 7/11/25.
//

#include "RoutingProcessor.h"
#include "ParameterView/RoutingView.h"
#include "mapping.h"
#include "synth_base.h"
#include "sound_engine.h"

namespace {
std::atomic<std::uint64_t> nextRoutingProcessorInstanceId{1};
}

RoutingProcessor::RoutingProcessor(electrosynth::SoundEngine *engine, SynthBase* synthBase, const juce::ValueTree &v, LEAF *leaf,juce::UndoManager * um)
: ProcessorStateBase(engine,leaf,v,um),
  instance_id_(nextRoutingProcessorInstanceId.fetch_add(1, std::memory_order_relaxed)) {
    synthBase_ = synthBase;

        callbacks += {
                state_.addParameterListener (*state_.params.routing, chowdsp::ParameterListenerThread::MessageThread,
                    [this] {
                    if (this->engine == nullptr)
                        return;
                    synchronizeRoutingState();
                    if (synthBase_ != nullptr)
                        synthBase_->markModuleGraphTopologyDirty();
                    // for (auto mod: state_.params.modules) {
                    //     mod->setterFunctions[OscParams::OscType](mod,val);
                    //     mod->setterFunctions[OscParams::OscShapeParam](mod->theOsc, *mod->params[OscShapeParam]);
                    // //also need to update the shape since the new oscillator type will default to its initial shape instead
                    // }

                    // engine

                })
            };
    synchronizeRoutingState();
}

std::unique_ptr<SynthSection> RoutingProcessor::createEditor() {
    return std::make_unique<RoutingView>(state_, state_.params,
        state.getProperty(IDs::type).toString() + state.getProperty(IDs::uuid).toString());
}

int RoutingProcessor::getRoutingIndex() const noexcept {
    if (state_.params.routing == nullptr)
        return 0;

    return state_.params.routing->getIndex();
}

bool RoutingProcessor::routesToNoOutput() const noexcept {
    return state_.params.routing != nullptr && state_.params.routing->get() == RoutingMode::No_Output;
}

void RoutingProcessor::synchronizeRoutingState() noexcept {
    if (engine == nullptr)
        return;

    curr_lane = getRoutingIndex();
    audio_out = juce::isPositiveAndBelow(curr_lane, static_cast<int>(engine->temp_fx_buffers.size()))
        ? &engine->temp_fx_buffers[static_cast<std::size_t>(curr_lane)]
        : nullptr;
}

void RoutingProcessor::processBlock(juce::AudioBuffer<float> & buffer, juce::MidiBuffer &) {
    if (audio_out == nullptr)
        return;

    state_.getParameterListeners().callAudioThreadBroadcasters();
    int numSamples = buffer.getNumSamples();
    //buffer.clear();

    //    auto* samplesL = buffer.getReadPointer(0);

    for (int v = 0; v < engine->voiceHandler.numVoicesActive; v++) {
        auto* inL = buffer.getWritePointer(v*2);
        auto* inR = buffer.getWritePointer(v * 2 + 1);

        auto* outL = audio_out->getWritePointer(v*2);
        auto* outR = audio_out->getWritePointer(v * 2 + 1);
        for (int i = 0; i < numSamples; i++)
        {
            tVCAModule_tick(state_.params.modules[v]);
            outL[i] += state_.params.modules[v]->header.outputs[0];
            outR[i] = outL[i];
        }
    }
}
