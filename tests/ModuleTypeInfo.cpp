#include "../source/common/module_type_info.h"
#include "../source/synthesis/framework/parameterArrays.h"
#include "../third_party/leaf_modules/processors/mapping.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("West Coast oscillator has a valid LEAF module type mapping", "[modules]")
{
    constexpr auto moduleIndex = map.get<_tWCOscModule>();

    REQUIRE(moduleIndex == 16);
    REQUIRE(moduleIndex >= 0);
    REQUIRE(static_cast<size_t>(moduleIndex) < module_strings.size());
    REQUIRE(module_strings[moduleIndex] == "WCOsc");
    REQUIRE(ModuleTypeWCOscModule == 18);
    REQUIRE(static_cast<size_t>(ModuleTypeWCOscModule) < paramsAllArray.size());
    REQUIRE(paramsAllArray[ModuleTypeWCOscModule][WCOscHarmonic] == "harmonic");
}

TEST_CASE("West Coast oscillator accepts modulation through the generic LEAF mapping setter", "[modules][modulation]")
{
    _tWCOscModule module {};
    module.header.moduleType = ModuleTypeWCOscModule;

    leaf::tMapping_setParameter(&module, WCOscAmp, 0.42f);

    REQUIRE(module.amp == 0.42f);
}

TEST_CASE("West Coast 2 oscillator is registered as an independent module", "[modules]")
{
    constexpr auto moduleIndex = map.get<_tWCOsc2Module>();

    REQUIRE(moduleIndex == 17);
    REQUIRE(moduleIndex >= 0);
    REQUIRE(static_cast<size_t>(moduleIndex) < module_strings.size());
    REQUIRE(module_strings[moduleIndex] == "WCOsc2");
    REQUIRE(leaf::module_init_map[moduleIndex] == tWCOsc2Module_init);
    REQUIRE(ModuleTypeWCOsc2Module == 19);
    REQUIRE(static_cast<size_t>(ModuleTypeWCOsc2Module) < paramsAllArray.size());
    REQUIRE(paramsAllArray[ModuleTypeWCOsc2Module][WCOsc2Harmonic] == "harmonic");
}

TEST_CASE("West Coast 2 oscillator accepts modulation through the generic LEAF mapping setter", "[modules][modulation]")
{
    _tWCOsc2Module module {};
    module.header.moduleType = ModuleTypeWCOsc2Module;

    leaf::tMapping_setParameter(&module, WCOsc2Amp, 0.42f);

    REQUIRE(module.amp == 0.42f);
}

TEST_CASE("Softclip variants are registered as independent modules", "[modules]")
{
    constexpr auto tubeDistortionIndex = map.get<_tTubeDistortionModule>();
    constexpr auto wavefolderIndex = map.get<_tWavefolderModule>();
    constexpr auto nonlinearShaperIndex = map.get<_tNonlinearShaperModule>();

    REQUIRE(tubeDistortionIndex == 18);
    REQUIRE(wavefolderIndex == 19);
    REQUIRE(nonlinearShaperIndex == 20);
    REQUIRE(module_strings[tubeDistortionIndex] == "tubeDistortion");
    REQUIRE(module_strings[wavefolderIndex] == "wavefolder");
    REQUIRE(module_strings[nonlinearShaperIndex] == "nonlinearShaper");
    REQUIRE(leaf::module_init_map[tubeDistortionIndex] == tTubeDistortionModule_init);
    REQUIRE(leaf::module_init_map[wavefolderIndex] == tWavefolderModule_init);
    REQUIRE(leaf::module_init_map[nonlinearShaperIndex] == tNonlinearShaperModule_init);
    REQUIRE(ModuleTypeTubeDistortionModule == 20);
    REQUIRE(ModuleTypeWavefolderModule == 21);
    REQUIRE(ModuleTypeNonlinearShaperModule == 22);
    REQUIRE(paramsAllArray[ModuleTypeTubeDistortionModule][TubeDistortionShape] == "shape");
    REQUIRE(paramsAllArray[ModuleTypeWavefolderModule][WavefolderShape] == "shape");
    REQUIRE(paramsAllArray[ModuleTypeNonlinearShaperModule][NonlinearShaperShape] == "shape");
}

TEST_CASE("Softclip variants accept modulation through the generic LEAF mapping setter", "[modules][modulation]")
{
    _tTubeDistortionModule tube {};
    tube.header.moduleType = ModuleTypeTubeDistortionModule;
    leaf::tMapping_setParameter(&tube, TubeDistortionMix, 0.25f);

    _tWavefolderModule wavefolder {};
    wavefolder.header.moduleType = ModuleTypeWavefolderModule;
    leaf::tMapping_setParameter(&wavefolder, WavefolderMix, 0.5f);

    _tNonlinearShaperModule nonlinear {};
    nonlinear.header.moduleType = ModuleTypeNonlinearShaperModule;
    leaf::tMapping_setParameter(&nonlinear, NonlinearShaperMix, 0.75f);

    REQUIRE(tube.mix == 0.25f);
    REQUIRE(wavefolder.mix == 0.5f);
    REQUIRE(nonlinear.mix == 0.75f);
}