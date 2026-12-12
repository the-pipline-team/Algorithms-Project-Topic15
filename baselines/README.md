# baselines. Owners: Member 2 (single-pattern), Member 3 (multi-pattern)

All baselines are C/C++ and are built with the same compiler and flags as our own code.

- `vectorscan/`: thin C++ wrapper around **Vectorscan** (the portable fork of Intel Hyperscan),
  literal multi-pattern mode, used as the strong Aho–Corasick baseline. Installed from the system
  package (`libvectorscan-dev` / `libhyperscan-dev`) or built from source. It uses SIMD.
- C++ single-pattern baselines (`std::string_view::find`, `std::boyer_moore_horspool_searcher`,
  `memmem`) live in `src/` next to the self-implemented algorithms.

Record library versions and whether SIMD is enabled. See [docs/algorithms.md](../docs/algorithms.md) §2.
