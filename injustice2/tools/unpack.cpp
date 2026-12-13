// SPDX-License-Identifier: GPL-3.0-only
// Unpacks Injustice 2 packages (UE3 with Oodle blocks) into plain package images.
// unpack.exe OO2CORE_DLL OUT_DIR FILE... ; the game's own oo2core_4_win64.dll does the work.
// Summary: magic, version, ..., 0x60 compression flags, 0x64 chunk count, then per chunk
// u64 image offset, u32 image size, u64 file offset, u32 file size. A chunk is magic, 0,
// u64 block size, u64 packed size, u64 size, then u64 packed and u64 size per block.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
using Decompress = int64_t (*)(const void*, int64_t, void*, int64_t, int, int, int, void*, int64_t, void*, void*, void*, int64_t, int);
template <typename T> T get(const std::vector<char>& d, size_t at) { T v{}; if (at + sizeof v <= d.size()) std::memcpy(&v, &d[at], sizeof v); return v; }
static bool chunk(Decompress oodle, const std::vector<char>& d, size_t at, std::vector<char>& out, size_t to) {
    if (get<uint32_t>(d, at) != 0x9E2A83C1) return false;
    const uint64_t block = get<uint64_t>(d, at + 8), size = get<uint64_t>(d, at + 24);
    if (!block || size > 1ull << 31) return false;
    const size_t count = (size + block - 1) / block;
    if (out.size() < to + size) out.resize(to + size);
    size_t in = at + 32 + 16 * count;
    for (size_t i = 0; i < count; ++i) {
        const auto packed = get<uint64_t>(d, at + 32 + 16 * i), plain = get<uint64_t>(d, at + 40 + 16 * i);
        if (in + packed > d.size() || to + plain > out.size()) return false;
        if (packed == plain) std::memcpy(&out[to], &d[in], plain);
        else if (oodle(&d[in], packed, &out[to], plain, 1, 0, 0, nullptr, 0, nullptr, nullptr, nullptr, 0, 3) != (int64_t)plain) return false;
        in += packed; to += plain;
    }
    return true;
}
int main(int argc, char** argv) {
    if (argc < 4) return 2;
    const HMODULE module = LoadLibraryA(argv[1]);
    const auto oodle = module ? (Decompress)(void*)GetProcAddress(module, "OodleLZ_Decompress") : nullptr;
    if (!oodle) { std::puts("cannot load the Oodle library"); return 2; }
    int bad = 0;
    for (int f = 3; f < argc; ++f) {
        std::ifstream in(argv[f], std::ios::binary);
        std::vector<char> d((std::istreambuf_iterator<char>(in)), {});
        std::vector<char> out;
        const uint32_t count = get<uint32_t>(d, 0x64);
        bool ok = get<uint32_t>(d, 0) == 0x9E2A83C1 && count < 1 << 20;
        if (ok && count) {
            const size_t head = get<uint64_t>(d, 0x68);
            out.assign(d.begin(), d.begin() + std::min(head, d.size()));
            for (uint32_t i = 0; ok && i < count; ++i) {
                const size_t e = 0x68 + 24 * i;
                ok = chunk(oodle, d, get<uint64_t>(d, e + 12), out, get<uint64_t>(d, e));
            }
        } else if (ok) out = d;
        const std::string path = argv[f], name = path.substr(path.find_last_of("/\\") + 1);
        if (ok) std::ofstream(std::string(argv[2]) + "/" + name, std::ios::binary).write(out.data(), out.size());
        else ++bad;
        std::printf("%s %zu %s %zu\n", name.c_str(), d.size(), ok ? "->" : "FAILED", out.size());
    }
    return bad != 0;
}
