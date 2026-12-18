#include "OscHQModuleProcessor.h"

#include "Identifiers.h"
#include "sound_engine.h"

OscHQModuleProcessor::OscHQModuleProcessor(
    electrosynth::SoundEngine* engine, const juce::ValueTree& valueTree, LEAF* leaf,
    juce::UndoManager* undoManager)
    : ProcessorStateBase(engine, leaf, valueTree, undoManager)
{
    state_.params.onCpuCycleCountChanged = [this] {
        if (onCpuCycleCountChanged)
            onCpuCycleCountChanged();
    };
}

void OscHQModuleProcessor::process()
{
    state_.getParameterListeners().callAudioThreadBroadcasters();
   // const uint16_t firstVoice = tStack_first(engine->voiceHandler.voiceOrder);
    //float glideOrigin = 0.0f;
   // if (firstVoice < MAX_NUM_MODULES)
        //glideOrigin = state_.params.modules[firstVoice]->pitchSmooth.curr;

    //int silentVoices = 0;
    for (int voice = 0; voice < engine->voiceHandler.numVoicesActive; ++voice) {
        auto* module = state_.params.modules[voice];


        tOscHQModule_setParameter(
            module, OscHQMidiPitch, engine->voiceHandler.voiceNote[voice] / 127.0f);

        //if (noVoicesSounding == 1 && module->portaType < 0.5f)
            //tOscHQModule_setGlideOrigin(module, module->pitchSmooth.dest);

        tOscHQModule_tick(module);
    }

    //noVoicesSounding = (silentVoices == 12) ? 1 : 0;
}
