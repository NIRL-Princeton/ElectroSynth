//
// Created by Davis Polito on 1/27/25.
//

#ifndef ELECTORSYNTH_MODULE_TYPE_INFO_H
#define ELECTORSYNTH_MODULE_TYPE_INFO_H
// Helper struct to store type-value pairs
#include <type_traits>
#include <string>
#include <array>
#include "processors/funcmaps.h"
template <typename T, int Value>
struct TypeValuePair {
    using type = T;
    static constexpr int value = Value;
};




// Compile-time map implementation
template <typename... Pairs>
struct TypeMap {
    // Constructor to initialize the TypeMap
    constexpr TypeMap(Pairs...) {}

    // Function to get value for type T
    template <typename T>
    static constexpr int get() {
        static_assert((std::is_same_v<T, typename Pairs::type> || ...), "Type not found in map");
        return get_impl<T, Pairs...>();
    }

private:
    // Recursively check the pairs and return the value if the type matches
    template <typename T, typename Pair, typename... Rest>
    static constexpr int get_impl() {
        if constexpr (std::is_same_v<T, typename Pair::type>) {
            return Pair::value;
        } else {
            return get_impl<T, Rest...>();
        }
    }

    // Base case: type not found
    template <typename T>
    static constexpr int get_impl() {
        static_assert(sizeof...(Pairs) > 0, "Type not found in map");
        return -1; // This line is never reached
    }
};

// Define your map using initializer syntax
constexpr TypeMap map{
    TypeValuePair<_tOscModule, 0>{},
    TypeValuePair<_tFiltModule, 1>{},
    TypeValuePair<_tEnvModule, 2>{},
    TypeValuePair<_tLFOModule, 3>{},
    TypeValuePair<_tStringModule, 4>{},
    TypeValuePair<_tVCAModule, 5>{},
    TypeValuePair<_tSoftClipModule, 6>{},
    TypeValuePair<_tDelayModule, 7>{},
    TypeValuePair<_tNoiseModule, 8>{},
    TypeValuePair<_tSimpNoiseModule, 9>{},
    TypeValuePair<_tPerlNoiseModule, 10>{},
    TypeValuePair<_tSineModule, 11>{},
    TypeValuePair<_tSampleAndHoldModule, 12>{},
    TypeValuePair<_tSimpleEnvModule, 13>{},
    TypeValuePair<_tADEnvModule, 14>{},
    TypeValuePair<_tControlModule, 15>{},
    TypeValuePair<_tWCOscModule, 16>{},
    TypeValuePair<_tWCOsc2Module, 17>{},
    TypeValuePair<_tTubeDistortionModule, 18>{},
    TypeValuePair<_tWavefolderModule, 19>{},
    TypeValuePair<_tNonlinearShaperModule, 20>{},
    TypeValuePair<_tTubeDistortion2Module, 21>{},
    TypeValuePair<_tStringBModule, 22>{},
    TypeValuePair<_tStringCModule, 23>{},
    TypeValuePair<_tMIDIPitchControlModule, 24>{},
    TypeValuePair<_tOscHQModule, 25>{},
    TypeValuePair<_tCompressorAModule, 26>{},
    TypeValuePair<_tCompressorBModule, 27>{},
};
const std::array<std::string, 28> module_strings = { "osc", "filt", "env", "lfo","string","vca", "softclip", "delay", "noise", "simpNos", "perlNos", "sine", "sampHold", "simpEnv", "ADEnv", "control", "WCOsc", "WCOsc2", "tubeDistortion", "wavefolder", "nonlinearShaper", "tubeDistortion2", "stringB", "stringC", "midiPitchControl", "oscHQ", "compressorA", "compressorB"};


#endif //ELECTORSYNTH_MODULE_TYPE_INFO_H
