#pragma once

#include <cstddef>
#include <cstdint>

namespace CrimsonSha256 {
struct Context {
    uint32_t state[8];
    uint64_t length;
    uint8_t buffer[64];
    size_t bufferSize;
};

void Init(Context& ctx);
void Update(Context& ctx, const void* data, size_t size);
void Final(Context& ctx, uint8_t out[32]);
void Hash(const void* data, size_t size, uint8_t out[32]);
}
