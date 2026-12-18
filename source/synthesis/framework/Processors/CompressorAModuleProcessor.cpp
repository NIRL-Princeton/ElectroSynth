//
// Created by Jeff Snyder on 1/7/26.
//

#include "CompressorAModuleProcessor.h"


CompressorAModuleProcessor::CompressorAModuleProcessor(electrosynth::SoundEngine* engine,const juce::ValueTree &v, LEAF *leaf,juce::UndoManager* um) : ProcessorStateBase(engine,leaf,v,um)
{
}
#include "sound_engine.h"
void CompressorAModuleProcessor::process()
{
    int numSamples = 1;
    //buffer.clear();
    //    auto* samplesL = buffer.getReadPointer(0);

    for (int v = 0; v < engine->voiceHandler.numVoicesActive; v++) {
        for (int i = 0; i < numSamples; i++)
        {
            tCompressorAModule_tick(state_.params.modules[v]);
        }

    }
}
