/* Copyright 2013-2019 Matt Tytel
*
* vital is free software: you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation, either version 3 of the License, or
* (at your option) any later version.
*
* vital is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with vital.  If not, see <http://www.gnu.org/licenses/>.
*/
#include "RoutingProcessor.h"

#include "synth_base.h"
#include "synth_gui_interface.h"
#include "melatonin_audio_sparklines/melatonin_audio_sparklines.h"

#include "startup.h"
#include "../synthesis/synth_engine/sound_engine.h"

#include "Identifiers.h"
#include "load_save.h"
#include "SimpleOscModule.h"
#include "Modulators/ModulatorBase.h"
#include "ModulationWrapper.h"
#include "Processors/ProcessorBase.h"
#include <chowdsp_dsp_data_structures/chowdsp_dsp_data_structures.h>

#include "MasterVoiceProcessor.h"
#include "parameterArrays.h"
#include "Modulators/EnvModuleProcessor.h"
#include "EffectList.h"
#include "EffectOrderPlacement.h"
#include <algorithm>
#include <iterator>

namespace {
const juce::Identifier masterVolumeProperty{"master_volume"};
}

SynthBase::SynthBase(AudioDeviceManager *deviceManager) : tree(ValueTree(IDs::ELECTROSYNTH)), manager(deviceManager) {
    //tree.setProperty(masterVolumeProperty, 1.0f, nullptr);
    setMasterVolume(0.6f);
    tree.addChild(juce::ValueTree{IDs::CHAINS}, -1, nullptr);
    tree.addChild(juce::ValueTree{IDs::MODULATORS}, -1, nullptr);
    juce::ValueTree effect1{IDs::EFFECTS};
    effect1.setProperty(IDs::effect_lane,0,nullptr);
    juce::ValueTree effect2{IDs::EFFECTS};
    effect2.setProperty(IDs::effect_lane,1,nullptr);
    juce::ValueTree effect3{IDs::EFFECTS};
    effect3.setProperty(IDs::effect_lane,2,nullptr);
    tree.addChild(effect1, -1, nullptr);
    tree.addChild(effect2, -1, nullptr);
    tree.addChild(effect3, -1, nullptr);
    processors_ = std::make_unique<ChainList<ProcessorBase> >(this,tree.getChildWithName(IDs::CHAINS));
    modulators_ = std::make_unique<ModuleList<ModulatorBase> >(this,tree.getChildWithName(IDs::MODULATORS));
    effects_0 = std::make_unique<EffectList >(this,tree.getChildWithProperty(IDs::effect_lane,0),0);
    effects_1 = std::make_unique<EffectList >(this,tree.getChildWithProperty(IDs::effect_lane,1),1);
    effects_2 = std::make_unique<EffectList >(this,tree.getChildWithProperty(IDs::effect_lane,2),2);
    self_reference_ = std::make_shared<SynthBase *>();
    *self_reference_ = this;

    engine_ = std::make_unique<electrosynth::SoundEngine>(um);
    engine_->registerEffectLaneNodeId(0, effects_0->getNodeId());
    engine_->registerEffectLaneNodeId(1, effects_1->getNodeId());
    engine_->registerEffectLaneNodeId(2, effects_2->getNodeId());
    engine_->setEffectLaneOutputSettings(0, effects_0->isMuted(), effects_0->isPreVca());
    engine_->setEffectLaneOutputSettings(1, effects_1->isMuted(), effects_1->isPreVca());
    engine_->setEffectLaneOutputSettings(2, effects_2->isMuted(), effects_2->isPreVca());

    mod_connections_.reserve(electrosynth::kMaxConnections);

    keyboard_state_ = std::make_unique<MidiKeyboardState>();
    ValueTree v;
    midi_manager_ = std::make_unique<MidiManager>(this->getEngine(), keyboard_state_.get(), manager, v, this);

    last_played_note_ = 0.0f;
    last_num_pressed_ = 0;

    Startup::doStartupChecks();

    tree.appendChild(engine_->MasterVoiceEnvelopeProcessor->state, nullptr);
    tree.addListener(this);
    startTimerHz(60);
}

void SynthBase::setMasterVolume(float volume) {
    const float clampedVolume = juce::jlimit(0.0f, 1.0f, volume);
    master_volume_.store(clampedVolume, std::memory_order_relaxed);
    tree.setProperty(masterVolumeProperty, clampedVolume, nullptr);
}

SynthBase::~SynthBase() {
    stopTimer();
    tree.removeListener(this);
    processors_.reset();
    modulators_.reset();
}

LEAF *SynthBase::getLeaf() {
    return &engine_->leaf;
}

//void SynthBase::valueChanged(const std::string& name, float value) {
//
//}
//
//void SynthBase::valueChangedInternal(const std::string& name, float value) {
//  valueChanged(name, value);
//  setValueNotifyHost(name, value);
//}

//void SynthBase::valueChangedThroughMidi(const std::string& name, float value) {
//
//  ValueChangedCallback* callback = new ValueChangedCallback(self_reference_, name, value);
//  setValueNotifyHost(name, value);
//  callback->post();
//}

void SynthBase::pitchWheelMidiChanged(float value) {
    ValueChangedCallback *callback = new ValueChangedCallback(self_reference_, "pitch_wheel", value);
    callback->post();
}

void SynthBase::modWheelMidiChanged(float value) {
    ValueChangedCallback *callback = new ValueChangedCallback(self_reference_, "mod_wheel", value);
    callback->post();
}

void SynthBase::pitchWheelGuiChanged(float value) {
    engine_->setZonedPitchWheel(value, 0, electrosynth::kNumMidiChannels - 1);
}

void SynthBase::modWheelGuiChanged(float value) {
    //engine_->setModWheelAllChannels(value);
}

void SynthBase::presetChangedThroughMidi(File preset) {
    SynthGuiInterface *gui_interface = getGuiInterface();
    if (gui_interface) {
        gui_interface->updateFullGui();
        gui_interface->notifyFresh();
    }
}

//
//void SynthBase::valueChangedExternal(const std::string& name, float value) {
//  valueChanged(name, value);
//  if (name == "mod_wheel")
//    engine_->setModWheelAllChannels(value);
//  else if (name == "pitch_wheel")
//    engine_->setZonedPitchWheel(value, 0, electrosynth::kNumMidiChannels - 1);
//
//  ValueChangedCallback* callback = new ValueChangedCallback(self_reference_, name, value);
//  callback->post();
//}


int SynthBase::getNumModulations(const std::string &destination) {
    int connections = 0;
    for (electrosynth::Connection *connection: mod_connections_) {
        if (connection->destination_name == destination)
            connections++;
    }
    return connections;
}


void SynthBase::initEngine() {
    checkOversampling();
}


