#include <catch2/catch_test_macros.hpp>

#include "synthesis/synth_engine/EffectLaneOutputRouting.h"

TEST_CASE("Effect lane mute suppresses only its master output") {
    using electrosynth::audio::shouldMixTerminalToMaster;
    using electrosynth::audio::shouldSetEffectLaneChainEnd;

    CHECK(shouldMixTerminalToMaster(-1, true));
    CHECK(shouldMixTerminalToMaster(0, false));
    CHECK_FALSE(shouldMixTerminalToMaster(1, true));
    CHECK_FALSE(shouldSetEffectLaneChainEnd(-1, true));
    CHECK_FALSE(shouldSetEffectLaneChainEnd(0, false));
    CHECK(shouldSetEffectLaneChainEnd(1, true));
}

TEST_CASE("Effect lane pre and post positions apply master VCA once") {
    using electrosynth::audio::shouldApplyMasterVcaToConnection;
    using electrosynth::audio::shouldApplyMasterVcaToTerminal;

    CHECK(shouldApplyMasterVcaToConnection(true, -1, false));
    CHECK(shouldApplyMasterVcaToConnection(true, 0, false));
    CHECK_FALSE(shouldApplyMasterVcaToConnection(true, 0, true));
    CHECK_FALSE(shouldApplyMasterVcaToConnection(false, 0, true));

    CHECK(shouldApplyMasterVcaToTerminal(false, 0, true));
    CHECK_FALSE(shouldApplyMasterVcaToTerminal(false, 0, false));
    CHECK(shouldApplyMasterVcaToTerminal(true, -1, false));
}