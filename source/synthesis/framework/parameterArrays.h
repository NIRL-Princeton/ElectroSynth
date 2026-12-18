    //
// Created by Davis Polito on 1/20/25.
//

#ifndef ELECTORSYNTH_PARAMETERARRAYS_H
#define ELECTORSYNTH_PARAMETERARRAYS_H
//only include this in the sound_engine.cpp file so that it only creates one instance
#include <array>
#include <string>
#include <vector>
// typedef enum {
//     ModuleTypeOscModule,
//     ModuleTypeLFOModule,
//     ModuleTypeEnvModule,
//     ModuleTypeFilterModule,
//     ModuleTypeStringModule,
//     ModuleTypeVCAModule,
//
// } ModuleType;
// Keep this array in exactly the same order as ModuleType in defs.h.
const std::array<std::vector<std::string>, 28> paramsAllArray =
{
    {
        // oscillator

        {
            "eventWatch",
            "midiPitch", // OscMidiPitch
            "harmonic", // OscHarmonic
            "pitch", // OscPitchOffset
            "pitchfine", // OscPitchFine
            "freqoffset", // OscFreqOffset
            "shape", // OscShapeParam
            "oscType", // OscType
            "gain", // OscAmpParam
            "glide", // OscGlide
            "harmonicStepped", // OscStepped
            "pitchStepped", // OscSyncMode (undefined / not modulatable )
            "syncMode", // OscSyncIn (undefined / not modulatable )
            "syncIn", // OscPortaType (always or not always)
            "amp",
            "octave",
            "" // OscNumParams (typically represents the count, no corresponding parameter)
        },

        // lfo
        {
            "eventWatch",
            "rate",
            "shape",
            "phase",
            "oscType",
            "lowOrHigh",
            "syncToNoteOn"},

        // envelope
        {
            "eventWatch", // EnvEventWatchFlag
            "attack",     // EnvAttack
            "decay",      // EnvDecay
            "sustain",    // EnvSustain
            "release",    // EnvRelease
            "leak",       // EnvLeak
            "shape",      // EnvShape
            "velocity"    // EnvVelocitySense
        },

        // filter
        {
            "eventWatch", // FiltEventWatchFlag
            "midiPitch", // FiltMidiPitch
            "cutoff", // FiltCutoff
            "resonance", // FiltResonance
            "filterType", // FiltType
            "keyfollow", // FiltKeyfollow
            "gain", // FiltGain
            "filtMix", // FiltAudioInput
            "" // FiltNumParams (placeholder)
        },

        // string
        {
            "eventWatch",    // StringEventWatchFlag
            "dampFreq",    // StringOversample
            "freqOffset",          // StringMIDIPitch
            "decay",      // StringDampFreq
            "targetLevel",   // StringTargetLevel
            "levelSmooth",   // StringLevelSmooth
            "levelStrength", // StringLevelStrength
            "pickupPoint",   // StringPickupPoint
            "levelMode",     // StringLevelMode
            "rippleGain",    // StringRippleGain
            "rippleDelay",   // StringRippleDelay
            "pluckPosition",  // StringPluckPosition
            "octave",
            ""
        },

        // VCA
        {
            "eventWatch",    //
            "CVOffset",
            "amp",
            "gain",
            "routing",
            "audioInput",
            ""
        },
        // softclip
        {
            "eventWatch", //
           "inputGain", // OscHarmonic
           "offset", // OscPitchOffset
           "shape", // OscPitchFine
           "outputGain", // OscFreqOffset
            "mix",
           "" // OscNumParams (typically represents the count, no corresponding parameter)
        },

        // delay
        {
            "eventWatch",//DelayEventWatchFlag,
            "delayTime",//     DelayTime,
            "delayHP",//    DelayHPCutoff,
            "delayLP",//    DelayLPCutoff,
            "delayFB",//    DelayFeedback,
            "delayGain",//    DelayGain,
            "delayMix",
            ""    //DelayNumParams

        },

        // noise
        {
            "eventWatch",
            "gain",
            "tilt",
            "peakGain",
            "peakFreq",
            "peakBandwidth",
            "keyFollow",
            "glide",
            "portaType",
            "midiPitch"
        },

        // simpleNoise
        {
            "eventWatch",
            "amp"
        },

        // perlinNoise
        {
            "eventWatch",
            "amp",
            "rateHz",
            "energy"
        },

        // sine
        {
            "eventWatch",
            "harmonic",
            "pitchFine",
            "pitch",
            "freqOffset",
            "amp",
            "gain"
        },

        // sample and hold
        {
            "eventWatch",
            "threshold",
            "frequency",
            "durRand",
            "gain",
            "mix",
            ""
        },

        // simple envelope
        {
            "eventWatch", // EnvEventWatchFlag
            "velocity",   // EnvVelocitySense
            "attack",     // EnvAttack
            "decay",      // EnvDecay
            "sustain",    // EnvSustain
            "release",    // EnvRelease
            "leak",       // EnvLeak
            "attackShape" ,   // EnvVelocitySense
            "decayShape"
        },
        // AD envelope
        {
            "eventWatch",
            "attack",
            "decay",
            "velocity"
        },
        // control input (knobs, cc's, etc)
            {
            "eventWatch", // ControlEventWatchFlag
            "ccParam",     // ControlCCParam
            "ccValue"      // ControlCCValue
        },
        // String B
        {
            "eventWatch", "oversample", "midiPitch", "freq", "waveLength", "dampFreq", "decay",
            "targetLevel", "levelSmooth", "levelStrength", "pickupPoint", "levelMode", "rippleGain",
            "rippleDelay", "pluckPosition", ""
        },
        // String C
        {
            "eventWatch", "oversample", "midiPitch", "freq", "waveLength", "dampFreq", "decay",
            "targetLevel", "levelSmooth", "levelStrength", "pickupPoint", "levelMode", "rippleGain",
            "rippleDelay", "pluckPosition", ""
        },
        // West Coast Oscillator
        {
            "eventWatch", // WCOscEventWatchFlag
            "harmonic", // WCOscHarmonic
            "pitchFine", // WCOscPitchFine
            "pitch", // WCOscPitch
            "timbre", // WCOscTimbre
            "amp", // WCOscAmp
            "gain" // WCOscGain
        },
        // West Coast 2 Oscillator
        {
            "eventWatch",
            "harmonic",
            "pitchFine",
            "pitch",
            "even",
            "odd",
            "amp",
            "gain"
        },
        // Tube distortion
        {
            "eventWatch", "inputGain", "offset", "drive", "warmth", "aura", "outputGain", "mix", ""
        },
        // Wavefolder
        {
            "eventWatch", "inputGain", "offset", "shape", "outputGain", "mix", ""
        },
        // Nonlinear shaper
        {
            "eventWatch", "inputGain", "offset", "shape", "outputGain", "mix", ""
        },
        // Tube distortion 2
        {
            "eventWatch", "inputGain", "offset", "tube", "outputGain", "mix", ""
        },
        // MIDI pitch control
        {
            "eventWatch", "pitch", "min", "max", ""
        },
        // OscillatorHQ (high quality oscillator)
        {
            "eventWatch", "midiPitch", "harmonic", "pitch", "pitchfine", "freqoffset",
            "shape", "oscType", "gain",
            "syncMode", "amp", "octave", ""
        },
        // Compressor A
        {
            "eventWatch", "inputGain", "threshold", "ratio",   "attack","release","outputGain", "mix", ""
        },
        // Compressor B
        {
            "eventWatch", "inputGain", "intensity", "speed", "outputGain", "mix", ""
        }


    }

};

#endif //ELECTORSYNTH_PARAMETERARRAYS_H
