#include "synth_base.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Processor initialization queue accepts large state restores", "[loading]")
{
    SynthBase::ProcessorInitQueue queue;
    constexpr int numTasks = 32;
    int initializedTasks = 0;

    for (int i = 0; i < numTasks; ++i)
        REQUIRE(queue.enqueue(SynthBase::AudioThreadAction([&initializedTasks] {
            ++initializedTasks;
        })));

    SynthBase::AudioThreadAction task;
    while (queue.try_dequeue(task))
        task();

    REQUIRE(initializedTasks == numTasks);
}