void SynthBase::setMpeEnabled(bool enabled) {
    midi_manager_->setMpeEnabled(enabled);
}
void SynthBase::removeEffect(ProcessorBase *processor, int lane) {
    if (engine_ == nullptr || processor == nullptr) return;
    juce::ScopedLock sl(getCriticalSection());

    if (lane < 0 || lane >= static_cast<int>(engine_->effects.size()))
        return; // invalid lane index

    disconnectModulationsForModule(processor);

    auto& effectLane = engine_->effects[lane];
    auto it = std::find_if(effectLane.begin(), effectLane.end(),
                               [processor](const auto& ptr){
                                   return ptr.get() == processor;
                               });
        if (it != effectLane.end()) {
            engine_->eventListeners.remove(processor->procArray);
            // Transfer ownership out before erasing
            std::unique_ptr<ProcessorBase> released = std::move(*it);
            *effectLane.erase(it);
            engine_->unregisterModule(released.get());
            // Create task as a std::function
            DeleteThreadAction task = [ptr = std::move(released)]() mutable {
                ptr.reset(); // optional; unique_ptr will go out of scope
            };

            // Try enqueue
            if (!processorDeleteQueue.try_enqueue(std::move(task))) {
                jassertfalse;
            }

            moduleGraphTopologyDirty_ = true;

            return;

    }
}
void SynthBase::removeProcessor(ProcessorBase *processor) {
    if (engine_ == nullptr) return;
    disconnectModulationsForModule(processor);

    for (auto &chain: engine_->processors) {
        auto it = std::find_if(chain.begin(), chain.end(),
                               [&](const std::unique_ptr<ProcessorBase> &proc) {
                                   return proc.get() == processor;
                               });

        if (it != chain.end())
        {
            auto* chainPtr = &chain;     // pointer to the actual chain object
            auto* target   = processor;  // raw pointer identity

            auto task_ = [this, chainPtr, target]() mutable
            {
                // Re-find inside the task (DO NOT capture iterators)
                auto it2 = std::find_if(chainPtr->begin(), chainPtr->end(),
                                        [&](const auto& up) { return up.get() == target; });

                if (it2 == chainPtr->end())
                    return; // already removed

                engine_->eventListeners.remove(target->procArray);
                // Move out then erase (correct order)
                auto released = std::move(*it2);
                it2->reset(); // leave empty slot; size unchanged
                engine_->unregisterModule(released.get());
                // IMPORTANT: this next part only works if DeleteThreadAction is move-only.
                // If DeleteThreadAction is std::function<void()>, this will NOT compile.
                DeleteThreadAction del = [ptr = std::move(released)]() mutable {
                    ptr.reset();
                };

                if (!processorDeleteQueue.try_enqueue(std::move(del)))
                    jassertfalse;
            };

            processorInitQueue.enqueue(std::move(task_));
            moduleGraphTopologyDirty_ = true;
            return;
        }
    }
}

void SynthBase::removeProcessor(ModulatorBase *processor) {
    if (engine_ == nullptr || processor == nullptr) return;
    disconnectModulationsForModule(processor);

    for (auto &chain: engine_->modSources) {
        auto it = std::find_if(chain.begin(), chain.end(),
                               [&](const std::unique_ptr<ModulatorBase> &proc) {
                                   return proc.get() == processor;
                               });

        if (it != chain.end())
        {
            auto* chainPtr = &chain;     // pointer to the actual chain object
            auto* target   = processor;  // raw pointer identity

            auto task_ = [this, chainPtr, target]() mutable
            {
                // Re-find inside the task (DO NOT capture iterators)
                auto it2 = std::find_if(chainPtr->begin(), chainPtr->end(),
                                        [&](const auto& up) { return up.get() == target; });

                if (it2 == chainPtr->end())
                    return; // already removed

                engine_->eventListeners.remove(target->procArray);
                auto released = std::move(*it2);
                it2->reset(); // leave empty slot; size unchanged
                engine_->unregisterModule(released.get());

                // IMPORTANT: this next part only works if DeleteThreadAction is move-only.
                // If DeleteThreadAction is std::function<void()>, this will NOT compile.
                DeleteThreadAction del = [ptr = std::move(released)]() mutable {
                    ptr.reset();
                };

                if (!processorDeleteQueue.try_enqueue(std::move(del)))
                    jassertfalse;
            };

            processorInitQueue.enqueue(std::move(task_));
            return;
        }

    }
}

void SynthBase::removeChainRouting(RoutingProcessor *processor) {

    if (engine_ == nullptr) return;

    auto& post = engine_->chainPostGain;
    auto it = std::find_if(post.begin(), post.end(),
                           [&](const std::unique_ptr<RoutingProcessor>& p)
                           {
                               return p.get() == processor;
                           });

    if (it == post.end())
        return;
    const size_t idx = static_cast<size_t>(std::distance(post.begin(), it));

    auto* postPtr = &engine_->chainPostGain;
    const auto targetInstanceId = processor->getInstanceId();

    auto task_ = [this, postPtr, idx, targetInstanceId]() mutable

    {
        if (idx >= postPtr->size())
            return;

        auto released = routing_detail::takeIfInstanceMatches((*postPtr)[idx], targetInstanceId);
        if (released == nullptr)
            return;

        engine_->unregisterModule(released.get());
        DeleteThreadAction del = [ptr = std::move(released)]() mutable { ptr.reset(); };

        if (!processorDeleteQueue.try_enqueue(std::move(del)))
            jassertfalse;
    };

        processorInitQueue.enqueue(std::move(task_));
}



void SynthBase::addChainRouting(std::unique_ptr<RoutingProcessor> processor, int chain_index) {
    juce::ScopedLock sl(getCriticalSection());
    processor->prepareToPlay(engine_->getSampleRate(), engine_->getBufferSize());

    engine_->chainPostGain[chain_index]=std::move(processor);
    moduleGraphTopologyDirty_ = true;
}

