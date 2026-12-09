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

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <memory>
#include <unordered_set>
#include <vector>
#include "../framework/note_handler.h"
#include "ModuleBase.h"
#include "ConnectionRecord.h"
#include "ModuleGraph.h"
#include "event_listener_registry.h"
#include <map>
#include <leaf.h>
#include "event_emitter.h"
#include "ModulationConnection.h"
#include "BenchMarkProcessBlock.h"
#include "EffectLaneTransition.h"
#include "VCAModule.h"
class RoutingProcessor;
class ProcessorBase;
class ModulatorBase;
class ModuleBase;
class EnvModuleProcessor;
#include "leaf-midi.h"
namespace electrosynth {
    using AudioGraphIOProcessor = juce::AudioProcessorGraph::AudioGraphIOProcessor;
    using Node = juce::AudioProcessorGraph::Node;

    struct ModulationInputState {
        electrosynth::ConnectionRecord record;
        std::array<ModuleHeader*, MAX_NUM_VOICES>* source = nullptr;
        std::array<ModuleHeader*, MAX_NUM_VOICES>* destination = nullptr;
        int destinationParamIndex = -1;
        std::atomic<float> scalingValue { 0.0f };
    };

    struct ModulationRuntimeState {
        ~ModulationRuntimeState();

        std::array<leaf::tMapping*, MAX_NUM_VOICES> mapping {};
        std::array<ModuleHeader*, MAX_NUM_VOICES>* destination = nullptr;
        int destinationParamIndex = -1;
        std::vector<std::shared_ptr<ModulationInputState>> inputs;
    };

    struct RuntimeAudioConnection {
        ModuleBase* sourceModule = nullptr;
        ModuleBase* destinationModule = nullptr;
        float amount = 1.0f;
        bool sourceIsChainExit = false;
        int destinationEffectLane = -1;
    };

    struct RuntimeTerminalAudioModule {
        ModuleBase* module = nullptr;
        bool isChainExit = false;
        int effectLane = -1;
    };

    struct RuntimeModulationConnection {
        std::shared_ptr<ModulationRuntimeState> state;
        float amount = 1.0f; // optional if scaling already wired
    };

    // for Jeff: This snapshot struct contains the full real-time state of electrosynth: all of it's modules and parameters.
    //          We update the snapshot every block with the getRuntimeTopologySnapshot() call.
    //          The snapshot represents a minimal represention of graph that audio thread can step through deterministically
    //          I set up a call from the UI side callback for the "SEND TO DEVICE" button
    //          FullInterface.cpp line 350 or FullInterface::sendToDeviceRequested()
    //          Check it out!
    struct RuntimeTopologySnapshot {
        std::vector<RuntimeAudioConnection> audioConnections; // audio routing, represented as audio connections between source and dest modules
        std::vector<RuntimeTerminalAudioModule> terminalAudioModules; // modules that should go to speakers / be heard
        std::vector<ModuleBase*> chainExitModules; // modules that are at end of chain and therefore need MasterEnvelope applied applied
        std::vector<RuntimeModulationConnection> modulationConnections; // modulations (ModulationRuntimeState inside RuntimeModulationConnection contains the good old tMapping)
        std::vector<ModuleBase*> modulesToTick; // all modules that should be ticked
        ModuleBase* masterEnvelope = nullptr; // the master envelope module
    };

    class SoundEngine : public NoteHandler {
    public:
      static constexpr int kDefaultOversamplingAmount = 2;
      static constexpr int kDefaultSampleRate = 44100;

      SoundEngine(juce::UndoManager& um);
      virtual ~SoundEngine();

//      void init() override;
      void processWithInput(const  float* audio_in, int num_samples) {
          //_ASSERT(num_samples <= output()->buffer_size);
          juce::FloatVectorOperations::disableDenormalisedNumberSupport();
      }

        uint8_t ccArray[127];
      juce::MidiBuffer empty;

