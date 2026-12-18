#include "../source/common/module_type_info.h"
#include "../source/synthesis/framework/parameterArrays.h"
#include "../third_party/leaf_modules/processors/mapping.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Compressors are registered independently and accept modulation", "[modules][modulation]")
{
    constexpr auto aIndex = map.get<_tCompressorAModule>();
    constexpr auto bIndex = map.get<_tCompressorBModule>();
    REQUIRE(module_strings[aIndex] == "compressorA");
    REQUIRE(module_strings[bIndex] == "compressorB");
    REQUIRE(leaf::module_init_map[aIndex] == tCompressorAModule_init);
    REQUIRE(leaf::module_init_map[bIndex] == tCompressorBModule_init);
    REQUIRE(paramsAllArray[ModuleTypeCompressorAModule][CompressorAMix] == "mix");
    REQUIRE(paramsAllArray[ModuleTypeCompressorBModule][CompressorBMix] == "mix");

    _tCompressorAModule a {};
    _tCompressorBModule b {};
    a.header.moduleType = ModuleTypeCompressorAModule;
    b.header.moduleType = ModuleTypeCompressorBModule;
    leaf::tMapping_setParameter(&a, CompressorAMix, 0.25f);
    leaf::tMapping_setParameter(&b, CompressorBMix, 0.75f);
    REQUIRE(a.mix == 0.25f);
    REQUIRE(b.mix == 0.75f);
}

TEST_CASE("Compressors initially process audio like SoftClip", "[modules]")
{
    LEAF leaf {};
    char memory[65536] {};
    LEAF_init(&leaf, 44100.0f, memory, sizeof(memory));
    float params[MAX_NUM_PARAMS] {};
    tSoftClipModule softClip;
    tCompressorAModule a;
    tCompressorBModule b;
    tSoftClipModule_init(reinterpret_cast<void**>(&softClip), params, 1, &leaf);
    tCompressorAModule_init(reinterpret_cast<void**>(&a), params, 2, &leaf);
    tCompressorBModule_init(reinterpret_cast<void**>(&b), params, 3, &leaf);
    REQUIRE(a->header.moduleType == ModuleTypeCompressorAModule);
    REQUIRE(b->header.moduleType == ModuleTypeCompressorBModule);
    tSoftClipModule_setParameter(softClip, SoftClipMix, 0.65f);
    tCompressorAModule_setParameter(a, CompressorAMix, 0.65f);
    tCompressorBModule_setParameter(b, CompressorBMix, 0.65f);

    for (float sample : {0.25f, -0.5f, 0.0f, 0.9f})
    {
        softClip->header.inputs[0] = sample;
        a->header.inputs[0] = sample;
        b->header.inputs[0] = sample;
        tSoftClipModule_tick(softClip);
        tCompressorAModule_tick(a);
        tCompressorBModule_tick(b);
        REQUIRE(a->header.outputs[0].load() == Catch::Approx(softClip->header.outputs[0].load()));
        REQUIRE(b->header.outputs[0].load() == Catch::Approx(softClip->header.outputs[0].load()));
    }
    tSoftClipModule_free(reinterpret_cast<void**>(&softClip));
    tCompressorAModule_free(reinterpret_cast<void**>(&a));
    tCompressorBModule_free(reinterpret_cast<void**>(&b));
}