void SynthBase::addProcessor(std::unique_ptr<ProcessorBase> processor, int chain_index) {
    juce::ScopedLock sl(getCriticalSection());
    processor->prepareToPlay(engine_->getSampleRate(), engine_->getBufferSize());
    auto proc0 = processor->procArray[0];
    std::atomic<float> *watchParameter = (proc0[0])->params[EVENT_WATCH_INDEX];

    engine_->eventListeners.add(processor->procArray,
                                watchParameter->load(std::memory_order_relaxed) == 1.0f);
    engine_->registerModule(processor.get());
    engine_->processors[chain_index].push_back(std::move(processor));
    engine_->registerModulePlacement(engine_->processors[chain_index].back().get(),
                                     electrosynth::ModuleGraph::NodeKind::AudioModule,
                                     chain_index,
                                     static_cast<int>(engine_->processors[chain_index].size() - 1),
                                     false,
                                     true);
    moduleGraphTopologyDirty_ = true;
}
void SynthBase::addEffect(std::unique_ptr<ProcessorBase> processor, int lane) {
    juce::ScopedLock sl(getCriticalSection());
    processor->prepareToPlay(engine_->getSampleRate(), engine_->getBufferSize());
    auto proc0 = processor->procArray[0];
    std::atomic<float> *watchParameter = (proc0[0])->params[EVENT_WATCH_INDEX];

    engine_->eventListeners.add(processor->procArray,
                                watchParameter->load(std::memory_order_relaxed) == 1.0f);
    engine_->registerModule(processor.get());
    engine_->effects[lane].push_back(std::move(processor));
    engine_->registerModulePlacement(engine_->effects[lane].back().get(),
                                     electrosynth::ModuleGraph::NodeKind::AudioModule,
                                     lane,
                                     static_cast<int>(engine_->effects[lane].size() - 1),
                                     true,
                                     false);
    moduleGraphTopologyDirty_ = true;
}

void SynthBase::submitEffectOrder(int lane, ProcessorBase* movedProcessor, ProcessorBase* nextProcessor) {
    if (movedProcessor == nullptr)
        return;

    EffectOrderCommand command {
        lane,
        -1,
        movedProcessor,
        nextProcessor,
        nextEffectOrderGeneration_++
    };

    if (!pendingEffectOrderCommands_.empty() || !effectOrderQueue_.try_enqueue(command))
        pendingEffectOrderCommands_.push_back(command);
}

void SynthBase::submitEffectMove(int sourceLane, int targetLane,
                                 ProcessorBase* movedProcessor,
                                 ProcessorBase* nextProcessor) {
    if (movedProcessor == nullptr || sourceLane == targetLane)
        return;

    EffectOrderCommand command {
        sourceLane,
        targetLane,
        movedProcessor,
        nextProcessor,
        nextEffectOrderGeneration_++
    };
    if (!pendingEffectOrderCommands_.empty() || !effectOrderQueue_.try_enqueue(command))
        pendingEffectOrderCommands_.push_back(command);
}

void SynthBase::registerEffectList(EffectList* effectList) {
    if (effectList == nullptr)
        return;

    if (std::find(registeredEffectLists_.begin(), registeredEffectLists_.end(), effectList) == registeredEffectLists_.end())
        registeredEffectLists_.push_back(effectList);
}

void SynthBase::unregisterEffectList(EffectList* effectList) {
    registeredEffectLists_.erase(
        std::remove(registeredEffectLists_.begin(), registeredEffectLists_.end(), effectList),
        registeredEffectLists_.end());
}

void SynthBase::flushPendingEffectOrderCommands() {
    while (!pendingEffectOrderCommands_.empty()) {
        if (!effectOrderQueue_.try_enqueue(pendingEffectOrderCommands_.front()))
            break;
        pendingEffectOrderCommands_.pop_front();
    }
}

void SynthBase::reconcileEffectOrders() {
    for (auto* effectList : registeredEffectLists_)
        if (effectList != nullptr)
            effectList->publishCurrentOrder();
}

bool SynthBase::applyEffectOrderCommand(const EffectOrderCommand& command) {
    if (engine_ == nullptr || command.lane < 0 || command.lane >= static_cast<int>(engine_->effects.size()))
        return false;

    auto& effectLane = engine_->effects[static_cast<std::size_t>(command.lane)];
    if (command.targetLane >= 0) {
        if (command.targetLane >= static_cast<int>(engine_->effects.size())
            || command.targetLane == command.lane)
            return false;

        auto moved = std::find_if(effectLane.begin(), effectLane.end(),
                                  [&command](const auto& processor) {
                                      return processor.get() == command.movedProcessor;
                                  });
        auto& targetLane = engine_->effects[static_cast<std::size_t>(command.targetLane)];
        auto insertion = command.nextProcessor == nullptr
                           ? targetLane.end()
                           : std::find_if(targetLane.begin(), targetLane.end(),
                                          [&command](const auto& processor) {
                                              return processor.get() == command.nextProcessor;
                                          });
        if (moved == effectLane.end()
            || (command.nextProcessor != nullptr && insertion == targetLane.end()))
            return false;

        auto ownedProcessor = std::move(*moved);
        effectLane.erase(moved);
        targetLane.insert(insertion, std::move(ownedProcessor));
        moduleGraphTopologyDirty_ = true;
        return true;
    }

    const bool applied = electrosynth::effect_order::placeBefore(
               effectLane, command.movedProcessor, command.nextProcessor)
           == electrosynth::effect_order::PlacementResult::applied;

    if (applied)
        moduleGraphTopologyDirty_ = true;

    return applied;
}

void SynthBase::completeEffectOrderCommand(const EffectOrderCommand& command) {
    const auto applied = applyEffectOrderCommand(command);
    if (applied) {
        lastAdoptedEffectOrderGeneration_.store(command.generation, std::memory_order_release);
    } else {
        rejectedEffectOrderCommandCount_.fetch_add(1, std::memory_order_relaxed);
        effectOrderReconciliationRequested_.store(true, std::memory_order_release);
    }
}

void SynthBase::drainProcessorInitQueue()
{
    AudioThreadAction action;
    bool drainedProcessorInitQueue = false;
    while (processorInitQueue.try_dequeue(action))
    {
        action();
        drainedProcessorInitQueue = true;
    }
    if (drainedProcessorInitQueue)
        moduleGraphTopologyDirty_ = true;
}


void SynthBase::drainEffectOrderQueue() {
    if (engine_ == nullptr)
        return;

    if (!activeEffectOrderCommand_.has_value()) {
        EffectOrderCommand nextCommand;
        if (deferredEffectOrderCommand_.has_value()) {
            nextCommand = *deferredEffectOrderCommand_;
            deferredEffectOrderCommand_.reset();
        } else if (!effectOrderQueue_.try_dequeue(nextCommand)) {
            return;
        }

        if (nextCommand.lane < 0
            || nextCommand.lane >= static_cast<int>(engine_->effects.size())) {
            completeEffectOrderCommand(nextCommand);
            return;
        }

        activeEffectOrderCommand_ = nextCommand;
        engine_->beginEffectLaneFadeOut(nextCommand.lane);
        if (nextCommand.targetLane >= 0)
            engine_->beginEffectLaneFadeOut(nextCommand.targetLane);
        return;
    }

    const auto transitionLane = activeEffectOrderCommand_->lane;
    const int targetTransitionLane = activeEffectOrderCommand_->targetLane;
    if (!engine_->isEffectLaneSilent(transitionLane)
        || (targetTransitionLane >= 0
            && !engine_->isEffectLaneSilent(targetTransitionLane)))
        return;

    completeEffectOrderCommand(*activeEffectOrderCommand_);

    EffectOrderCommand nextCommand;
    if (targetTransitionLane < 0) {
        while (effectOrderQueue_.try_dequeue(nextCommand)) {
            if (nextCommand.lane != transitionLane || nextCommand.targetLane >= 0) {
                deferredEffectOrderCommand_ = nextCommand;
                break;
            }
            completeEffectOrderCommand(nextCommand);
        }
    }

    activeEffectOrderCommand_.reset();
    engine_->beginEffectLaneFadeIn(transitionLane);
    if (targetTransitionLane >= 0)
        engine_->beginEffectLaneFadeIn(targetTransitionLane);
}

