// A 24-bit RGB PNG with a single stored (uncompressed) zlib stream: no zlib, no dependency.
// Taken from ProjektZ; used by the autopilot and the picture harness.
#pragma once
#include <cstdio>
#include <cstdint>
#include <vector>
#include <algorithm>

static uint32_t CRCTAB[256]; static bool crcReady = false;
static void crcInit() { for (uint32_t n = 0; n < 256; ++n) { uint32_t c = n; for (int k = 0; k < 8; ++k) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1); CRCTAB[n] = c; } crcReady = true; }
static uint32_t crc32(const unsigned char* d, size_t n, uint32_t c = 0xFFFFFFFFu) { if (!crcReady) crcInit(); for (size_t i = 0; i < n; ++i) c = CRCTAB[(c ^ d[i]) & 0xff] ^ (c >> 8); return c; }
static uint32_t adler32(const unsigned char* d, size_t n) { uint32_t a = 1, b = 0; for (size_t i = 0; i < n; ++i) { a = (a + d[i]) % 65521; b = (b + a) % 65521; } return (b << 16) | a; }
static void put32(std::vector<unsigned char>& v, uint32_t x) { v.push_back((unsigned char)(x >> 24)); v.push_back((unsigned char)(x >> 16)); v.push_back((unsigned char)(x >> 8)); v.push_back((unsigned char)x); }
static void chunk(std::vector<unsigned char>& out, const char* type, const std::vector<unsigned char>& data)
{
    put32(out, (uint32_t)data.size());
    size_t s = out.size();
    for (int i = 0; i < 4; ++i) out.push_back((unsigned char)type[i]);
    out.insert(out.end(), data.begin(), data.end());
    put32(out, crc32(&out[s], out.size() - s) ^ 0xFFFFFFFFu);
}
// `channels` 3 is RGB, 4 is RGBA (a store's logo and icon keep their transparency).
static bool writePngChannels(const char* path, int W, int H, const std::vector<unsigned char>& px, int channels)
{
    std::vector<unsigned char> raw; raw.reserve((size_t)(W * channels + 1) * H);
    for (int y = 0; y < H; ++y)
    { raw.push_back(0); const unsigned char* row = &px[(size_t)y * W * channels]; raw.insert(raw.end(), row, row + W * channels); }
    std::vector<unsigned char> z; z.push_back(0x78); z.push_back(0x01);
    size_t pos = 0;
    while (pos < raw.size()) {
        size_t len = std::min<size_t>(65535, raw.size() - pos); bool last = (pos + len >= raw.size());
        z.push_back(last ? 1 : 0);
        z.push_back((unsigned char)(len & 0xff)); z.push_back((unsigned char)((len >> 8) & 0xff));
        uint16_t nlen = (uint16_t)~(uint16_t)len; z.push_back((unsigned char)(nlen & 0xff)); z.push_back((unsigned char)((nlen >> 8) & 0xff));
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + len); pos += len;
    }
    put32(z, adler32(raw.data(), raw.size()));
    std::vector<unsigned char> ihdr; put32(ihdr, W); put32(ihdr, H);
    ihdr.push_back(8); ihdr.push_back(channels == 4 ? 6 : 2); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
    std::vector<unsigned char> out; const unsigned char sig[8] = { 137,80,78,71,13,10,26,10 };
    out.insert(out.end(), sig, sig + 8);
    chunk(out, "IHDR", ihdr); chunk(out, "IDAT", z); std::vector<unsigned char> e; chunk(out, "IEND", e);
    FILE* f = fopen(path, "wb"); if (!f) return false; fwrite(out.data(), 1, out.size(), f); fclose(f); return true;
}
static bool writePng(const char* path, int W, int H, const std::vector<unsigned char>& rgb)
{ return writePngChannels(path, W, H, rgb, 3); }
static bool writePngRGBA(const char* path, int W, int H, const std::vector<unsigned char>& rgba)
{ return writePngChannels(path, W, H, rgba, 4); }
