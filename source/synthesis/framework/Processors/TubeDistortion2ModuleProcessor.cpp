#include "TubeDistortion2ModuleProcessor.h"
#include "sound_engine.h"

TubeDistortion2ModuleProcessor::TubeDistortion2ModuleProcessor(electrosynth::SoundEngine* engine,
                                                               const juce::ValueTree& value_tree, LEAF* leaf,
                                                               juce::UndoManager* undo_manager)
    : ProcessorStateBase(engine, leaf, value_tree, undo_manager)
{
}

void TubeDistortion2ModuleProcessor::process()
{
    for (int voice = 0; voice < engine->voiceHandler.numVoicesActive; ++voice)
        tTubeDistortion2Module_tick(state_.params.modules[voice]);
}
