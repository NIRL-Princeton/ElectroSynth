//
// Created by Davis Polito on 1/27/25.
//

#include "LFOModuleProcessor.h"
#include "sound_engine.h"
#include  "LFOModule.h"
LFOModuleProcessor::LFOModuleProcessor(electrosynth::SoundEngine* engine,juce::ValueTree& vt, LEAF* leaf,juce::UndoManager *um)
    :ModulatorStateBase(engine,leaf,vt ,um)
{
    state_.params.onCpuCycleCountChanged = [this] {
        if (onCpuCycleCountChanged)
            onCpuCycleCountChanged();
    };
}

void LFOModuleProcessor::process() {
    for (int i = 0; i < engine->voiceHandler.numVoicesActive; i++) {
        if (!engine->voiceHandler.voiceIsSounding[i] && state_.params.modules[i]->syncNoteOn == 1)
        {
            //tLFOModule_setPhase(state_.params.modules[i], state_.params.modules[i]->phase);
            //tLFOModule_setParameter(state_.params.modules[i], LFOPhaseParam, state_.params.modules[i]->phase);
            //printf("SettingPHASE!\n");
        }

        tLFOModule_tick(state_.params.modules[i]);
    }
}
