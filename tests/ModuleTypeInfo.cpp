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