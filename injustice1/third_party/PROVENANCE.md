# Third-party provenance

| Part | Version | Licence | Source |
|---|---|---|---|
| MinHook, linked into `dinput8.dll` | 1.3.4, c3fcafdc | BSD 2-clause | unmodified |
| Prism `prism.dll`, 32-bit, for Windows and Linux | v0.18.4, 2819206318c3 | MPL-2.0 | https://github.com/ethindp/prism, unmodified; built on GitHub by `.github/workflows/windows.yml`, run 49039702135; SHA-256 552949d098fd80da... |
| `prism_orca_bridge.dll` and `.dll.so`, 32-bit | the same | MPL-2.0 | the same, unmodified; built on 2026-12-12 with `tools/build_prism_linux.sh` (GCC 16.2, Wine 10 build tools) |
| Prism headers, NOTICE, LICENSES | the same | MPL-2.0 and bundled | the same |

## Injustice 2 (64-bit)

The same versions, licences and sources. `prism.dll`: built on GitHub by the same workflow, run 49146681627; SHA-256 723e649b43988ccf.... `prism_orca_bridge.dll` and `.dll.so`: built on
2026-12-12 with `tools/build_prism_linux.sh` and `64` as second argument.

## Not in releases

The script also builds a `prism.dll` without Microsoft's tools, for Orca only (with the patch in `prism/patches`). The ready-built files are in
releases, not in the repository. The bridge contains GCC's C++ runtime (GPL with the runtime library exception).

Builds up to the tenth used Prism 0.18.3 from another project and a bridge with local changes. Not used any more.