void SynthBase::addModulationSource(std::unique_ptr<ModulatorBase> modulationSource, int voice_index) {
    juce::ScopedLock sl(getCriticalSection());
    modulationSource->prepareToPlay(engine_->getBufferSize(), engine_->getSampleRate());

    ModuleHeader* proc0 = modulationSource->procArray->at(0);//[0];
    std::atomic<float> *watchParameter = (proc0)->params[EVENT_WATCH_INDEX];

    engine_->eventListeners.add(modulationSource->procArray,
                                watchParameter->load(std::memory_order_relaxed) == 1.0f);
    engine_->registerModule(modulationSource.get());
    engine_->modSources[voice_index].push_back(std::move(modulationSource));
    engine_->registerModulePlacement(engine_->modSources[voice_index].back().get(),
                                     electrosynth::ModuleGraph::NodeKind::Modulator,
                                     voice_index,
                                     static_cast<int>(engine_->modSources[voice_index].size() - 1),
                                     false,
                                     false);
    moduleGraphTopologyDirty_ = true;
}

void SynthBase::synchronizeModuleStates() {
    for (auto chain : tree.getChildWithName(IDs::CHAINS))
        chain.setProperty(IDs::sync, 1, nullptr);

    if (processors_ != nullptr) {
        for (auto* chain : processors_->objects) {
            if (chain == nullptr || chain->router_ == nullptr)
                continue;

            juce::MemoryBlock data;
            chain->router_->getStateInformation(data);
            auto xml = juce::parseXML(data.toString());
            if (xml == nullptr || !chain->state.isValid())
                continue;

            const auto uuid = chain->state.getProperty(IDs::uuid);
            const auto type = chain->state.getProperty(IDs::type);
            const auto nodeId = chain->state.getProperty(IDs::nodeID);
            chain->state.copyPropertiesFrom(juce::ValueTree::fromXml(*xml), nullptr);
            chain->state.setProperty(IDs::type, type, nullptr);
            chain->state.setProperty(IDs::uuid, uuid, nullptr);
            chain->state.setProperty(IDs::nodeID, nodeId, nullptr);
        }
    }

    tree.getChildWithName(IDs::MODULATORS).setProperty(IDs::sync, 1, nullptr);
    for (auto effects : tree)
        if (effects.hasType(IDs::EFFECTS))
            effects.setProperty(IDs::sync, 1, nullptr);

    if (engine_ == nullptr || engine_->MasterVoiceEnvelopeProcessor == nullptr)
        return;

    juce::MemoryBlock data;
    engine_->MasterVoiceEnvelopeProcessor->getStateInformation(data);
    auto xml = juce::parseXML(data.toString());
    auto& masterState = engine_->MasterVoiceEnvelopeProcessor->state;
    if (masterState.isValid() && xml != nullptr) {
        const auto uuid = masterState.getProperty(IDs::uuid);
        const auto type = masterState.getProperty(IDs::type);
        const auto nodeId = masterState.getProperty(IDs::nodeID);
        masterState.copyPropertiesFrom(juce::ValueTree::fromXml(*xml), nullptr);
        masterState.setProperty(IDs::type, type, nullptr);
        masterState.setProperty(IDs::uuid, uuid, nullptr);
        masterState.setProperty(IDs::nodeID, nodeId, nullptr);
    }
}

juce::ValueTree SynthBase::createStateSnapshot() {
    juce::ScopedLock lock(getCriticalSection());
    synchronizeModuleStates();
    auto snapshot = tree.createCopy();

    auto connectionsState = snapshot.getChildWithName(IDs::GRAPH_CONNECTIONS);
    if (connectionsState.isValid())
        snapshot.removeChild(connectionsState, nullptr);
    connectionsState = juce::ValueTree(IDs::GRAPH_CONNECTIONS);

    if (engine_ != nullptr) {
        for (const auto& connection : engine_->getConnections()) {
            if (connection.topologyDerived)
                continue;

            juce::ValueTree savedConnection(IDs::GRAPH_CONNECTION);
            savedConnection.setProperty(IDs::connection_id, connection.id, nullptr);
            savedConnection.setProperty(IDs::connection_type, static_cast<int>(connection.type), nullptr);
            savedConnection.setProperty(IDs::source_type, static_cast<int>(connection.source.type), nullptr);
            savedConnection.setProperty(IDs::source_node, connection.source.nodeId, nullptr);
            savedConnection.setProperty(IDs::source_endpoint, connection.source.endpointId, nullptr);
            savedConnection.setProperty(IDs::destination_type, static_cast<int>(connection.destination.type), nullptr);
            savedConnection.setProperty(IDs::destination_node, connection.destination.nodeId, nullptr);
            savedConnection.setProperty(IDs::destination_endpoint, connection.destination.endpointId, nullptr);
            savedConnection.setProperty(IDs::destination_slot, connection.destinationSlot, nullptr);
            savedConnection.setProperty(IDs::amount, connection.amount, nullptr);
            savedConnection.setProperty(IDs::bipolar, connection.bipolar, nullptr);
            savedConnection.setProperty(IDs::bypass, connection.bypass, nullptr);
            savedConnection.setProperty(IDs::stereo, connection.stereo, nullptr);
            connectionsState.addChild(savedConnection, -1, nullptr);
        }
    }

    snapshot.addChild(connectionsState, -1, nullptr);
    for (const auto& [key, value] : save_info_)
        snapshot.setProperty(juce::Identifier(key), value, nullptr);
    return snapshot;
}

bool SynthBase::restorePendingGraphConnections() {
    if (engine_ == nullptr)
        return pendingGraphConnections_.empty();

    bool success = true;
    for (const auto& connection : pendingGraphConnections_) {
        if (!engine_->connectGraphConnection(connection)) {
            DBG("Could not restore graph connection: " + connection.id);
            success = false;
        }
    }
    pendingGraphConnections_.clear();
    return success;
}

