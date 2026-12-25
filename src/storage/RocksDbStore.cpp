#include "RocksDbStore.hpp"

#include <rocksdb/db.h>
#include <rocksdb/options.h>
#include <rocksdb/write_batch.h>

#include <stdexcept>

namespace gc::storage {
    namespace {
        void check(const rocksdb::Status& status) {
            if (!status.ok()) {
                throw std::runtime_error("RocksDB: " + status.ToString());
            }
        }
    }  // namespace

    RocksDbStore::RocksDbStore(const std::string& path) {
        rocksdb::Options options;
        options.create_if_missing = true;
        options.compression = rocksdb::kNoCompression;  // бібліотек стиснення в збірці немає
        options.keep_log_file_num = 5;                  // службові логи самої бази
        check(rocksdb::DB::Open(options, path, &db_));
    }

    RocksDbStore::~RocksDbStore() = default;  // тут, бо в .hpp тип DB ще невідомий

    std::optional<Bytes> RocksDbStore::get(const std::string& key) const {
        std::string value;
        const auto status = db_->Get({}, key, &value);
        if (status.IsNotFound()) {
            return std::nullopt;
        }
        check(status);
        return Bytes{value.begin(), value.end()};
    }

    void RocksDbStore::put(const std::vector<Record>& records) {
        rocksdb::WriteBatch batch;  // усе в ньому запишеться разом або не запишеться зовсім
        for (const auto& [key, value] : records) {
            check(batch.Put(key, {reinterpret_cast<const char*>(value.data()), value.size()}));
        }
        rocksdb::WriteOptions options;
        options.sync = true;  // дочекатися диска: запис однаково йде у фоновому потоці
        check(db_->Write(options, &batch));
    }
}  // namespace gc::storage