      void process(juce::AudioSampleBuffer&, juce::MidiBuffer &);
        void process(juce::AudioSampleBuffer&,int channels, int samples, int offset);
        void processMappings(const RuntimeTopologySnapshot& snapshot);
        void processAudioConnections(juce::AudioBuffer<float>& masterEnvelope,
                                     const RuntimeTopologySnapshot& snapshot);
        void refreshModuleGraphTopology();
        void rebuildRuntimeTopologySnapshot();
        void mixChainOutputsWithMasterEnvelope(juce::AudioBuffer<float>& masterEnvelope,
                                               const RuntimeTopologySnapshot& snapshot) const noexcept;
        void mixTerminalModulesToOutput(juce::AudioSampleBuffer& audio_buffer,
                                        juce::AudioBuffer<float>& masterEnvelope,
                                        const RuntimeTopologySnapshot& snapshot,
                                        int i,
                                        bool mixWithMasterEnvelope = false) const;
        void debugPrintTerminalAudioModules(const juce::String& header = {}) const;
        void debugPrintChainExitModules() const;
        int getEffectLaneIndex(const juce::String& nodeId) const noexcept;
        void registerEffectLaneNodeId(int lane, const juce::String& nodeId) noexcept;
        void setEffectLaneOutputSettings(int lane, bool muted, bool preVca) noexcept;
        bool isEffectLaneMuted(int lane) const noexcept;
        bool isEffectLanePreVca(int lane) const noexcept;
        void registerModulePlacement(ModuleBase* module,
                                     ModuleGraph::NodeKind kind,
                                     int groupIndex,
                                     int orderIndex,
                                     bool inLane = false,
                                     bool inProcessorChain = false);
        bool connectGraphConnection(const electrosynth::ConnectionRecord& connection);
        bool updateGraphConnection(const electrosynth::ConnectionRecord& connection);
        void disconnectGraphConnection(const juce::String& connectionId);
        const std::vector<electrosynth::ConnectionRecord>& getConnections() const noexcept { return moduleGraph_->getConnections(); }
        const std::vector<ModuleBase*>& getTerminalModules() const noexcept { return terminalAudioModules_; }
        void releaseResources() {
        }

      void prepareToPlay(double sampleRate, int samplesPerBlock)
      {
          setSampleRate(sampleRate);
          setBufferSize(samplesPerBlock);
          for (auto& transition : effectLaneTransitions_)
              transition.setSampleRate(sampleRate);

      }

      //void correctToTime(double seconds) override;
      int getDefaultSampleRate()
      {
          return kDefaultSampleRate;
      }

      int getSampleRate()
      {
          return curr_sample_rate;
      }

      void setSampleRate(int sampleRate)
      {
          curr_sample_rate = sampleRate;
      }

      void setBufferSize(int bufferSize)
      {
          buffer_size = bufferSize;
      }

      int getBufferSize()
      {
          return buffer_size;
      }

      int getNumPressedNotes();

      int getNumActiveVoices();

      float getLastActiveNote() const;

      void allSoundsOff() override;
      void allNotesOff(int sample) override;
      void allNotesOff(int sample, int channel) override;
      void allNotesOffRange(int sample, int from_channel, int to_channel);

      void noteOn(int note, float velocity, int sample, int channel) override;
      void noteOff(int note, float lift, int sample, int channel) override;
      void setCC(float value, int channel);
      void setCCAllChannels(float value);
      void setPitchWheel(float value, int channel);
      void setZonedPitchWheel(float value, int from_channel, int to_channel);


      //void setBpm(float bpm);
      void setAftertouch(float note, float value, int sample, int channel);
      void setChannelAftertouch(int channel, float value, int sample);
      void setChannelRangeAftertouch(int from_channel, int to_channel, float value, int sample);
      void setChannelSlide(int channel, float value, int sample);
      void setChannelRangeSlide(int from_channel, int to_channel, float value, int sample);

      void sustainOn(int channel);
      void sustainOff(int sample, int channel);
      void sostenutoOn(int channel);
      void sostenutoOff(int sample, int channel);

      void sustainOnRange(int from_channel, int to_channel);
      void sustainOffRange(int sample, int from_channel, int to_channel);
      void sostenutoOnRange(int from_channel, int to_channel);
      void sostenutoOffRange(int sample, int from_channel, int to_channel);
      force_inline int getOversamplingAmount() const { return last_oversampling_amount_; }

        ConnectionBank modulation_bank_;
        ConnectionBank& getModulationBank() { return modulation_bank_; }
        void checkOversampling();

        std::array<ModuleHeader*, MAX_NUM_VOICES>*  getLEAFProcessor(const std::string&);
        std::array<ModuleHeader*, MAX_NUM_VOICES>* getLEAFProcessorModulator(const std::string&);
        std::pair<  std::array<ModuleHeader*, MAX_NUM_VOICES>* , int> getParameterInfo(const std::string&);



