#include <rocksdb/db.h>
#include <rocksdb/options.h>
#include <rocksdb/slice.h>

#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

static std::string HexToBytes(const std::string& hex) {
  std::string out;
  out.reserve((hex.size() - 2) / 2);
  for (size_t i = 2; i < hex.size(); i += 2) {
    unsigned int byte = 0;
    sscanf(hex.c_str() + i, "%2x", &byte);
    out.push_back(static_cast<char>(byte));
  }
  return out;
}

int main(int argc, char** argv) {
  if (argc != 3) {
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
  rocksdb::Status s =
      rocksdb::DB::OpenForReadOnly(opts, argv[1], cfs, &handles, &db);
  if (!s.ok()) {
    std::cerr << s.ToString() << "\n";
    return 3;
  }

  std::string key = HexToBytes(argv[2]);
  std::string value;
  s = db->Get(rocksdb::ReadOptions(), handles[1], rocksdb::Slice(key), &value);
  if (!s.ok()) {
    std::cerr << s.ToString() << "\n";
    return 4;
  }

  std::cout << value << std::endl;
  for (auto* h : handles) {
    delete h;
  }
  return 0;
}
