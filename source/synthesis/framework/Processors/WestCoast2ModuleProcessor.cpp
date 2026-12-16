//
// Created by Jeff Snyder on 12/9/26.
//

#include "WestCoast2ModuleProcessor.h"
#include "Identifiers.h"
#include "sound_engine.h"

WCOsc2ModuleProcessor::WCOsc2ModuleProcessor(electrosynth::SoundEngine* engine,
                                             const juce::ValueTree& value_tree, LEAF* leaf,
                                             juce::UndoManager* undo_manager)
    : ProcessorStateBase(engine, leaf, value_tree, undo_manager)
{
}

void WCOsc2ModuleProcessor::process()
{
    state_.getParameterListeners().callAudioThreadBroadcasters();
    constexpr int numSamples = 1;

    for (int voice = 0; voice < engine->voiceHandler.numVoicesActive; ++voice) {
        tWCOsc2Module_setParameter(state_.params.modules[voice], WCOsc2Pitch,
                                   engine->voiceHandler.voiceNote[voice] / 127.0f);

        for (int sample = 0; sample < numSamples; ++sample)
            tWCOsc2Module_tick(state_.params.modules[voice]);
    }
}
