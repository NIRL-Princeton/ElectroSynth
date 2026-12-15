#include <leaf-envelopes.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Changing tADSRE sample rate preserves configured stage times", "[envelopes]")
{
    LEAF leaf {};
    leaf.sampleRate = 44100.0f;
    leaf.invSampleRate = 1.0f / leaf.sampleRate;

    tADSRE envelope {};
    tADSRE_init(&leaf, &envelope, 10.0f, 100.0f, 0.5f, 50.0f, 0.2f, -0.2f);

    tADSRE_setSampleRate(&envelope, 48000.0f);

    REQUIRE(envelope.attackInc == Catch::Approx(1.0f / (48.0f * 10.0f)));
    REQUIRE(envelope.decayInc == Catch::Approx(1.0f / (48.0f * 100.0f)));
    REQUIRE(envelope.releaseInc == Catch::Approx(1.0f / (48.0f * 50.0f)));
}
