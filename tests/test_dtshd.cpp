// DTS-HD Type IV framing compared byte for byte with FFmpeg's spdif muxer (dtshd_rate=192000).
// The vectors (tests/fixtures/dtshd) are EVO Player's (sainsaji/EVO-PLAYER-PS5 42d510e,
// tests/data/dtshd, GPL-3.0-or-later): built DTS-HD streams and FFmpeg's output for each.
//   test_dtshd <stream.es> <stream-t4.ref>
#include "player_iec61937.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

static std::vector<uint8_t> read(const char* name) {
    std::ifstream file(name, std::ios::binary);
    if (!file) { std::fprintf(stderr, "FAIL: can't open %s\n", name); std::exit(2); }
    return {std::istreambuf_iterator<char>(file), {}};
}
static uint32_t u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24; }

// A .ref is sparse (make_vectors.py): u32 length, then records of u32 offset, u16 length, bytes.
static std::vector<uint8_t> unsparse(const std::vector<uint8_t>& s) {
    std::vector<uint8_t> out(u32(s.data()));
    for (size_t at = 4; at + 6 <= s.size();) {
        const uint32_t offset = u32(&s[at]);
        const size_t n = s[at + 4] | s[at + 5] << 8;
        std::memcpy(out.data() + offset, &s[at + 6], n);
        at += 6 + n;
    }
    return out;
}

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const std::vector<uint8_t> es = read(argv[1]);
    const std::vector<uint8_t> ref = unsparse(read(argv[2]));
    // The player hands over one frame per block (VLC's DTS packetizer): split at each core sync.
    std::vector<size_t> starts;
    for (size_t i = 0; i + 4 <= es.size(); ++i)
        if (es[i] == 0x7F && es[i + 1] == 0xFE && es[i + 2] == 0x80 && es[i + 3] == 0x01) starts.push_back(i);
    starts.push_back(es.size());
    pt::Packer packer(pt::Codec::dtshd);
    std::vector<uint8_t> out;
    for (size_t f = 0; f + 1 < starts.size(); ++f) {
        std::vector<uint8_t> block(es.begin() + long(starts[f]), es.begin() + long(starts[f + 1]));
        size_t cursor = 0;
        const char* error = nullptr;
        while (packer.next_burst(pt::Span<uint8_t>(block), &cursor, &out, &error, true)) {}
        if (error) { std::fprintf(stderr, "FAIL %s: frame %zu: %s\n", argv[1], f, error); return 1; }
    }
    size_t differ = 0;
    while (differ < out.size() && differ < ref.size() && out[differ] == ref[differ]) ++differ;
    const bool same = out.size() == ref.size() && differ == out.size();
    std::printf("%s %s: %zu bytes (FFmpeg %zu), %lu frames as core only%s\n", same ? "ok  " : "FAIL", argv[1],
                out.size(), ref.size(), packer.dtshd_core_frames,
                same ? "" : (" — first difference at byte " + std::to_string(differ)).c_str());
    return same ? 0 : 1;
}
