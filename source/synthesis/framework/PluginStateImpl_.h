//
// Created by Davis Polito on 8/26/24.
//

#ifndef ELECTROSYNTH_PLUGINSTATEIMPL__H
#define ELECTROSYNTH_PLUGINSTATEIMPL__H

#pragma once
#include <juce_core/juce_core.h>

#include <chowdsp_plugin_state/chowdsp_plugin_state.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <new>
#include <string_view>

#include <iostream>
#include "module_type_info.h"
#include "processors/funcmaps.h"
constexpr std::array<float,MAX_NUM_PARAMS> createArray() {
    std::array<float, MAX_NUM_PARAMS> arr{};
    for (int i = 0; i < arr.size(); ++i) {
        arr[i] = 0.5;
    }
    return arr;
}
constexpr std::array< float,MAX_NUM_PARAMS> empty_params =createArray();
//constexpr std::array<float,MAX_NUM_PARAMS> createArray() {
//    std::array<float, MAX_NUM_PARAMS> arr{};
//    for (int i = 0; i < arr.size(); ++i) {
//        arr[i] = 0.5;
//    }
//    return arr;
//}
//constexpr std::array< float,MAX_NUM_PARAMS> empty_params =createArray();

//reinterepret_cast is undefined behavior as soo nas you do anyhting with it.
//should change this to not use it
template <typename T>
struct LEAFParams : public chowdsp::ParamHolder
{
    LEAFParams ( LEAF* leaf) : chowdsp::ParamHolder(module_strings[map.get<T>()])
    {
        //reinterpret_cast<T> allows for type unsafe casting
        std::array<float,MAX_NUM_PARAMS> mutable_params = empty_params;
        int uuid = getNextUuid(leaf);

        for (int i = 0; i < MAX_NUM_VOICES; ++i) {
            leaf::module_init_map[map.get<T>()](reinterpret_cast<void**>(&modules[i]), mutable_params.data(), uuid, leaf);
            // for (int i = 0; i < MAX_NUM_PARAMS; ++i) {
            //     &processors[i].inParameters

            headers[i]=reinterpret_cast<ModuleHeader *>(modules[i]);

            auto* header = reinterpret_cast<ModuleHeader*>(modules[i]);  // header is first member => offset 0
            auto params = header->params;

            for (int j = 0; j < MAX_NUM_PARAMS; ++j)
                all_params[j][i] = &params[j];
        }
    }
    std::array<std::array<std::atomic<float>**,MAX_NUM_VOICES>,MAX_NUM_PARAMS> all_params;
    std::array<ModuleHeader*, MAX_NUM_VOICES> headers {};
    T* modules[MAX_NUM_VOICES];

    void setModuleSampleRate (float sampleRate)
    {
        for (auto* module : modules)
        {
            if (module == nullptr)
                continue;

            if constexpr (std::is_same_v<T, _tOscModule>)
                tOscModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tOscHQModule>)
                tOscHQModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tFiltModule>)
                tFiltModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tEnvModule>)
                tEnvModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tLFOModule>)
                tLFOModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tStringModule>)
                tStringModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tStringBModule>)
                tStringBModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tStringCModule>)
                tStringCModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tVCAModule>)
                tVCAModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tSoftClipModule>)
                tSoftClipModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tCompressorAModule>)
                tCompressorAModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tCompressorBModule>)
                tCompressorBModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tTubeDistortionModule>)
                tTubeDistortionModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tTubeDistortion2Module>)
                tTubeDistortion2Module_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tWavefolderModule>)
                tWavefolderModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tNonlinearShaperModule>)
                tNonlinearShaperModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tDelayModule>)
                tDelayModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tNoiseModule>)
                tNoiseModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tSimpNoiseModule>)
                tSimpNoiseModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tPerlNoiseModule>)
                tPerlinNoiseModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tSineModule>)
                tSineModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tSampleAndHoldModule>)
                tSampleAndHoldModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tSimpleEnvModule>)
                tSimpleEnvModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tWCOscModule>)
                tWCOscModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tWCOsc2Module>)
                tWCOsc2Module_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tADEnvModule>)
                tADEnvModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tControlModule>)
                tControlModule_setSampleRate (module, sampleRate);
            else if constexpr (std::is_same_v<T, _tMIDIPitchControlModule>)
                tMIDIPitchControlModule_setSampleRate (module, sampleRate);
        }
    }
};

