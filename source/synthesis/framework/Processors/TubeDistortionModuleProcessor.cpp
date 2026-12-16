#include "TubeDistortionModuleProcessor.h"
#include "sound_engine.h"

TubeDistortionModuleProcessor::TubeDistortionModuleProcessor(electrosynth::SoundEngine* engine,
                                                             const juce::ValueTree& value_tree, LEAF* leaf,
                                                             juce::UndoManager* undo_manager)
    : ProcessorStateBase(engine, leaf, value_tree, undo_manager)
{
}

void TubeDistortionModuleProcessor::process()
{
    for (int voice = 0; voice < engine->voiceHandler.numVoicesActive; ++voice)
        tTubeDistortionModule_tick(state_.params.modules[voice]);
}
