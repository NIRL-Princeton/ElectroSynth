#include "StringBModuleProcessor.h"
#include "sound_engine.h"

void StringBModuleProcessor::process()
{
    state_.getParameterListeners().callAudioThreadBroadcasters();
    for (int voice = 0; voice < engine->voiceHandler.numVoicesActive; ++voice) {
        tStringBModule_setParameter(state_.params.modules[voice], StringBMIDIPitch,
                                    engine->voiceHandler.voiceNote[voice] / 127.0f);
        tStringBModule_tick(state_.params.modules[voice]);
    }
}
