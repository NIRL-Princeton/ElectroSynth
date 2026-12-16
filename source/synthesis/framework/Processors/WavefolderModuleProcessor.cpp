#include "WavefolderModuleProcessor.h"
#include "sound_engine.h"

WavefolderModuleProcessor::WavefolderModuleProcessor(electrosynth::SoundEngine* engine,
                                                     const juce::ValueTree& value_tree, LEAF* leaf,
                                                     juce::UndoManager* undo_manager)
    : ProcessorStateBase(engine, leaf, value_tree, undo_manager)
{
}

void WavefolderModuleProcessor::process()
{
    for (int voice = 0; voice < engine->voiceHandler.numVoicesActive; ++voice)
        tWavefolderModule_tick(state_.params.modules[voice]);
}
