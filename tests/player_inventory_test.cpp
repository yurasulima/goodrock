#include <catch2/catch_test_macros.hpp>

#include "game/Inventory.hpp"
#include "server/StackRequests.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using game::Inventory;
using protocol::StackAction;

TEST_CASE("стак ділиться і складається назад") {
    Inventory inventory;
    inventory.put(0, 1, 10);
    REQUIRE(inventory.move(0, 5, 4));
    CHECK(inventory.at(0).count == 6);
    CHECK(inventory.at(5).count == 4);
    CHECK(inventory.at(0).stackId != inventory.at(5).stackId);

    REQUIRE(inventory.move(5, 0, 4));
    CHECK(inventory.at(0).count == 10);
    CHECK(inventory.at(5).empty());
}

TEST_CASE("неможливі перекладання нічого не міняють") {
    Inventory inventory;
    inventory.put(0, 1, 10);
    inventory.put(1, 2, 10);
    inventory.put(2, 1, 60);
    CHECK_FALSE(inventory.move(0, 5, 11));  // стільки немає
    CHECK_FALSE(inventory.move(0, 1, 1));   // різні предмети
    CHECK_FALSE(inventory.move(0, 2, 5));   // вийде більше за 64
    CHECK(inventory.at(0).count == 10);
    CHECK(inventory.at(2).count == 60);
}

TEST_CASE("предмет із креативного меню потрапляє в слот") {
    Inventory inventory;
    protocol::StackRequest request{.id = -3};
    request.actions.push_back({.type = StackAction::Type::CREATE, .creativeId = 10});
    request.actions.push_back({.type = StackAction::Type::MOVE,
                               .count = 64,
                               .from = {.container = 60, .slot = 50, .stackId = -3},
                               .to = {.container = 29, .slot = 20}});

    const auto response = server::applyRequest(inventory, request, true);
    REQUIRE(response.ok);
    CHECK(inventory.at(20).id == world::ITEMS[9].id);
    CHECK(inventory.at(20).count == 64);
    CHECK(response.changed.at(29).at(20).stackId == inventory.at(20).stackId);
    CHECK(inventory.at(Inventory::CREATED).empty());
}

TEST_CASE("поганий запит відхиляється цілком") {
    Inventory inventory;
    inventory.put(0, 1, 10);
    protocol::StackRequest request{.id = -5};
    request.actions.push_back({.type = StackAction::Type::REMOVE,
                               .count = 3,
                               .from = {.container = 28, .slot = 0, .stackId = inventory.at(0).stackId}});
    request.actions.push_back({.type = StackAction::Type::REMOVE,
                               .count = 3,
                               .from = {.container = 28, .slot = 0, .stackId = 999}});

    CHECK_FALSE(server::applyRequest(inventory, request, true).ok);
    CHECK(inventory.at(0).count == 10);  // перша дія теж скасована
}

TEST_CASE("у виживанні з креативного меню нічого не взяти") {
    Inventory inventory;
    inventory.put(0, 1, 10);
    protocol::StackRequest take{.id = -7};
    take.actions.push_back({.type = StackAction::Type::CREATE, .creativeId = 10});
    CHECK_FALSE(server::applyRequest(inventory, take, false).ok);

    protocol::StackRequest destroy{.id = -9};
    destroy.actions.push_back({.type = StackAction::Type::REMOVE,
                               .count = 3,
                               .from = {.container = 28, .slot = 0, .stackId = inventory.at(0).stackId}});
    CHECK_FALSE(server::applyRequest(inventory, destroy, false).ok);
    CHECK(inventory.at(0).count == 10);

    // а викинути на землю можна
    protocol::StackRequest drop{.id = -11};
    drop.actions.push_back({.type = StackAction::Type::DROP,
                            .count = 3,
                            .from = {.container = 28, .slot = 0, .stackId = inventory.at(0).stackId}});
    CHECK(server::applyRequest(inventory, drop, false).ok);
    CHECK(inventory.at(0).count == 7);
}