bool SynthBase::loadState(const juce::ValueTree& state) {
    if (!state.isValid() || !state.hasType(IDs::ELECTROSYNTH))
        return false;

    const auto savedState = state.createCopy();
    pendingGraphConnections_.clear();
    const auto connectionsState = savedState.getChildWithName(IDs::GRAPH_CONNECTIONS);
    for (const auto savedConnection : connectionsState) {
        const auto type = static_cast<int>(savedConnection.getProperty(IDs::connection_type, -1));
        const auto sourceType = static_cast<int>(savedConnection.getProperty(IDs::source_type, -1));
        const auto destinationType = static_cast<int>(savedConnection.getProperty(IDs::destination_type, -1));
        if ((type != static_cast<int>(electrosynth::ConnectionType::Modulation)
             && type != static_cast<int>(electrosynth::ConnectionType::Audio))
            || (sourceType != static_cast<int>(electrosynth::ConnectionType::Modulation)
                && sourceType != static_cast<int>(electrosynth::ConnectionType::Audio))
            || (destinationType != static_cast<int>(electrosynth::ConnectionType::Modulation)
                && destinationType != static_cast<int>(electrosynth::ConnectionType::Audio)))
            continue;

        electrosynth::ConnectionRecord connection;
        connection.id = savedConnection.getProperty(IDs::connection_id).toString();
        connection.type = static_cast<electrosynth::ConnectionType>(type);
        connection.source = {
            .type = static_cast<electrosynth::ConnectionType>(sourceType),
            .nodeId = savedConnection.getProperty(IDs::source_node).toString(),
            .endpointId = savedConnection.getProperty(IDs::source_endpoint).toString(),
            .direction = electrosynth::EndpointType::Source
        };
        connection.destination = {
            .type = static_cast<electrosynth::ConnectionType>(destinationType),
            .nodeId = savedConnection.getProperty(IDs::destination_node).toString(),
            .endpointId = savedConnection.getProperty(IDs::destination_endpoint).toString(),
            .direction = electrosynth::EndpointType::Destination
        };
        connection.destinationSlot = savedConnection.getProperty(IDs::destination_slot, -1);
        connection.amount = savedConnection.getProperty(IDs::amount, 1.0f);
        connection.bipolar = savedConnection.getProperty(IDs::bipolar, false);
        connection.bypass = savedConnection.getProperty(IDs::bypass, false);
        connection.stereo = savedConnection.getProperty(IDs::stereo, false);
        if (connection.isValid())
            pendingGraphConnections_.push_back(std::move(connection));
    }

    pauseProcessing(true);
    if (engine_ != nullptr) {
        engine_->allSoundsOff();
        const auto existingConnections = engine_->getConnections();
        for (const auto& connection : existingConnections)
            engine_->disconnectGraphConnection(connection.id);
    }

    tree.copyPropertiesFrom(savedState, nullptr);

    auto copyContainer = [] (juce::ValueTree destination,
                             const juce::ValueTree& source) {
        if (destination.isValid() && source.isValid())
            destination.copyPropertiesAndChildrenFrom(source, nullptr);
    };

    const auto currentChains = tree.getChildWithName(IDs::CHAINS);
    const auto savedChains = savedState.getChildWithName(IDs::CHAINS);
    copyContainer(currentChains, savedChains);
    for (int i = 0; i < currentChains.getNumChildren(); ++i) {
        auto currentChain = currentChains.getChild(i);
        const auto savedChain = savedChains.getChild(i);
        if (!savedChain.isValid())
            break;

        if (processors_ != nullptr) {
            for (auto* chain : processors_->objects) {
                if (chain != nullptr && chain->state == currentChain && chain->router_ != nullptr) {
                    juce::MemoryBlock routerData;
                    chain->router_->getStateInformation(routerData);
                    if (auto routerXml = juce::parseXML(routerData.toString())) {
                        auto routerState = juce::ValueTree::fromXml(*routerXml);
                        for (int propertyIndex = 0;
                             propertyIndex < currentChain.getNumProperties();
                             ++propertyIndex) {
                            const auto propertyName = currentChain.getPropertyName(propertyIndex);
                            if (routerState.hasProperty(propertyName))
                                routerState.setProperty(propertyName,
                                                        currentChain.getProperty(propertyName),
                                                        nullptr);
                        }

                        if (auto restoredRouterXml = routerState.createXml())
                            chowdsp::Serialization::deserialize<chowdsp::XMLSerializer>(
                                std::move(restoredRouterXml), chain->router_->state_);
                        chain->router_->synchronizeRoutingState();
                    }
                    break;
                }
            }
        }
    }
    copyContainer(tree.getChildWithName(IDs::MODULATORS),
                  savedState.getChildWithName(IDs::MODULATORS));

    for (int lane = 0; lane < 3; ++lane) {
        auto currentLane = tree.getChildWithProperty(IDs::effect_lane, lane);
        auto savedLane = savedState.getChildWithProperty(IDs::effect_lane, lane);
        copyContainer(currentLane, savedLane);
        if (currentLane.isValid() && engine_ != nullptr)
            engine_->registerEffectLaneNodeId(lane, currentLane.getProperty(IDs::nodeID).toString());
    }

    auto currentMasterState = tree.getChildWithProperty(IDs::name, "master_voice");
    const auto savedMasterState = savedState.getChildWithProperty(IDs::name, "master_voice");
    copyContainer(currentMasterState, savedMasterState);

    auto currentConnectionsState = tree.getChildWithName(IDs::GRAPH_CONNECTIONS);
    if (savedState.getChildWithName(IDs::GRAPH_CONNECTIONS).isValid()) {
        copyContainer(currentConnectionsState, savedState.getChildWithName(IDs::GRAPH_CONNECTIONS));
        if (!currentConnectionsState.isValid())
            tree.addChild(savedState.getChildWithName(IDs::GRAPH_CONNECTIONS).createCopy(), -1, nullptr);
    } else if (currentConnectionsState.isValid()) {
        tree.removeChild(currentConnectionsState, nullptr);
    }

    if (engine_ != nullptr && engine_->MasterVoiceEnvelopeProcessor != nullptr) {
        auto& masterProcessor = *engine_->MasterVoiceEnvelopeProcessor;
        if (currentMasterState.isValid()) {
            if (auto masterXml = currentMasterState.createXml())
                chowdsp::Serialization::deserialize<chowdsp::XMLSerializer>(masterXml, masterProcessor.state_);
        } else {
            tree.addChild(masterProcessor.state, -1, nullptr);
        }
    }

    save_info_.clear();
    for (const auto key : {"author", "comments", "style", "preset_name",
                           "macro1", "macro2", "macro3", "macro4", "macro5",
                           "macro6", "macro7", "macro8"})
        if (savedState.hasProperty(juce::Identifier(key)))
            save_info_[key] = savedState.getProperty(juce::Identifier(key)).toString();

    drainProcessorInitQueue();
    drainEffectOrderQueue();
    DeleteThreadAction deleteAction;
    while (processorDeleteQueue.try_dequeue(deleteAction))
        deleteAction();
    moduleGraphTopologyDirty_ = true;
    if (engine_ != nullptr)
        engine_->refreshModuleGraphTopology();
    moduleGraphTopologyDirty_ = false;
    const bool connectionsRestored = restorePendingGraphConnections();
    pauseProcessing(false);
    return connectionsRestored;
}

