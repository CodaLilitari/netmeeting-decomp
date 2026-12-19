# Contributing to `netmeeting-decomp`

## Standing GUI parity requirement

Every desktop change must move the client toward the documented appearance and behavior of its exact original release. Follow the [GUI acceptance criteria](AGENTS.md) for layout, input, artwork and runtime evidence. Keep original media optional and local. Users must be able to choose their own files in a first-run window, use built-in artwork and change that choice later without a script.

## Clean-Room & Asset Policy
1. **Never commit original Microsoft binaries, installers, `.chm`/`.hlp` files, `.wav` sounds, bitmaps/icons, or embedded cryptographic keys/certificates** (e.g., `nmmkcert.dll`'s original `#101 PVK` / `#102 CER` resources).
2. Keep local reference installers strictly inside `reference/` (covered by `.gitignore`) and validate them with `python3 tools/verify_reference.py`.
3. Every newly implemented behavior, constant, GUID, vtable slot, or struct layout should cite the exact binary and virtual address in code comments and `docs/REVERSE_ENGINEERING.md`.

## Adding or Expanding a Module
1. Inspect the target module from `reference/extracted/nm30/` using `tools/re_inspect.py`:
   ```bash
   python3 tools/re_inspect.py reference/extracted/nm30/nmchat.dll --va 0x6AA01D20 --count 100
   ```
2. Match exact PE export ordinals and names in a `.def` file, then add the DLL to `DLLS` in `tools/check_export_parity.py`.
3. Factor pure logic (parsers, wire codecs, struct ABI checks) into portable headers/sources so host `ctest` runs on Linux CI without requiring Windows.
4. Keep modern replacements cleanly separated (e.g., `src/nmasnt/wddm_capture.h` for Vista+/WDDM user-mode capture, CryptoAPI `CertCreateSelfSignCertificate` in `src/nmmkcert/nmmkcert.cpp`).

## Verification Checklist Before Opening a PR
- Host build & tests pass:
  ```bash
  cmake -S . -B build-host -GNinja && cmake --build build-host && ctest --test-dir build-host --output-on-failure
  ```
- Win32 x86 MinGW cross-build passes cleanly with zero errors:
  ```bash
  cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake && cmake --build build-win32
  ```
- Export parity passes (when local reference binaries are present):
  ```bash
  python3 tools/check_export_parity.py
  ```
- Update `docs/DECOMP_STATUS.md` and `docs/REVERSE_ENGINEERING.md` with your measured receipts.