template <typename ParamHolderType>
void setModuleSampleRates (ParamHolderType& params, float sampleRate)
{
    if constexpr (requires { params.setModuleSampleRate (sampleRate); })
        params.setModuleSampleRate (sampleRate);

    params.doForAllParameterContainers(
        [] (auto&) {},
        [sampleRate] (auto& nestedParams) {
            setModuleSampleRates (nestedParams, sampleRate);
        });
}

// Trait to detect whether a type derives from LEAFParams<T> for any T

// Holds ParameterState as a base so it outlives chowdsp::PluginState (and its
// ParameterListeners) when both are bases of PluginStateImpl_. C++ destroys
// bases in reverse declaration order, so declaring this first means it is
// destroyed last — after ParameterListeners::~ParameterListeners() has finished
// calling removeListener() on the parameter objects.
template <typename ParameterState>
struct ParamOwner {
    explicit ParamOwner(LEAF* leaf) : params(leaf) {}
    ParameterState params;
};

    /**
 * Template type to hold a plugin's state.
 *
 * @tparam ParameterState       Struct containing all of the plugin's parameters as chowdsp::OptionalPointer's.
 * @tparam NonParameterState    Struct containing all of the plugin's non-parameter state as StateValue objects.
 * @tparam Serializer           A type that implements chowdsp::BaseSerializer (JSONSerializer by default)
 */
    template <typename ParameterState, typename NonParameterState = chowdsp::NonParamState, typename Serializer = chowdsp::XMLSerializer>
class PluginStateImpl_ : private ParamOwner<ParameterState>, public chowdsp::PluginState
    {
        static_assert (std::is_base_of_v<chowdsp::ParamHolder,ParameterState>, "ParameterState must be a chowdsp::ParamHolder!");
        static_assert (std::is_base_of_v<chowdsp::NonParamState, NonParameterState>, "NonParameterState must be a chowdsp::NonParamState!");

    public:
        using ParamOwner<ParameterState>::params;

        /** Constructs a plugin state with no processor */
        explicit PluginStateImpl_ (LEAF* leaf, juce::UndoManager* um = nullptr);

        /** Constructs the state and adds all the state parameters to the given processor */
        explicit PluginStateImpl_ ( LEAF* leaf, juce::AudioProcessor& proc, juce::UndoManager* um = nullptr);

        /** Serializes the plugin state to the given MemoryBlock */
        void serialize (juce::MemoryBlock& data) const override;

        /** Deserializes the plugin state from the given MemoryBlock */
        void deserialize (const juce::MemoryBlock& data) override;

        /** Serializer */
        template <typename>
        static typename Serializer::SerializedType serialize (const PluginStateImpl_& object);

        /** Deserializer */
        template <typename>
        static void deserialize (typename Serializer::DeserializedType serial, PluginStateImpl_& object);

        /** Returns the plugin non-parameter state */
        [[nodiscard]] chowdsp::NonParamState& getNonParameters() override;

        /** Returns the plugin non-parameter state */
        [[nodiscard]] const chowdsp::NonParamState& getNonParameters() const override;

        NonParameterState nonParams;

    private:
        chowdsp::Version pluginStateVersion {};

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginStateImpl_)
    };

template <typename ParameterPointer>
void applyParameterSetter(ParameterPointer& parameter)
{
    if (parameter == nullptr || parameter->setFunc == nullptr)
        return;

    if constexpr (requires { parameter->getIndex(); })
        parameter->setFunc(parameter->convertTo0to1(parameter->getIndex()));
    else if constexpr (requires { parameter->get(); parameter->convertTo0to1(parameter->get()); })
        parameter->setFunc(parameter->convertTo0to1(parameter->get()));

    if constexpr (requires { parameter->resetSmootherToCurrentValue(); })
        parameter->resetSmootherToCurrentValue();
}

template <typename ParamHolderType>
void applyParameterSetters(ParamHolderType& params)
{
    params.doForAllParameterContainers(
        [] (auto& parameters) {
            for (auto& parameter : parameters)
                applyParameterSetter(parameter);
        },
        [] (auto& nestedParams) {
            applyParameterSetters(nestedParams);
        });
}

