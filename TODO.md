# Future Ideas
* Custom user-supplied hash/equality hooks for arbitrary struct keys in `hmap_t` / `hset_t`.
* Optional automatic shrinking on `hm_remove` / `hset_remove` when load factor drops very low.
* Faster string hashing (e.g., Wyhash / CityHash) for longer string keys.
* "`make coverage` — builds with `--coverage` and emits `gcov` branch/line reports."
* the test annotations will have to be fixed. a perl script that generates a table would be nice
