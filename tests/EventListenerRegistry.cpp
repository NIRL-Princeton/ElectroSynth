#include "../source/synthesis/synth_engine/event_listener_registry.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Event listeners track only enabled modules and are removed with their owners", "[midi]")
{
    EventListenerRegistry registry;
    constexpr int registrationAttempts = 183;
    constexpr int enabledListeners = 29;
    std::vector<EventListenerRegistry::VoiceHeaders> modules(registrationAttempts);
    std::array<int, registrationAttempts> tokens {};

    for (int i = 0; i < registrationAttempts; ++i) {
        modules[i].fill(reinterpret_cast<ModuleHeader*>(&tokens[i]));
        registry.add(&modules[i], i < enabledListeners);
    }

    int dispatchCount = 0;
    registry.forEach(0, [&dispatchCount](ModuleHeader*) {
        ++dispatchCount;
    });
    REQUIRE(dispatchCount == enabledListeners);

    registry.remove(&modules[0]);
    registry.remove(&modules[enabledListeners]);
    dispatchCount = 0;
    registry.forEach(0, [&dispatchCount](ModuleHeader*) {
        ++dispatchCount;
    });
    REQUIRE(dispatchCount == enabledListeners - 1);
}