#include <catch2/catch_test_macros.hpp>
#include <filesystem>

#include "storage/RocksDbStore.hpp"

using namespace gc::storage;

TEST_CASE("RocksDB пам'ятає дані після закриття") {
    const std::string path = "test_world_data";
    std::filesystem::remove_all(path);
    {
        RocksDbStore store{path};
        CHECK_FALSE(store.get("a"));
        store.put({{"a", {1, 2, 3}}, {"b", {}}});
        store.put({{"a", {4}}});  // перезапис
    }
    {
        const RocksDbStore store{path};
        CHECK(store.get("a") == Bytes{4});
        CHECK(store.get("b") == Bytes{});
        CHECK_FALSE(store.get("c"));
        CHECK(store.usage().disk > 0);
        CHECK(store.usage().memory() > 0);
    }
    std::filesystem::remove_all(path);
}
