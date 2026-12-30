#pragma once

#include <memory>

#include "KeyValueStore.hpp"

namespace rocksdb {
    class DB;
}

namespace gc::storage {
    class RocksDbStore final : public KeyValueStore {
    public:
        explicit RocksDbStore(const std::string& path);  // створює теку, якщо її немає
        ~RocksDbStore() override;

        std::optional<Bytes> get(const std::string& key) const override;
        void put(const std::vector<Record>& records) override;
        StoreUsage usage() const override;

    private:
        std::unique_ptr<rocksdb::DB> db_;
    };
}  // namespace gc::storage