bool SynthBase::loadFromValueTree(const ValueTree &state) {
    return loadState(state);
}

bool SynthBase::loadFromFile(File preset, std::string &error) {
    //DBG("laoding from file");
    if (!preset.exists()) {
        error = "Preset file does not exist";
        return false;
    }

    auto xml = juce::parseXML(preset);
    if (xml == nullptr) {
        error = "Error loading preset";
        return false;
    }
    auto parsed_value_tree = ValueTree::fromXml(*xml);
    if (!parsed_value_tree.isValid()) {
        error = "Error converting XML to ValueTree";
        return false;
    }
    if (!parsed_value_tree.hasType(IDs::ELECTROSYNTH)) {
        error = "File does not contain an ElectroSynth state";
        return false;
    }

    SynthGuiInterface *gui_interface = getGuiInterface();
    const bool loaded = loadState(parsed_value_tree);
    if (!loaded)
        error = "State loaded, but one or more graph connections could not be restored";
    active_file_ = preset;
    if (gui_interface) {
        gui_interface->updateFullGui();
        gui_interface->notifyFresh();
    }
    //setPresetName(preset.getFileNameWithoutExtension());

    return loaded;
}

bool SynthBase::saveToFile(File preset) {
    preset = preset.withFileExtension(String(electrosynth::kPresetExtension));

    File parent = preset.getParentDirectory();
    if (!parent.exists()) {
        if (!parent.createDirectory().wasOk() || !parent.hasWriteAccess())
            return false;
    }

    setPresetName(preset.getFileNameWithoutExtension());
    auto snapshot = createStateSnapshot();
    auto xml = snapshot.createXml();
    if (xml == nullptr || !preset.replaceWithText(xml->toString()))
        return false;

    active_file_ = preset;
    return true;
}

bool SynthBase::saveToActiveFile() {
    if (!active_file_.exists() || !active_file_.hasWriteAccess())
        return false;

    return saveToFile(active_file_);
}

void SynthBase::refreshModuleGraphTopology() {
    juce::ScopedLock sl(getCriticalSection());
    if (engine_ != nullptr)
        engine_->refreshModuleGraphTopology();
}

void SynthBase::refreshModuleGraphTopologyIfNeeded() {
    juce::ScopedLock sl(getCriticalSection());
    if (engine_ == nullptr || !moduleGraphTopologyDirty_)
        return;

    engine_->refreshModuleGraphTopology();
    moduleGraphTopologyDirty_ = false;
}

void SynthBase::processAudio(AudioSampleBuffer *buffer, int channels, int samples, int offset)
{
    engine_->process(*buffer, channels, samples, offset);
    applyMasterVolume(*buffer, channels, samples, offset);
}

void SynthBase::processAudioAndMidi(juce::AudioBuffer<float> &audio_buffer, juce::MidiBuffer &midi_buffer)
//, int channels, int samples, int offset, int start_sample = 0, int end_sample = 0)
{
    engine_->process(audio_buffer, midi_buffer);
    applyMasterVolume(audio_buffer, audio_buffer.getNumChannels(), audio_buffer.getNumSamples(), 0);
}

void SynthBase::applyMasterVolume(juce::AudioBuffer<float>& buffer, int channels, int samples, int offset) {
    const float volume = master_volume_.load(std::memory_order_relaxed);
    for (int channel = 0; channel < channels; ++channel)
        buffer.applyGain(channel, offset, samples, volume);
    for (int channel = 0; channel < channels; ++channel)
    {
        float *channel_data = buffer.getWritePointer(channel, offset);
        for (int i = 0; i < samples; ++i)
        {
            if (channel_data[i] > 1.0f)
                channel_data[i] = 1.0f;
            else if (channel_data[i] < -1.0f)
                channel_data[i] = -1.0f;
        _ASSERT(std::isfinite(channel_data[i]));}
    }
}

void SynthBase::processAudioWithInput(AudioSampleBuffer *buffer, const float *input_buffer,
                                      int channels, int samples, int offset) {
    engine_->processWithInput(input_buffer, samples);
    writeAudio(buffer, channels, samples, offset);
}

void SynthBase::writeAudio(AudioSampleBuffer *buffer, int channels, int samples, int offset) {
    //const float* engine_output = (const float*)engine_->output(0)->buffer;
    /* get output of engine here */
    applyMasterVolume(*buffer, channels, samples, offset);
    for (int channel = 0; channel < channels; ++channel) {
        float *channel_data = buffer->getWritePointer(channel, offset);
        //this line actually sends audio to the JUCE AudioSamplerBuffer to get audio out of the plugin
        for (int i = 0; i < samples; ++i) {
            //channel_data[i] = engine_output[float::kSize * i + channel];
            _ASSERT(std::isfinite(channel_data[i]));
        }
    }
    /*this line would send audio out to draw and get info from */
    //updateMemoryOutput(samples, engine_->output(0)->buffer);
}

void SynthBase::processMidi(MidiBuffer &midi_messages, int start_sample, int end_sample) {
    bool process_all = true;//end_sample == 0;
    for (const MidiMessageMetadata message: midi_messages) {
        int midi_sample = message.samplePosition;
        if (process_all || (midi_sample >= start_sample && midi_sample < end_sample))
            midi_manager_->processMidiMessage(message.getMessage(), midi_sample - start_sample);
    }
}

void SynthBase::processKeyboardEvents(MidiBuffer &buffer, int num_samples) {
    midi_manager_->replaceKeyboardMessages(buffer, num_samples);
}


