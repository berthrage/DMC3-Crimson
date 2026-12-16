#include "CrimsonSha256.hpp"

#include <cstring>

namespace CrimsonSha256 {
namespace {

constexpr uint32_t kRoundConstants[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

inline uint32_t RotateRight(uint32_t value, int shift) {
    return (value >> shift) | (value << (32 - shift));
}

void Transform(uint32_t state[8], const uint8_t block[64]) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = (static_cast<uint32_t>(block[i * 4]) << 24) |
            (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
            (static_cast<uint32_t>(block[i * 4 + 2]) << 8) |
            static_cast<uint32_t>(block[i * 4 + 3]);
    }
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = RotateRight(w[i - 15], 7) ^ RotateRight(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = RotateRight(w[i - 2], 17) ^ RotateRight(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t e = state[4];
    uint32_t f = state[5];
    uint32_t g = state[6];
    uint32_t h = state[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t sigma1 = RotateRight(e, 6) ^ RotateRight(e, 11) ^ RotateRight(e, 25);
        uint32_t choose = (e & f) ^ (~e & g);
        uint32_t temp1 = h + sigma1 + choose + kRoundConstants[i] + w[i];
        uint32_t sigma0 = RotateRight(a, 2) ^ RotateRight(a, 13) ^ RotateRight(a, 22);
        uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = sigma0 + majority;
        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

} // namespace

void Init(Context& ctx) {
    ctx.state[0] = 0x6a09e667;
    ctx.state[1] = 0xbb67ae85;
    ctx.state[2] = 0x3c6ef372;
    ctx.state[3] = 0xa54ff53a;
    ctx.state[4] = 0x510e527f;
    ctx.state[5] = 0x9b05688c;
    ctx.state[6] = 0x1f83d9ab;
    ctx.state[7] = 0x5be0cd19;
    ctx.length = 0;
    ctx.bufferSize = 0;
}

void Update(Context& ctx, const void* data, size_t size) {
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    ctx.length += static_cast<uint64_t>(size);
    while (size > 0) {
        if (ctx.bufferSize == 0 && size >= 64) {
            Transform(ctx.state, bytes);
            bytes += 64;
            size -= 64;
            continue;
        }
        size_t take = 64 - ctx.bufferSize;
        if (take > size) {
            take = size;
        }
        std::memcpy(ctx.buffer + ctx.bufferSize, bytes, take);
        ctx.bufferSize += take;
        bytes += take;
        size -= take;
        if (ctx.bufferSize == 64) {
            Transform(ctx.state, ctx.buffer);
            ctx.bufferSize = 0;
        }
    }
}

void Final(Context& ctx, uint8_t out[32]) {
    uint64_t bitLength = ctx.length * 8;
    ctx.buffer[ctx.bufferSize++] = 0x80;
    if (ctx.bufferSize > 56) {
        std::memset(ctx.buffer + ctx.bufferSize, 0, 64 - ctx.bufferSize);
        Transform(ctx.state, ctx.buffer);
        ctx.bufferSize = 0;
    }
    std::memset(ctx.buffer + ctx.bufferSize, 0, 56 - ctx.bufferSize);
    for (int i = 0; i < 8; ++i) {
        ctx.buffer[56 + i] = static_cast<uint8_t>(bitLength >> (56 - i * 8));
    }
    Transform(ctx.state, ctx.buffer);
    for (int i = 0; i < 8; ++i) {
        out[i * 4] = static_cast<uint8_t>(ctx.state[i] >> 24);
        out[i * 4 + 1] = static_cast<uint8_t>(ctx.state[i] >> 16);
        out[i * 4 + 2] = static_cast<uint8_t>(ctx.state[i] >> 8);
        out[i * 4 + 3] = static_cast<uint8_t>(ctx.state[i]);
    }
    ctx.bufferSize = 0;
}

void Hash(const void* data, size_t size, uint8_t out[32]) {
    Context ctx;
    Init(ctx);
    Update(ctx, data, size);
    Final(ctx, out);
}

} // namespace CrimsonSha256
