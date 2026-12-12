# Third-party provenance (copied 2026-12-12, unmodified)

| Part | Version | Licence | Copied from |
|---|---|---|---|
| MinHook, linked into `dinput8.dll` | 1.3.4, c3fcafdc | BSD 2-clause | 100% Orange Juice Access |
| Prism `prism.dll`, 32-bit | 0.18.3, b68e9c94 | MPL-2.0 | FFX screen reader 0.5.8 payload; SHA-256 1aa76c88... |
| Prism headers, NOTICE, LICENSES | 0.18.3 | MPL-2.0 and bundled | 100% Orange Juice Access |
| `prism_orca_bridge.dll` and `.dll.so`, 32-bit | Prism source 9911156 with local working-tree code | MPL-2.0 | built locally for the FFX setup |

Before any release: rebuild the bridge and the DLL from one clean Prism revision, and
confirm the notices.

Not in the repository for now: the three ready-built Prism files (`prism/bin`, `prism/wine`). The bridge contains local
changes, and the MPL requires their source to be offered with it.