void SynthBase::updateMemoryOutput(int samples, const float *audio) {
    //  for (int i = 0; i < samples; ++i)
    //    audio_memory_->push(audio[i]);
    //
    //  float last_played = engine_->getLastActiveNote();
    //  last_played = electrosynth::utils::clamp(last_played, kOutputWindowMinNote, kOutputWindowMaxNote);
    //
    //  int num_pressed = engine_->getNumPressedNotes();
    //  int output_inc = std::max<int>(1, engine_->getSampleRate() / electrosynth::kOscilloscopeMemorySampleRate);
    //  int oscilloscope_samples = 2 * electrosynth::kOscilloscopeMemoryResolution;
    //
    //  if (last_played && (last_played_note_ != last_played || num_pressed > last_num_pressed_)) {
    //    last_played_note_ = last_played;
    //
    //    //electrosynth::utils::copyBuffer(oscilloscope_memory_, oscilloscope_memory_write_, oscilloscope_samples);
    //  }
    //  last_num_pressed_ = num_pressed;
    //
    ////  for (; memory_input_offset_ < samples; memory_input_offset_ += output_inc) {
    ////    int input_index = electrosynth::utils::iclamp(memory_input_offset_, 0, samples);
    ////    memory_index_ = electrosynth::utils::iclamp(memory_index_, 0, oscilloscope_samples - 1);
    ////    _ASSERT(input_index >= 0);
    ////    _ASSERT(input_index < samples);
    ////    _ASSERT(memory_index_ >= 0);
    ////    _ASSERT(memory_index_ < oscilloscope_samples);
    ////    //oscilloscope_memory_write_[memory_index_++] = audio[input_index];
    ////
    ////    if (memory_index_ * output_inc >= memory_reset_period_) {
    ////      memory_input_offset_ += memory_reset_period_ - memory_index_ * output_inc;
    ////      memory_index_ = 0;
    ////      //electrosynth::utils::copyBuffer(oscilloscope_memory_, oscilloscope_memory_write_, oscilloscope_samples);
    ////    }
    ////  }
    //
    //  memory_input_offset_ -= samples;
}

//void SynthBase::armMidiLearn(const std::string& name) {
//  midi_manager_->armMidiLearn(name);
//}
//
//void SynthBase::cancelMidiLearn() {
//  midi_manager_->cancelMidiLearn();
//}
//
//void SynthBase::clearMidiLearn(const std::string& name) {
//  midi_manager_->clearMidiLearn(name);
//}

void SynthBase::valueChanged(const std::string &name, float value) {
    //  controls_[name]->set(value);
}


void SynthBase::valueChangedThroughMidi(const std::string &name, float value) {
    //  controls_[name]->set(value);
    //  ValueChangedCallback* callback = new ValueChangedCallback(self_reference_, name, value);
    //  setValueNotifyHost(name, value);
    //  callback->post();
}

int SynthBase::getSampleRate() {
    return engine_->getSampleRate();
}

bool SynthBase::isMidiMapped(const std::string &name) {
    return midi_manager_->isMidiMapped(name);
}

void SynthBase::setAuthor(const String &author) {
    save_info_["author"] = author;
}

void SynthBase::setComments(const String &comments) {
    save_info_["comments"] = comments;
}

void SynthBase::setStyle(const String &style) {
    save_info_["style"] = style;
}

void SynthBase::setPresetName(const String &preset_name) {
    save_info_["preset_name"] = preset_name;
}

void SynthBase::setMacroName(int index, const String &macro_name) {
    save_info_["macro" + std::to_string(index + 1)] = macro_name;
}

String SynthBase::getAuthor() {
    return save_info_["author"];
}

String SynthBase::getComments() {
    return save_info_["comments"];
}

String SynthBase::getStyle() {
    return save_info_["style"];
}

String SynthBase::getPresetName() {
    return save_info_["preset_name"];
}


void SynthBase::notifyOversamplingChanged() {
    pauseProcessing(true);
    engine_->allSoundsOff();
    checkOversampling();
    pauseProcessing(false);
}

void SynthBase::checkOversampling() {
    return engine_->checkOversampling();
}

void SynthBase::ValueChangedCallback::messageCallback() {
    if (auto synth_base = listener.lock()) {
        SynthGuiInterface *gui_interface = (*synth_base)->getGuiInterface();
        if (gui_interface) {
            gui_interface->updateGuiControl(control_name, value);
            if (control_name != "pitch_wheel")
                gui_interface->notifyChange();
        }
    }
}

// juce::ValueTree& SynthBase::getValueTree()
// {
//    return tree;
// }

juce::UndoManager &SynthBase::getUndoManager() {
    return um;
}

/////////////////////// begin modulation and processor queue processing /////////

electrosynth::ConnectionBank &SynthBase::getModulationBank() {
    return engine_->getModulationBank();
}

//this function does not set if it is disconnecting or not. you must do that outside this function
electrosynth::mapping_change SynthBase::createMappingChange(electrosynth::Connection *connection) {
    electrosynth::mapping_change change {};
    change.connection = connection;
    if (connection == nullptr)
        return change;

    //leaf::Processor* source = engine_->getLEAFProcessor(proc_string);
    std::stringstream ss(connection->source_name);
    std::string proc_string;
    std::getline(ss, proc_string, '_');
    auto [dest, index] = engine_->getParameterInfo(connection->destination_name);
    auto source = engine_->getLEAFProcessorModulator(proc_string);
    connection->sourceProc_ = source;
    change.mapping = connection->mapping_;
    change.destination = connection->destination_name;
    change.dest_param_index = index;
    //change.source_uuid = source->processorUniqueID;

    change._dest = dest;
    change._source = source;
    change.source = proc_string ;

    return change;
}


std::vector<electrosynth::ConnectionRecord> SynthBase::getSourceConnections(const std::string &source) {
    std::vector<electrosynth::ConnectionRecord> connections;
    if (engine_ == nullptr)
        return connections;

    juce::ScopedLock sl(getCriticalSection());
    for (const auto& connection : engine_->getConnections()) {
        if (connection.source.endpointId.toStdString() == source)
            connections.push_back(connection);
    }
    return connections;
}

std::vector<electrosynth::ConnectionRecord> SynthBase::getDestinationConnections(const std::string &destination) {
    std::vector<electrosynth::ConnectionRecord> connections;
    if (engine_ == nullptr)
        return connections;

    juce::ScopedLock sl(getCriticalSection());
    for (const auto& connection : engine_->getConnections()) {
        if (connection.destination.endpointId.toStdString() == destination)
            connections.push_back(connection);
    }
    return connections;
}

std::vector<electrosynth::ConnectionRecord> SynthBase::getConnections() {
    if (engine_ == nullptr)
        return {};

    juce::ScopedLock sl(getCriticalSection());
    return engine_->getConnections();
}

electrosynth::Connection *SynthBase::getConnection(const std::string &source,
    const std::string &destination, int destination_slot) {
    return nullptr;
}

// does this source already have a connection to this destination?
bool SynthBase::hasSourceDestinationConnection(const std::string &source, const std::string &destination) const
{
    if (engine_ == nullptr)
        return false;

    for (const auto& connection : engine_->getConnections())
    {
        if (connection.source.endpointId.toStdString() == source && connection.destination.endpointId.toStdString() == destination)
            return true;
    }
    return false;
}

