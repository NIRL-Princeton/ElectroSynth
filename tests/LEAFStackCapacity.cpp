#include <leaf-midi.h>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("tStack_add retains only the newest entries within capacity", "[leaf][midi]")
{
    tStack stack {};
    tStack_init(nullptr, &stack);
    tStack_setCapacity(&stack, 3);

    for (uint16_t note = 1; note <= 5; ++note)
        tStack_add(&stack, note);

    REQUIRE(tStack_getSize(&stack) == 3);
    REQUIRE(tStack_get(&stack, 0) == 5);
    REQUIRE(tStack_get(&stack, 1) == 4);
    REQUIRE(tStack_get(&stack, 2) == 3);
}

TEST_CASE("tStack_remove remains bounded after repeated additions", "[leaf][midi]")
{
    tStack stack {};
    tStack_init(nullptr, &stack);

    for (uint16_t note = 0; note < 257; ++note)
        tStack_add(&stack, note);

    REQUIRE(tStack_getSize(&stack) == STACK_SIZE);
    REQUIRE(tStack_first(&stack) == 256);
    REQUIRE(tStack_remove(&stack, 200) == 1);
    REQUIRE(tStack_getSize(&stack) == STACK_SIZE - 1);
    REQUIRE(tStack_contains(&stack, 200) == -1);
}

TEST_CASE("tStack_addIfNotAlreadyThere maintains uniqueness at capacity", "[leaf][midi]")
{
    tStack stack {};
    tStack_init(nullptr, &stack);
    tStack_setCapacity(&stack, 2);

    REQUIRE(tStack_addIfNotAlreadyThere(&stack, 7) == 1);
    REQUIRE(tStack_addIfNotAlreadyThere(&stack, 7) == 0);
    REQUIRE(tStack_addIfNotAlreadyThere(&stack, 8) == 1);
    REQUIRE(tStack_addIfNotAlreadyThere(&stack, 9) == 1);

    REQUIRE(tStack_getSize(&stack) == 2);
    REQUIRE(tStack_get(&stack, 0) == 9);
    REQUIRE(tStack_get(&stack, 1) == 8);
}

TEST_CASE("tStack recovers from an invalid stored size", "[leaf][midi]")
{
    tStack stack {};
    tStack_init(nullptr, &stack);
    stack.size = 257;

    tStack_add(&stack, 42);

    REQUIRE(tStack_getSize(&stack) == 1);
    REQUIRE(tStack_first(&stack) == 42);
}
