#include "StringCModuleProcessor.h"
#include "sound_engine.h"

void StringCModuleProcessor::process()
{
    state_.getParameterListeners().callAudioThreadBroadcasters();
    for (int voice = 0; voice < engine->voiceHandler.numVoicesActive; ++voice) {
        tStringCModule_setParameter(state_.params.modules[voice], StringCMIDIPitch,
                                    engine->voiceHandler.voiceNote[voice] / 127.0f);
        tStringCModule_tick(state_.params.modules[voice]);
    }
}
