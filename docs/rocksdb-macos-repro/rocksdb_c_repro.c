#include <rocksdb/c.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv) {
  if (argc != 3) {
    return 2;
  }

  const char* path = argv[1];
  const char* hexkey = argv[2];
  char* err = NULL;

  rocksdb_options_t* db_opts = rocksdb_options_create();
  rocksdb_options_set_create_if_missing(db_opts, 0);
  rocksdb_options_set_create_missing_column_families(db_opts, 0);

  const char* cf_names[] = {"default", "objects", "sessions", "repos",
                            "opheads"};
  rocksdb_options_t* cf_opts[5];
  for (int i = 0; i < 5; ++i) {
    cf_opts[i] = rocksdb_options_create();
  }

  rocksdb_column_family_handle_t* handles[5];
  rocksdb_t* db = rocksdb_open_column_families(
      db_opts, path, 5, cf_names, (const rocksdb_options_t* const*)cf_opts,
      handles, &err);
  if (!db || err != NULL) {
    fprintf(stderr, "open err: %s\n", err != NULL ? err : "null");
    return 3;
  }

  size_t key_len = (strlen(hexkey) - 2) / 2;
  unsigned char* key = (unsigned char*)malloc(key_len);
  for (size_t i = 0; i < key_len; ++i) {
    sscanf(hexkey + 2 + 2 * i, "%2hhx", &key[i]);
  }

  rocksdb_readoptions_t* ro = rocksdb_readoptions_create();
  size_t value_len = 0;
  char* value = rocksdb_get_cf(db, ro, handles[1], (const char*)key, key_len,
                               &value_len, &err);
  if (err != NULL) {
    fprintf(stderr, "get err: %s\n", err);
    return 4;
  }
  if (value == NULL) {
    fprintf(stderr, "not found\n");
    return 5;
  }

  fwrite(value, 1, value_len, stdout);
  fputc('\n', stdout);

  rocksdb_free(value);
  rocksdb_readoptions_destroy(ro);
  for (int i = 0; i < 5; ++i) {
    rocksdb_column_family_handle_destroy(handles[i]);
  }
  rocksdb_close(db);
  for (int i = 0; i < 5; ++i) {
    rocksdb_options_destroy(cf_opts[i]);
  }
  rocksdb_options_destroy(db_opts);
  free(key);
  return 0;
}