template <typename ParamHolderType>
void prepareParameterSmoothers (ParamHolderType& params, double sampleRate)
{
    params.doForAllParameterContainers(
        [sampleRate] (auto& parameters) {
            for (auto& parameter : parameters)
            {
                if constexpr (requires { parameter->prepareSmoother (sampleRate); })
                    parameter->prepareSmoother (sampleRate);
            }
        },
        [sampleRate] (auto& nestedParams) {
            prepareParameterSmoothers (nestedParams, sampleRate);
        });
}

template <typename ParamHolderType>
void processParameterSmoothers (ParamHolderType& params)
{
    params.doForAllParameterContainers(
        [] (auto& parameters) {
            for (auto& parameter : parameters)
            {
                if constexpr (requires { parameter->processSmoother(); })
                    parameter->processSmoother();
            }
        },
        [] (auto& nestedParams) {
            processParameterSmoothers (nestedParams);
        });
}

    template <typename ParameterState, typename NonParameterState, typename Serializer>
    PluginStateImpl_<ParameterState,  NonParameterState, Serializer>::PluginStateImpl_ (LEAF* leaf, juce::UndoManager* um)
        : ParamOwner<ParameterState>(leaf)
    {
        initialise (params, nullptr, um);
    }

    template <typename ParameterState, typename NonParameterState, typename Serializer>
    PluginStateImpl_<ParameterState,  NonParameterState, Serializer>::PluginStateImpl_ ( LEAF* leaf, juce::AudioProcessor& proc, juce::UndoManager* um)
        : ParamOwner<ParameterState>(leaf)
    {
        initialise (params, &proc, um);
    }

    template <typename ParameterState, typename NonParameterState, typename Serializer>
    void PluginStateImpl_<ParameterState,  NonParameterState, Serializer>::serialize (juce::MemoryBlock& data) const
    {
        chowdsp::Serialization::serialize<Serializer> (*this, data);
    }

    template <typename ParameterState, typename NonParameterState, typename Serializer>
    void PluginStateImpl_<ParameterState,  NonParameterState, Serializer>::deserialize (const juce::MemoryBlock& data)
    {
        callOnMainThread (
            [this, data]
            {
                chowdsp::Serialization::deserialize<Serializer> (data, *this);

                params.applyVersionStreaming (pluginStateVersion);
                if (nonParams.versionStreamingCallback != nullptr)
                    nonParams.versionStreamingCallback (pluginStateVersion);

                getParameterListeners().updateBroadcastersFromMessageThread();

                if (undoManager != nullptr)
                    undoManager->clearUndoHistory();
            });
    }

    /** Serializer */
    template <typename ParameterState, typename NonParameterState, typename Serializer>
    template <typename>
    typename Serializer::SerializedType PluginStateImpl_<ParameterState,  NonParameterState, Serializer>::serialize (const PluginStateImpl_& object)
    {
        auto serial = Serializer::template serialize<Serializer, chowdsp::ParamHolder> (object.params);
        return serial;
    }

    /** Deserializer */
    template <typename ParameterState, typename NonParameterState, typename Serializer>
    template <typename>
    void PluginStateImpl_<ParameterState,  NonParameterState, Serializer>::deserialize (typename Serializer::DeserializedType serial, PluginStateImpl_& object)
    {
        enum
        {
            nonParamStateChildIndex,
            paramStateChildIndex,
            expectedNumChildElements,
        };

        // if (Serializer::getNumChildElements (serial) != expectedNumChildElements)
        // {
        //     jassertfalse; // state load error!
        //     return;
        // }

        //if ( Serializer::getChildElement (serial, object.params.getName()))
            Serializer::template deserialize<Serializer, ParameterState> (serial, object.params);
    }

    template <typename ParameterState, typename NonParameterState, typename Serializer>
    chowdsp::NonParamState& PluginStateImpl_<ParameterState,  NonParameterState, Serializer>::getNonParameters()
    {
        return nonParams;
    }

    template <typename ParameterState, typename NonParameterState, typename Serializer>
    const chowdsp::NonParamState& PluginStateImpl_<ParameterState,  NonParameterState, Serializer>::getNonParameters() const
    {
        return nonParams;
    }
#endif //ELECTROSYNTH_PLUGINSTATEIMPL__H
