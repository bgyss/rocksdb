#include <rocksdb/db.h>
#include <rocksdb/options.h>

#include <iostream>
#include <memory>
#include <vector>

int main(int argc, char** argv) {
  if (argc != 2) {
    return 2;
  }

  rocksdb::Options opts;
  opts.create_if_missing = false;
  opts.create_missing_column_families = false;

  std::vector<rocksdb::ColumnFamilyDescriptor> cfs = {
      {rocksdb::kDefaultColumnFamilyName, rocksdb::ColumnFamilyOptions()},
      {"objects", rocksdb::ColumnFamilyOptions()},
      {"sessions", rocksdb::ColumnFamilyOptions()},
      {"repos", rocksdb::ColumnFamilyOptions()},
      {"opheads", rocksdb::ColumnFamilyOptions()},
  };

  std::vector<rocksdb::ColumnFamilyHandle*> handles;
  std::unique_ptr<rocksdb::DB> db;
  rocksdb::Status s = rocksdb::DB::Open(opts, argv[1], cfs, &handles, &db);
  if (!s.ok()) {
    std::cerr << s.ToString() << "\n";
    return 3;
  }

  std::cout << "opened" << std::endl;
  for (auto* h : handles) {
    delete h;
  }
  return 0;
}