        // module graph is being constructed based on contents of below (processors, effects, modSources)
        // but we could just keep track of "where a module is" through its Node metadata in moduleGraph
        // and have one container for all modules, like this? :
        // std::vector<std::unique_ptr<ModuleBase>> modules;
        std::vector<std::vector<std::unique_ptr<ProcessorBase>>> processors;
        std::array<std::vector<std::unique_ptr<ProcessorBase>>,3> effects;
        std::vector<std::vector<std::unique_ptr<ModulatorBase>>> modSources;

        std::vector<std::unique_ptr<RoutingProcessor>> chainPostGain;
        std::array<juce::AudioBuffer<float>, 10> chainPostGainBuffers;

        std::vector<leaf::tAudioRouting*> chain_to_lane_routings;
        std::vector<std::unique_ptr<RoutingProcessor>> effectPreGain;
        void beginEffectLaneFadeOut(int lane) noexcept;
        void beginEffectLaneFadeIn(int lane) noexcept;
        bool isEffectLaneSilent(int lane) const noexcept;

        std::vector<ModuleBase*> terminalAudioModules_;
        std::unordered_set<ModuleBase*> chainExitModules_;
        std::vector<RuntimeAudioConnection> laneBridgeAudioConnections_;
        void registerModule(ModuleBase* module);
        void unregisterModule(ModuleBase* module);
        ModuleBase* getModuleByNodeId(const juce::String& nodeId) const;

        void disconnectMapping(const electrosynth::mapping_change& change);
        void connectMapping (const electrosynth::mapping_change& change);
        ProcessorBase* getProcessorFromUUID(int uuid);
        ModulatorBase* getModulatorFromUUID(int uuid);
        std::shared_ptr<const RuntimeTopologySnapshot> getRuntimeTopologySnapshot() const noexcept;
        std::unique_ptr<ModuleGraph> moduleGraph_;
        std::map<juce::String, ModuleBase*> moduleRegistry_;
        std::map<juce::String, std::shared_ptr<ModulationInputState>> modulationInputs_;
        std::map<juce::String, std::shared_ptr<ModulationRuntimeState>> modulationStates_;
        std::vector<std::shared_ptr<ModulationRuntimeState>> retiredModulationStates_;
        mutable std::shared_ptr<const RuntimeTopologySnapshot> runtimeTopologySnapshot_;
        bool addModulationInput(const electrosynth::ConnectionRecord& record,
                                std::array<ModuleHeader*, MAX_NUM_VOICES>* source,
                                std::array<ModuleHeader*, MAX_NUM_VOICES>* destination,
                                int destinationParamIndex);
        void rebuildModulationMappings();
        void collectRetiredModulationStates();


     std::array<ModuleHeader*, MAX_NUM_VOICES>* getLeafProcessorFromUUID(int uuid);
      char memory[536870912]; //512 MB
      //char* memory;
      LEAF leaf;

      struct VoiceHandler {
            float voiceNote[MAX_NUM_VOICES];
            float voicePrevBend[MAX_NUM_VOICES];
            //tSimplePoly* voices[MAX_NUM_VOICES];
            tSimplePoly* voices;
            std::atomic<bool> voiceIsSounding[MAX_NUM_VOICES];
            bool mpeMode;
            int numVoicesActive;
            tStack* voiceOrder;
      };
      EventListenerRegistry eventListeners;
      std::unique_ptr<EnvModuleProcessor> MasterVoiceEnvelopeProcessor;
      VoiceHandler voiceHandler;
      void setOversamplingAmount(int oversampling_amount, int sample_rate);
      int last_oversampling_amount_;
      int last_sample_rate_;
      int buffer_size;
      int curr_sample_rate;
      juce::AudioBuffer<float> temp_voice_buffer{MAX_NUM_VOICES*2,1};
        std::array<juce::AudioBuffer<float>, 4> temp_fx_buffers;
      std::array<juce::AudioBuffer<float>, 3> laneProcessingBuffers;
      std::array<juce::AudioBuffer<float>, 3> laneSummedInputs;
      std::array<juce::String, 3> laneNodeIds {};
      std::array<effect_order::EffectLaneTransition, 3> effectLaneTransitions_;
      std::array<std::atomic<bool>, 3> effectLaneMuted_ {};
      std::array<std::atomic<bool>, 3> effectLanePreVca_ {};

      juce::UndoManager& undo;
      //benchmark::ProcessBlock benchmark;
//      Value* legato_;
//      Decimator* decimator_;
//      PeakMeter* peak_meter_;

//      std::unique_ptr<BufferDebugger> bufferDebugger;
      JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoundEngine)
  };
} // namespace vital
