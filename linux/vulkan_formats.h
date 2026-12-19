#pragma once

#include "contrib/re-spirv/external/SPIRV-Headers/include/spirv/unified1/spirv.hpp"

#include <cstring>
#include <vector>

namespace RT64 {
    // DXC infers 32-bit image formats from HLSL element types. These RT64
    // shaders use the same binding with different views (8/16/32-bit N64
    // buffers, RGBA8 or floating-point color, and a depth/color alias).
    // Only the listed kernels use this path. Their storage images are write-only.
    template <size_t N>
    static auto createViewFormatShader(plume::RenderDevice *device, const char (&blob)[N]) {
        static_assert(N % sizeof(uint32_t) == 0);
        std::vector<uint32_t> code(N / sizeof(uint32_t));
        std::memcpy(code.data(), blob, N);
        const bool canWrite = static_cast<plume::VulkanDevice *>(device)->storageWriteWithoutFormat;
        bool needsCapability = false;
        constexpr size_t header = 5;
        for (size_t pos = header; pos < code.size();) {
            const size_t count = code[pos] >> spv::WordCountShift;
            if (count == 0 || count > code.size() - pos) break;
            if ((code[pos] & spv::OpCodeMask) == spv::OpTypeImage && count >= 9) {
                // OpTypeImage has Dim at word 3, Sampled at 7, Format at 8.
                const bool sampledBuffer = code[pos + 3] == spv::DimBuffer && code[pos + 7] == 1;
                const bool storage = code[pos + 7] == 2;
                if (sampledBuffer || (storage && canWrite)) {
                    code[pos + 8] = spv::ImageFormatUnknown;
                    needsCapability |= storage;
                }
            }
            pos += count;
        }
        if (needsCapability) {
            code.insert(code.begin() + header, {
                (2u << spv::WordCountShift) | spv::OpCapability,
                spv::CapabilityStorageImageWriteWithoutFormat
            });
        }
        return device->createShader(code.data(), code.size() * sizeof(uint32_t), "CSMain", plume::RenderShaderFormat::SPIRV);
    }
}
