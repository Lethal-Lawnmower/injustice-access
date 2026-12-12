# Third-party provenance

| Part | Version | Licence | Source |
|---|---|---|---|
| MinHook, linked into `dinput8.dll` | 1.3.4, c3fcafdc | BSD 2-clause | unmodified |
| Prism `prism.dll`, 32-bit, Orca only | v0.18.4, 2819206318c3 | MPL-2.0 | https://github.com/ethindp/prism with `prism/patches/mingw-without-sapi.patch` |
| `prism_orca_bridge.dll` and `.dll.so`, 32-bit | the same | MPL-2.0 | the same, unmodified |
| Prism headers, NOTICE, LICENSES | the same | MPL-2.0 and bundled | the same |

Built on 2026-12-12 with `tools/build_prism_linux.sh` (GCC 16.2, Wine 10 build tools). The ready-built files are in
releases, not in the repository. The bridge contains GCC's C++ runtime (GPL with the runtime library exception).

Builds up to the tenth used Prism 0.18.3 from another project and a bridge with local changes. Not used any more.
