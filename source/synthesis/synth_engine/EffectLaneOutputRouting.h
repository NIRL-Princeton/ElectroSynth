#pragma once

namespace electrosynth::audio {

constexpr bool shouldMixTerminalToMaster(int effectLane, bool effectLaneMuted) noexcept {
    return effectLane < 0 || !effectLaneMuted;
}

constexpr bool shouldSetEffectLaneChainEnd(int effectLane, bool effectLaneMuted) noexcept {
    return effectLane >= 0 && effectLaneMuted;
}

constexpr bool shouldApplyMasterVcaToConnection(bool sourceIsChainExit,
                                                int destinationEffectLane,
                                                bool destinationLanePreVca) noexcept {
    return sourceIsChainExit
        && !(destinationEffectLane >= 0 && destinationLanePreVca);
}

constexpr bool shouldApplyMasterVcaToTerminal(bool isChainExit,
                                              int effectLane,
                                              bool effectLanePreVca) noexcept {
    return isChainExit || (effectLane >= 0 && effectLanePreVca);
}

} // namespace electrosynth::audio