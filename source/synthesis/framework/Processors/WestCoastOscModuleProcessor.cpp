//
// Created by Jeff Snyder on 12/9/26.
//

#include "WestCoastOscModuleProcessor.h"
#include "Identifiers.h"
#include "sound_engine.h"

WCOscModuleProcessor::WCOscModuleProcessor(electrosynth::SoundEngine* engine,const juce::ValueTree &v, LEAF *leaf,juce::UndoManager* um) :ProcessorStateBase(engine,leaf,v,um)
{

}

void WCOscModuleProcessor::process ()
{
    state_.getParameterListeners().callAudioThreadBroadcasters();
    int numSamples = 1;

    uint16_t myIndex = tStack_first(engine->voiceHandler.voiceOrder);

    int counter = 0;
    for (int v = 0; v < engine->voiceHandler.numVoicesActive; v++) {



        tWCOscModule_setParameter(state_.params.modules[v], WCOscPitch,engine->voiceHandler.voiceNote[v]/127.f );



        for (int i = 0; i < numSamples; i++) {

            tWCOscModule_tick(state_.params.modules[v]);

        }
    }

}
