#include "RoutingProcessor.h"
#include <catch2/catch_test_macros.hpp>

namespace {
struct TestRoutingProcessor {
    std::uint64_t instanceId;
    std::uint64_t getInstanceId() const noexcept { return instanceId; }
};
}

TEST_CASE("Stale chain-router cleanup leaves a replacement router in its slot", "[routing][loading]")
{
    auto oldRouter = std::make_unique<TestRoutingProcessor>(TestRoutingProcessor{1});
    const auto staleInstanceId = oldRouter->getInstanceId();
    std::unique_ptr<TestRoutingProcessor> slot =
        std::make_unique<TestRoutingProcessor>(TestRoutingProcessor{2});
    auto* replacement = slot.get();

    auto removed = routing_detail::takeIfInstanceMatches(slot, staleInstanceId);

    REQUIRE(removed == nullptr);
    REQUIRE(slot.get() == replacement);

    auto current = routing_detail::takeIfInstanceMatches(slot, replacement->getInstanceId());
    REQUIRE(current.get() == replacement);
    REQUIRE(slot == nullptr);
}