#include "MIDIPitchControlModuleProcessor.h"

#include "sound_engine.h"

MIDIPitchControlModuleProcessor::MIDIPitchControlModuleProcessor(
    electrosynth::SoundEngine* engine, juce::ValueTree& state, LEAF* leaf, juce::UndoManager* undoManager)
    : ModulatorStateBase(engine, leaf, state, undoManager)
{
}

void MIDIPitchControlModuleProcessor::process()
{
    for (int voice = 0; voice < engine->voiceHandler.numVoicesActive; ++voice) {
        if (!engine->voiceHandler.voiceIsSounding[voice])
            continue;
        tMIDIPitchControlModule_setParameter(state_.params.modules[voice], MIDIPitchControlPitch, engine->voiceHandler.voiceNote[voice] / 127.f);
        tMIDIPitchControlModule_tick(state_.params.modules[voice]);
    }
}