bool SynthBase::connect(const electrosynth::ConnectionRecord& connection) {
    if (!connection.isValid())
        return false;

    juce::ScopedLock sl(getCriticalSection());
    const bool connected = engine_ != nullptr && engine_->connectGraphConnection(connection);
    if (connected && connection.type == electrosynth::ConnectionType::Audio)
        moduleGraphTopologyDirty_ = true;

    switch (connection.type) {
        case electrosynth::ConnectionType::Modulation:
            return connected;

        case electrosynth::ConnectionType::Audio:
            return connected;
    }

    return false;
}

bool SynthBase::updateConnection(const electrosynth::ConnectionRecord& connection) {
    juce::ScopedLock sl(getCriticalSection());
    const bool updated = connection.isValid() && engine_ != nullptr && engine_->updateGraphConnection(connection);
    if (updated && connection.type == electrosynth::ConnectionType::Audio) {}
        moduleGraphTopologyDirty_ = true;
    return updated;
}

bool SynthBase::disconnect(const electrosynth::ConnectionRecord& connection) {
    juce::ScopedLock sl(getCriticalSection());
    const bool disconnected = connection.isValid() && engine_ != nullptr && (engine_->disconnectGraphConnection(connection.id), true);
    if (disconnected && connection.type == electrosynth::ConnectionType::Audio)
        moduleGraphTopologyDirty_ = true;
    return disconnected;
}

bool SynthBase::connectModulation(const std::string &source, const std::string &destination, int destination_slot) {
    if (source.empty() || destination.empty())
        return false;

    juce::ScopedLock sl(getCriticalSection());
    if (hasSourceDestinationConnection(source, destination)) {
        if (destination_slot < 0)
            return false;

        for (const auto& existing : getDestinationConnections(destination)) {
            if (existing.source.endpointId.toStdString() == source && existing.destinationSlot == destination_slot)
                return false;
        }
    }

    electrosynth::ConnectionRecord record {
        .id = electrosynth::createConnectionRecordId(),
        .type = electrosynth::ConnectionType::Modulation,
        .source {
            .type = electrosynth::ConnectionType::Modulation,
            .nodeId = juce::String(source),
            .endpointId = juce::String(source),
            .direction = electrosynth::EndpointType::Source
        },
        .destination {
            .type = electrosynth::ConnectionType::Modulation,
            .nodeId = juce::String(destination),
            .endpointId = juce::String(destination),
            .direction = electrosynth::EndpointType::Destination
        },
        .destinationSlot = destination_slot
    };

    return engine_ != nullptr && engine_->connectGraphConnection(record);
}

void SynthBase::connectModulation(electrosynth::Connection *connection) {
    juce::ScopedLock sl(getCriticalSection());
    electrosynth::mapping_change change = createMappingChange(connection);
    if (isInvalidConnection(change)) {
        if (connection->state.getParent().isValid())
            connection->state.getParent().removeChild(connection->state, nullptr);
        connection->clearConnection();
    } else if (mod_connections_.count(connection) == 0) {
        change.disconnecting = false;
        mod_connections_.push_back(connection);
        connection->mapping_->all_connections_.push_back(connection);
        //push wrapper to actual processors
        modulation_change_queue_.enqueue(change);
    }
}


void SynthBase::disconnectModulation(electrosynth::Connection *connection) {
    juce::ScopedLock sl(getCriticalSection());
    if (mod_connections_.count(connection) == 0)
        return;

    electrosynth::mapping_change change = createMappingChange(connection);
    if (connection->state.getParent().isValid())
        connection->state.getParent().removeChild(connection->state, nullptr);
    connection->clearConnection();

    mod_connections_.remove(connection);
    change.disconnecting = true;
    modulation_change_queue_.enqueue(change);
}

void SynthBase::disconnectModulation(const std::string &source, const std::string &destination) {
    if (engine_ == nullptr)
        return;

    juce::ScopedLock sl(getCriticalSection());
    for (const auto& connection : getSourceConnections(source)) {
        if (connection.destination.endpointId.toStdString() == destination) {
            engine_->disconnectGraphConnection(connection.id);
            break;
        }
    }
}

void SynthBase::disconnectModulationsForModule(const ModuleBase* module) {
    if (engine_ == nullptr || module == nullptr)
        return;

    const auto processor_name = module->name.toStdString();
    const auto parameter_prefix = processor_name + "_";
    const auto node_id = module->getNodeId();
    std::vector<electrosynth::ConnectionRecord> connections_to_remove;

    juce::ScopedLock sl(getCriticalSection());
    for (const auto& connection : engine_->getConnections()) {
        if (connection.type != electrosynth::ConnectionType::Modulation)
            continue;

        const auto source = connection.source.endpointId.toStdString();
        const auto destination = connection.destination.endpointId.toStdString();
        const bool source_matches = connection.source.nodeId == node_id
            || source == processor_name
            || source.starts_with(parameter_prefix);
        const bool destination_matches = connection.destination.nodeId == node_id
            || destination.starts_with(parameter_prefix);

        if (source_matches || destination_matches)
            connections_to_remove.push_back(connection);
    }

    for (const auto& connection : connections_to_remove) {
        engine_->disconnectGraphConnection(connection.id);
    }
}


void SynthBase::processMappingChanges() {
    electrosynth::mapping_change change;
    while (getNextModulationChange(change)) {
        if (change.disconnecting)
            engine_->disconnectMapping(change);
        else
            engine_->connectMapping(change);
    }
}


//handle deletion
void SynthBase::timerCallback() {
    juce::ScopedLock sl(getCriticalSection());
    drainProcessorInitQueue();
    drainEffectOrderQueue();

    DeleteThreadAction action;
    while (processorDeleteQueue.try_dequeue(action))
        action();

    if (effectOrderReconciliationRequested_.exchange(false, std::memory_order_acq_rel))
        reconcileEffectOrders();
    flushPendingEffectOrderCommands();
    refreshModuleGraphTopologyIfNeeded();

    // bool succeeded = true;
    // while (succeeded) {
    //     auto * front = processorDeleteQueue.peek();
    //     if (front!=nullptr && (*front)()) {
    //         succeeded = processorDeleteQueue.try_dequeue(action);
    //     }else {
    //         succeeded = false;
    //     }
    // }
}
void SynthBase::valueTreePropertyChanged(ValueTree &treeWhosePropertyHasChanged, const Identifier &property) {
    if (property == masterVolumeProperty)
        master_volume_.store(juce::jlimit(0.0f, 1.0f,
                                         static_cast<float>(treeWhosePropertyHasChanged.getProperty(property, 1.0f))),
                             std::memory_order_relaxed);

    if ( property == IDs::sync) {
        if (treeWhosePropertyHasChanged.getProperty(property) == juce::var{1}) {
            tree.getChildWithName(IDs::CHAINS).setProperty(IDs::sync,1,nullptr);
        }
        treeWhosePropertyHasChanged.removeProperty(IDs::sync,nullptr);
    }
}
