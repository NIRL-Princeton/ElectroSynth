#include "NonlinearShaperModuleProcessor.h"
#include "sound_engine.h"

NonlinearShaperModuleProcessor::NonlinearShaperModuleProcessor(electrosynth::SoundEngine* engine,
                                                               const juce::ValueTree& value_tree, LEAF* leaf,
                                                               juce::UndoManager* undo_manager)
    : ProcessorStateBase(engine, leaf, value_tree, undo_manager)
{
}

void NonlinearShaperModuleProcessor::process()
{
    for (int voice = 0; voice < engine->voiceHandler.numVoicesActive; ++voice)
        tNonlinearShaperModule_tick(state_.params.modules[voice]);
}
