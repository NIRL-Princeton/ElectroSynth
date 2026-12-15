#include "sound_engine.h"

#include "ModuleGraph.h"
#include "RoutingProcessor.h"
#include "Modulators/ModulatorBase.h"
#include "Modulators/EnvModuleProcessor.h"

#include <algorithm>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace electrosynth
{
    ModulationRuntimeState::~ModulationRuntimeState()
    {
        for (auto& mapping : mapping)
        {
            if (mapping != nullptr)
                tMapping_free(&mapping);
        }
    }

    void SoundEngine::collectRetiredModulationStates()
    {
        retiredModulationStates_.erase(
            std::remove_if(retiredModulationStates_.begin(), retiredModulationStates_.end(),
                [] (const auto& state)
                {
                    return state == nullptr || state.use_count() == 1;
                }),
            retiredModulationStates_.end());
    }

    static juce::String getModulationDestinationKey(const juce::String& destination, int paramIndex)
    {
        return destination + "#" + juce::String(paramIndex);
    }

    void SoundEngine::rebuildModulationMappings()
    {
        for (auto& [_, state] : modulationStates_)
            if (state != nullptr)
                retiredModulationStates_.push_back(std::move(state));
        modulationStates_.clear();

        for (const auto& [_, input] : modulationInputs_)
        {
            if (input == nullptr || input->destination == nullptr || input->destinationParamIndex < 0)
                continue;

            const auto key = getModulationDestinationKey(input->record.destination.endpointId,
                                                         input->destinationParamIndex);
            auto& state = modulationStates_[key];
            if (state == nullptr)
                state = std::make_shared<ModulationRuntimeState>();
            state->destination = input->destination;
            state->destinationParamIndex = input->destinationParamIndex;
            state->inputs.push_back(input);
        }

        for (const auto& [_, state] : modulationStates_)
        {
            for (auto& mapping : state->mapping)
                tMapping_init(&mapping, &leaf);

            for (const auto& input : state->inputs)
            {
                if (input->source == nullptr)
                    continue;

                for (int voice = 0; voice < MAX_NUM_VOICES; ++voice)
                {
                    if (!juce::isPositiveAndBelow(voice, static_cast<int>(input->source->size()))
                        || !juce::isPositiveAndBelow(voice, static_cast<int>(state->destination->size())))
                        continue;

                    auto* sourceModule = input->source->at(voice);
                    auto* destinationModule = state->destination->at(voice);
                    auto* voiceMapping = state->mapping[voice];
                    if (sourceModule == nullptr || destinationModule == nullptr || voiceMapping == nullptr)
                        continue;

                    auto* destinationValue = destinationModule->params[state->destinationParamIndex];
                    if (destinationValue == nullptr)
                        continue;

                    if (voiceMapping->numUsedSources >= MAX_NUM_SOURCES)
                    {
                        DBG("Cannot add modulation source: destination has reached its source limit.");
                        break;
                    }

                    tMappingAdd_(voiceMapping,
                                 &sourceModule->outputs[0],
                                 sourceModule->uniqueID,
                                 destinationValue,
                                 destinationModule->uniqueID,
                                 state->destinationParamIndex,
                                 destinationModule,
                                 &leaf,
                                 &input->scalingValue);
                }
            }
        }
    }

    bool SoundEngine::addModulationInput(const electrosynth::ConnectionRecord& record,
                                         std::array<ModuleHeader*, MAX_NUM_VOICES>* source,
                                         std::array<ModuleHeader*, MAX_NUM_VOICES>* destination,
                                         int destinationParamIndex)
    {
        if (source == nullptr || destination == nullptr || destinationParamIndex < 0)
        {
            moduleGraph_->disconnect(record.id);
            rebuildRuntimeTopologySnapshot();
            return false;
        }

        const auto key = getModulationDestinationKey(record.destination.endpointId, destinationParamIndex);
        const auto existingCount = std::count_if(modulationInputs_.begin(), modulationInputs_.end(),
            [&key](const auto& entry)
            {
                const auto& input = entry.second;
                return input != nullptr
                    && getModulationDestinationKey(input->record.destination.endpointId,
                                                   input->destinationParamIndex) == key;
            });
        if (existingCount >= MAX_NUM_SOURCES)
        {
            DBG("Cannot add modulation source: destination has reached its source limit.");
            moduleGraph_->disconnect(record.id);
            rebuildRuntimeTopologySnapshot();
            return false;
        }

        auto input = std::make_shared<ModulationInputState>();
        input->record = record;
        input->source = source;
        input->destination = destination;
        input->destinationParamIndex = destinationParamIndex;
        input->scalingValue.store(record.amount, std::memory_order_relaxed);
        modulationInputs_[record.id] = std::move(input);

        rebuildModulationMappings();
        rebuildRuntimeTopologySnapshot();
        collectRetiredModulationStates();
        return true;
    }

    static std::string getConnectionKey(const juce::String& sourceNodeId,
                                        const juce::String& destinationNodeId)
    {
        return sourceNodeId.toStdString() + "->" + destinationNodeId.toStdString();
    }

    static ConnectionRecord makeTopologyAudioConnection(const juce::String& sourceNodeId,
                                                        const juce::String& destinationNodeId)
    {
        ConnectionRecord connection;
        connection.id = "topology_audio:" + sourceNodeId + "->" + destinationNodeId;
        connection.type = ConnectionType::Audio;
        connection.source = {
            .type = ConnectionType::Audio,
            .nodeId = sourceNodeId,
            .endpointId = "audio_out",
            .direction = EndpointType::Source
        };
        connection.destination = {
            .type = ConnectionType::Audio,
            .nodeId = destinationNodeId,
            .endpointId = "audio_in",
            .direction = EndpointType::Destination
        };
        connection.topologyDerived = true;
        return connection;
    }

    void SoundEngine::registerModule(ModuleBase* module)
    {
        if (module == nullptr)
            return;

        const auto nodeId = module->getNodeId();
        if (nodeId.isEmpty())
            return;

        module->setModuleSampleRate (curr_sample_rate);
        module->prepareParameterSmoothers (curr_sample_rate);

        if (module->procArray != nullptr)
        {
            for (auto* header : *module->procArray)
            {
                if (header != nullptr)
                    header->outputs[0] = 0.0f;
            }
        }

        moduleRegistry_[nodeId] = module;
    }

    void SoundEngine::registerEffectLaneNodeId(int lane, const juce::String& nodeId) noexcept
    {
        if (!juce::isPositiveAndBelow(lane, static_cast<int>(laneNodeIds.size())))
            return;

        laneNodeIds[static_cast<std::size_t>(lane)] = nodeId;
    }

    void SoundEngine::registerModulePlacement(ModuleBase* module,
                                              ModuleGraph::NodeKind kind,
                                              int groupIndex,
                                              int orderIndex,
                                              bool inLane,
                                              bool inProcessorChain)
    {
        if (module == nullptr || moduleGraph_ == nullptr)
            return;

        const auto nodeId = module->getNodeId();
        if (nodeId.isEmpty())
            return;

        moduleGraph_->registerNode(nodeId, module, kind, groupIndex, orderIndex, inLane, inProcessorChain);
    }

    void SoundEngine::refreshModuleGraphTopology()
    {
        if (moduleGraph_ == nullptr)
            return;

        std::unordered_map<std::string, float> previousTopologyAudioAmounts;
        previousTopologyAudioAmounts.reserve(moduleGraph_->getConnections().size());
        for (const auto& connection : moduleGraph_->getConnections())
        {
            if (connection.type == electrosynth::ConnectionType::Audio && connection.topologyDerived)
                previousTopologyAudioAmounts.emplace(getConnectionKey(connection.source.nodeId, connection.destination.nodeId), connection.amount);
        }

        std::vector<juce::String> topologyConnectionsToRemove;
        for (const auto& connection : moduleGraph_->getConnections())
            if (connection.type == electrosynth::ConnectionType::Audio && connection.topologyDerived)
                topologyConnectionsToRemove.push_back(connection.id);
        for (const auto& connectionId : topologyConnectionsToRemove)
            moduleGraph_->disconnect(connectionId);

        chainExitModules_.clear();
        laneBridgeAudioConnections_.clear();
        std::unordered_set<ModuleBase*> noOutputChainExits;
        for (std::size_t chainIndex = 0; chainIndex < processors.size(); ++chainIndex)
        {
            auto& chain = processors[chainIndex];
            ModuleBase* previousModule = nullptr;
            for (std::size_t orderIndex = 0; orderIndex < chain.size(); ++orderIndex)
            {
                if (auto* module = chain[orderIndex].get())
                {
                    moduleGraph_->registerNode(module->getNodeId(), module,
                        ModuleGraph::NodeKind::AudioModule,
                        static_cast<int>(chainIndex),
                        static_cast<int>(orderIndex),
                        false,
                        true);

                    if (previousModule != nullptr)
                    {
                        auto connection = makeTopologyAudioConnection(previousModule->getNodeId(), module->getNodeId());
                        if (const auto amountIt = previousTopologyAudioAmounts.find(
                                getConnectionKey(connection.source.nodeId, connection.destination.nodeId));
                            amountIt != previousTopologyAudioAmounts.end())
                        {
                            connection.amount = amountIt->second;
                        }

                        moduleGraph_->connect(connection);
                    }

                    previousModule = module;
                }
            }

            if (previousModule != nullptr)
                chainExitModules_.insert(previousModule);

            const auto* routingProcessor = chainIndex < chainPostGain.size() ? chainPostGain[chainIndex].get() : nullptr;
            if (routingProcessor == nullptr)
                continue;

            if (routingProcessor->routesToNoOutput())
            {
                if (previousModule != nullptr)
                    noOutputChainExits.insert(previousModule);
                continue;
            }

            const int routingIndex = routingProcessor->getRoutingIndex();
            if (routingIndex <= 0)
                continue;

            const int laneIndex = routingIndex - 1;
            if (!juce::isPositiveAndBelow(laneIndex, static_cast<int>(effects.size())))
                continue;

            auto& lane = effects[static_cast<std::size_t>(laneIndex)];
            ModuleBase* firstLaneModule = nullptr;
            for (std::size_t laneOrderIndex = 0; laneOrderIndex < lane.size(); ++laneOrderIndex)
            {
                if (auto* module = lane[laneOrderIndex].get())
                {
                    firstLaneModule = module;
                    break;
                }
            }

            if (previousModule != nullptr && firstLaneModule != nullptr)
            {
                auto connection = makeTopologyAudioConnection(previousModule->getNodeId(), firstLaneModule->getNodeId());
                if (const auto amountIt = previousTopologyAudioAmounts.find(
                        getConnectionKey(connection.source.nodeId, connection.destination.nodeId));
                    amountIt != previousTopologyAudioAmounts.end())
                {
                    connection.amount = amountIt->second;
                }

                moduleGraph_->connect(connection);
            }
        }

        for (std::size_t laneIndex = 0; laneIndex < effects.size(); ++laneIndex)
        {
            auto& lane = effects[laneIndex];
            ModuleBase* previousModule = nullptr;
            for (std::size_t orderIndex = 0; orderIndex < lane.size(); ++orderIndex)
            {
                if (auto* module = lane[orderIndex].get())
                {
                    moduleGraph_->registerNode(module->getNodeId(), module,
                        ModuleGraph::NodeKind::AudioModule,
                        static_cast<int>(laneIndex),
                        static_cast<int>(orderIndex),
                        true,
                        false);
                    if (previousModule != nullptr)
                    {
                        auto connection = makeTopologyAudioConnection(previousModule->getNodeId(), module->getNodeId());
                        if (const auto amountIt = previousTopologyAudioAmounts.find(
                                getConnectionKey(connection.source.nodeId, connection.destination.nodeId));
                            amountIt != previousTopologyAudioAmounts.end())
                        {
                            connection.amount = amountIt->second;
                        }

                        moduleGraph_->connect(connection);
                    }
                    previousModule = module;
                }
            }
        }

        std::array<ModuleBase*, 3> firstLaneModules {};
        for (std::size_t laneIndex = 0; laneIndex < effects.size(); ++laneIndex)
        {
            for (const auto& modulePtr : effects[laneIndex])
            {
                if (modulePtr != nullptr)
                {
                    firstLaneModules[laneIndex] = modulePtr.get();
                    break;
                }
            }
        }

        for (std::size_t laneIndex = 0; laneIndex < effects.size(); ++laneIndex)
        {
            if (!juce::isPositiveAndBelow(static_cast<int>(laneIndex), static_cast<int>(laneNodeIds.size())))
                continue;

            const auto& laneNodeId = laneNodeIds[laneIndex];
            auto* firstLaneModule = firstLaneModules[laneIndex];
            if (laneNodeId.isEmpty() || firstLaneModule == nullptr)
                continue;

            for (const auto& connection : moduleGraph_->getIncoming(laneNodeId))
            {
                if (connection.type != electrosynth::ConnectionType::Audio || connection.topologyDerived)
                    continue;

                const auto* sourceNode = moduleGraph_->getNode(connection.source.nodeId);
                if (sourceNode == nullptr || sourceNode->module == nullptr)
                    continue;

                const auto sourceNodeId = sourceNode->module->getNodeId();
                const auto destinationNodeId = firstLaneModule->getNodeId();
                if (sourceNodeId.isEmpty() || destinationNodeId.isEmpty())
                    continue;

                bool alreadyBridged = false;
                for (const auto& bridge : laneBridgeAudioConnections_)
                {
                    if (bridge.sourceModule != nullptr
                        && bridge.destinationModule != nullptr
                        && bridge.sourceModule->getNodeId() == sourceNodeId
                        && bridge.destinationModule->getNodeId() == destinationNodeId)
                    {
                        alreadyBridged = true;
                        break;
                    }
                }

                if (sourceNodeId == destinationNodeId || alreadyBridged)
                    continue;

                laneBridgeAudioConnections_.push_back({
                    sourceNode->module,
                    firstLaneModule,
                    connection.amount
                });
            }
        }

        for (std::size_t laneIndex = 0; laneIndex < modSources.size(); ++laneIndex)
        {
            auto& lane = modSources[laneIndex];
            for (std::size_t orderIndex = 0; orderIndex < lane.size(); ++orderIndex)
            {
                if (auto* module = lane[orderIndex].get())
                    moduleGraph_->registerNode(module->getNodeId(), module,
                        ModuleGraph::NodeKind::Modulator,
                        static_cast<int>(laneIndex),
                        static_cast<int>(orderIndex),
                        false,
                        false);
            }
        }

        std::unordered_set<std::string> topologyAudioSources;
        topologyAudioSources.reserve(moduleGraph_->getConnections().size());
        for (const auto& connection : moduleGraph_->getConnections())
            if (connection.type == electrosynth::ConnectionType::Audio && connection.topologyDerived)
                topologyAudioSources.insert(connection.source.nodeId.toStdString());

        for (const auto& nodeId : moduleGraph_->getNodeIds(ModuleGraph::NodeKind::AudioModule))
        {
            const auto* node = moduleGraph_->getNode(nodeId);
            const bool isTerminal = topologyAudioSources.find(nodeId.toStdString()) == topologyAudioSources.end()
                && node != nullptr
                && noOutputChainExits.find(node->module) == noOutputChainExits.end();
            moduleGraph_->setNodeTerminal(nodeId, isTerminal);
        }

        terminalAudioModules_.clear();
        for (const auto& nodeId : moduleGraph_->getNodeIds(ModuleGraph::NodeKind::AudioModule))
        {
            const auto* node = moduleGraph_->getNode(nodeId);
            if (node != nullptr && node->terminal && node->module != nullptr)
                terminalAudioModules_.push_back(node->module);
        }

        moduleGraph_->debugPrint("ModuleGraph: ");
        debugPrintTerminalAudioModules("Terminal modules after topology refres...");
        debugPrintChainExitModules();

        rebuildRuntimeTopologySnapshot();
    }

    std::shared_ptr<const RuntimeTopologySnapshot> SoundEngine::getRuntimeTopologySnapshot() const noexcept
    {
        return std::atomic_load_explicit(&runtimeTopologySnapshot_, std::memory_order_acquire);
    }

    void SoundEngine::rebuildRuntimeTopologySnapshot()
    {
        auto snapshot = std::make_shared<RuntimeTopologySnapshot>();
        snapshot->modulationConnections.reserve(modulationStates_.size());
        for (const auto& [_, state] : modulationStates_)
        {
            if (state != nullptr)
                snapshot->modulationConnections.push_back({state, 1.0f});
        }

        if (moduleGraph_ != nullptr)
        {
            snapshot->audioConnections.reserve(moduleGraph_->getConnections().size());
            for (const auto& connection : moduleGraph_->getConnections())
            {
                if (!connection.isValid())
                    continue;

                if (connection.type == electrosynth::ConnectionType::Modulation)
                    continue;

                if (connection.type != electrosynth::ConnectionType::Audio)
                    continue;

                const auto* sourceNode = moduleGraph_->getNode(connection.source.nodeId);
                const auto* destinationNode = moduleGraph_->getNode(connection.destination.nodeId);
                if (sourceNode == nullptr || destinationNode == nullptr
                    || sourceNode->module == nullptr || destinationNode->module == nullptr)
                    continue;

                snapshot->audioConnections.push_back({
                    sourceNode->module,
                    destinationNode->module,
                    connection.amount,
                    chainExitModules_.contains(sourceNode->module),
                    destinationNode->inLane ? destinationNode->groupIndex : -1
                });
            }

            snapshot->terminalAudioModules.reserve(terminalAudioModules_.size());
            for (auto* module : terminalAudioModules_)
            {
                const auto* node = module != nullptr ? moduleGraph_->getNode(module->getNodeId()) : nullptr;
                snapshot->terminalAudioModules.push_back({
                    module,
                    module != nullptr && chainExitModules_.contains(module),
                    node != nullptr && node->inLane ? node->groupIndex : -1
                });
            }
            snapshot->audioConnections.reserve(snapshot->audioConnections.size() + laneBridgeAudioConnections_.size());
            for (const auto& bridgeConnection : laneBridgeAudioConnections_)
            {
                snapshot->audioConnections.push_back({
                    bridgeConnection.sourceModule,
                    bridgeConnection.destinationModule,
                    bridgeConnection.amount,
                    bridgeConnection.sourceModule != nullptr
                        && chainExitModules_.contains(bridgeConnection.sourceModule),
                    bridgeConnection.destinationModule != nullptr
                        && moduleGraph_->getNode(bridgeConnection.destinationModule->getNodeId()) != nullptr
                        && moduleGraph_->getNode(bridgeConnection.destinationModule->getNodeId())->inLane
                            ? moduleGraph_->getNode(bridgeConnection.destinationModule->getNodeId())->groupIndex
                            : -1
                });
            }
            snapshot->chainExitModules.reserve(chainExitModules_.size());
            snapshot->chainExitModules.insert(snapshot->chainExitModules.end(),
                                              chainExitModules_.begin(),
                                              chainExitModules_.end());
        }

        snapshot->modulesToTick.reserve(moduleRegistry_.size());
        for (const auto& [_, module] : moduleRegistry_)
            if (module != nullptr)
                snapshot->modulesToTick.push_back(module);

        snapshot->masterEnvelope = MasterVoiceEnvelopeProcessor.get();

        const std::shared_ptr<const RuntimeTopologySnapshot> constSnapshot = snapshot;
        std::atomic_store_explicit(&runtimeTopologySnapshot_, constSnapshot, std::memory_order_release);
    }

    void SoundEngine::unregisterModule(ModuleBase* module)
    {
        if (module == nullptr)
            return;

        const auto nodeId = module->getNodeId();
        if (nodeId.isEmpty())
            return;

        auto it = moduleRegistry_.find(nodeId);
        if (it != moduleRegistry_.end() && it->second == module)
            moduleRegistry_.erase(it);
        if (moduleGraph_ != nullptr)
            moduleGraph_->unregisterNode(nodeId);
    }

    ModuleBase* SoundEngine::getModuleByNodeId(const juce::String& nodeId) const
    {
        if (nodeId.isEmpty())
            return nullptr;

        const auto it = moduleRegistry_.find(nodeId);
        return it != moduleRegistry_.end() ? it->second : nullptr;
    }

    int SoundEngine::getEffectLaneIndex(const juce::String& nodeId) const noexcept
    {
        if (nodeId.isEmpty())
            return -1;

        for (int lane = 0; lane < static_cast<int>(laneNodeIds.size()); ++lane)
        {
            if (laneNodeIds[static_cast<std::size_t>(lane)] == nodeId)
                return lane;
        }

        return -1;
    }

    bool SoundEngine::connectGraphConnection(const electrosynth::ConnectionRecord& connection)
    {
        if (moduleGraph_ == nullptr || !moduleGraph_->connect(connection))
            return false;

#if JUCE_DEBUG
        moduleGraph_->debugPrint("ModuleGraph after connect: " + connection.id);
#endif

        if (connection.type != electrosynth::ConnectionType::Modulation)
            return true;

        std::array<ModuleHeader*, MAX_NUM_VOICES>* source = nullptr;
        if (auto* sourceModule = getModuleByNodeId(connection.source.nodeId))
            source = sourceModule->procArray;

        if (source == nullptr)
            source = getLEAFProcessorModulator(connection.source.endpointId.toStdString());

        auto [destination, destinationParamIndex] =
            getParameterInfo(connection.destination.endpointId.toStdString());

        return addModulationInput(connection, source, destination, destinationParamIndex);
    }

    bool SoundEngine::updateGraphConnection(const electrosynth::ConnectionRecord& connection)
    {
        if (moduleGraph_ == nullptr || !moduleGraph_->update(connection))
            return false;

        if (connection.type == electrosynth::ConnectionType::Modulation)
        {
            auto inputIt = modulationInputs_.find(connection.id);
            if (inputIt != modulationInputs_.end() && inputIt->second != nullptr)
            {
                inputIt->second->record = connection;
                inputIt->second->scalingValue.store(connection.amount, std::memory_order_relaxed);
            }
        }

        return true;
    }

    void SoundEngine::disconnectGraphConnection(const juce::String& connectionId)
    {
        if (moduleGraph_ == nullptr)
            return;

        const auto& connections = moduleGraph_->getConnections();
        const auto connectionIt = std::find_if(connections.begin(), connections.end(),
            [&connectionId](const auto& connection)
            {
                return connection.id == connectionId;
            });

        const auto targetConnectionExists = connectionIt != connections.end();
        const auto* targetConnection = targetConnectionExists ? &*connectionIt : nullptr;

        const bool otherConnectionStillDrivesDestination =
            targetConnection != nullptr
            && std::any_of(connections.begin(), connections.end(),
                [targetConnection](const auto& connection)
                {
                    return connection.id != targetConnection->id
                        && connection.type == targetConnection->type
                        && connection.destination.endpointId == targetConnection->destination.endpointId;
                });

        auto inputIt = modulationInputs_.find(connectionId);
        if (inputIt != modulationInputs_.end() && inputIt->second != nullptr)
        {
            const auto key = getModulationDestinationKey(inputIt->second->record.destination.endpointId,
                                                         inputIt->second->destinationParamIndex);
            const auto groupIt = modulationStates_.find(key);
            if (!otherConnectionStillDrivesDestination && groupIt != modulationStates_.end())
            {
                for (auto* mapping : groupIt->second->mapping)
                {
                    if (mapping != nullptr
                        && mapping->destObject != nullptr
                        && mapping->initialVal != nullptr
                        && mapping->paramID < 255)
                        leaf::tMapping_setParameter(mapping->destObject, mapping->paramID, *mapping->initialVal);
                }
            }
            modulationInputs_.erase(inputIt);
        }

        moduleGraph_->disconnect(connectionId);
        rebuildModulationMappings();
        rebuildRuntimeTopologySnapshot();
        collectRetiredModulationStates();

#if JUCE_DEBUG
        moduleGraph_->debugPrint("ModuleGraph after disconnect: " + connectionId);
#endif
    }

    void SoundEngine::connectMapping(const electrosynth::mapping_change& change)
    {
        if (moduleGraph_ == nullptr || change.connection == nullptr)
            return;

        electrosynth::ConnectionRecord record {
            .id = juce::String(change.connection->uuid),
            .type = electrosynth::ConnectionType::Modulation,
            .source {
                .type = electrosynth::ConnectionType::Modulation,
                .nodeId = juce::String(change.connection->source_name),
                .endpointId = juce::String(change.connection->source_name),
                .direction = electrosynth::EndpointType::Source
            },
            .destination {
                .type = electrosynth::ConnectionType::Modulation,
                .nodeId = juce::String(change.connection->destination_name),
                .endpointId = juce::String(change.connection->destination_name),
                .direction = electrosynth::EndpointType::Destination
            },
            .destinationSlot = change.connection->destination_slot,
            .amount = change.connection->getCurrentBaseValue(),
            .bipolar = change.connection->isBipolar(),
            .bypass = change.connection->isBypass(),
            .stereo = change.connection->isStereo()
        };

        if (!moduleGraph_->connect(record))
            return;

        addModulationInput(record, change._source, change._dest, change.dest_param_index);
        DBG("added new modulation");
    }

    void SoundEngine::disconnectMapping(const electrosynth::mapping_change& change)
    {
        if (change.connection == nullptr)
            return;

        disconnectGraphConnection(juce::String(change.connection->uuid));
    }
}
