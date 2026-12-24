#pragma once

#include "pyro.h"
#if defined(__APPLE__)
#include "shaders/PyroVS.hlsl.metal.h"
#include "shaders/PyroPS.hlsl.metal.h"
#else
#include "shaders/PyroVS.hlsl.spirv.h"
#include "shaders/PyroPS.hlsl.spirv.h"
#endif
#include <memory>
#include <mutex>
#include <unordered_map>

namespace RT64::PyroRenderer {
struct Constants {
    hlslpp::float4x4 viewProjection;
    hlslpp::float4 rightTime;
    hlslpp::float4 upRig;
    hlslpp::float4 blast;
};
static_assert(sizeof(Constants) == 112);

struct Scene {
    int32_t index = -1;
    uint32_t framebuffer = 0;
    Constants cb;
    RenderViewport viewport;
};
inline thread_local Scene scene{};

// RAW submits the barricade after the crowd and before the canvas, with
// no depth buffer. Drawing the ring flames after the crowd cuts every jet
// in two. Emit immediately after the canvas and skirt, before posts/actors.
template<class Projection>
inline bool isSource(const Projection &proj) {
    // The phase 5 set is the first perspective pass, followed by the
    // actor. Nitro has only 48 set draws, below the crowd threshold.
    const auto id = megamix::pyro::frame.draw.id;
    if (id==megamix::pyro::kGlacier) {
        const auto& draw=megamix::pyro::frame.draw;
        if (draw.groups==2) return proj.gameCallCount!=0;
        // The long-lens aisle shot culls the canvas. Select the arena
        // pass until the wide shot, when the mat comes into view.
        if (draw.groups==3 && draw.explosionSeconds<2.0f) return proj.gameCallCount>=64;
    }
    if (id==megamix::pyro::kGraves || id==megamix::pyro::kGoldberg || id==megamix::pyro::kBooker)
        return proj.gameCallCount!=0;
    if (id == megamix::pyro::kCanopy) return false;
    // The seated crowd and the arena fascia can cover the upward
    // mist. Use the canvas pass for the apron just like the ring jets.
    if (id == megamix::pyro::kDiamond || id == megamix::pyro::kHaze ||
        (id == megamix::pyro::kWater && !megamix::pyro::frame.draw.ring)) return proj.gameCallCount != 0;
    if (!megamix::pyro::frame.draw.ring) return proj.gameCallCount >= 64;
    return megamix::pyro::canvasPass(proj.gameCallCount, [&](unsigned i) {
        return proj.gameCalls[i].callDesc.triangleCount;
    });
}

inline void prepare(const hlslpp::float4x4 &view, const hlslpp::float4x4 &projection,
                    const RenderViewport &viewport, uint32_t framebuffer, int32_t index) {
    const auto &cue = megamix::pyro::frame.draw;
    scene.index = index;
    scene.framebuffer = framebuffer;
    scene.viewport = viewport;
    scene.cb.viewProjection = hlslpp::mul(view, projection);
    scene.cb.rightTime = hlslpp::float4(view[0][0], view[1][0], view[2][0], cue.seconds);
    scene.cb.upRig = hlslpp::float4(view[0][1], view[1][1], view[2][1], float(cue.shaderRig()));
    // The smoke integrator needs the real eye, including camera cuts
    // and RT64's interpolated subframes.
    const auto eye=hlslpp::inverse(view);
    scene.cb.blast = hlslpp::float4(cue.explosionSeconds, eye[3][0],eye[3][1],eye[3][2]);
}

// Pipelines must outlive queued GPU work. A renderer may switch between MSAA
// and single-sample or HDR and SDR targets while the application is running.
struct Pipeline {
    std::unique_ptr<RenderPipelineLayout> layout;
    std::unique_ptr<RenderPipeline> pipeline;
    Pipeline(RenderDevice *device, RenderTarget *color) {
        RenderPipelineLayoutBuilder layoutBuilder;
        layoutBuilder.begin();
        layoutBuilder.addPushConstant(0, 0, sizeof(Constants), RenderShaderStageFlag::VERTEX | RenderShaderStageFlag::PIXEL);
        layoutBuilder.end();
        layout = layoutBuilder.create(device);
#if defined(__APPLE__)
        auto vs = device->createShader(PyroVSBlobMSL, std::size(PyroVSBlobMSL), "VSMain", RenderShaderFormat::METAL);
        auto ps = device->createShader(PyroPSBlobMSL, std::size(PyroPSBlobMSL), "PSMain", RenderShaderFormat::METAL);
#else
        auto vs = device->createShader(PyroVSBlobSPIRV, std::size(PyroVSBlobSPIRV), "VSMain", RenderShaderFormat::SPIRV);
        auto ps = device->createShader(PyroPSBlobSPIRV, std::size(PyroPSBlobSPIRV), "PSMain", RenderShaderFormat::SPIRV);
#endif
        if (!vs || !ps || !layout) return;
        RenderGraphicsPipelineDesc desc;
        desc.pipelineLayout = layout.get();
        desc.vertexShader = vs.get();
        desc.pixelShader = ps.get();
        desc.renderTargetFormat[0] = color->format;
        desc.renderTargetCount = 1;
        desc.depthTargetFormat = RenderFormat::D32_FLOAT;
        desc.multisampling = color->multisampling;
        auto &b = desc.renderTargetBlend[0];
        b.blendEnabled = true;
        b.srcBlend = RenderBlend::ONE;
        b.dstBlend = RenderBlend::INV_SRC_ALPHA;
        b.blendOp = RenderBlendOperation::ADD;
        b.srcBlendAlpha = RenderBlend::ZERO;
        b.dstBlendAlpha = RenderBlend::ONE;
        b.blendOpAlpha = RenderBlendOperation::ADD;
        b.renderTargetWriteMask = uint8_t(RenderColorWriteEnable::RED) | uint8_t(RenderColorWriteEnable::GREEN) | uint8_t(RenderColorWriteEnable::BLUE);
        pipeline = device->createGraphicsPipeline(desc);
#if defined(__APPLE__)
        if (!pipeline) {
#else
        if (!pipeline || !static_cast<plume::VulkanGraphicsPipeline *>(pipeline.get())->vk) {
#endif
            pipeline.reset();
            std::fprintf(stderr, "[megamix] Pyro pipeline unavailable. Original scene retained.\n");
        }
    }
};

using Pipelines = std::unordered_map<uint64_t, Pipeline>;
inline std::unordered_map<const void *, Pipelines> resources;
inline std::mutex resourceLock;
inline void release(const void *renderer) {
    std::lock_guard<std::mutex> lock(resourceLock);
    resources.erase(renderer);
}

inline void draw(const void *renderer, RenderWorker *worker, RenderTarget *color) {
    if (color == nullptr || scene.viewport.width <= 0 || scene.viewport.height <= 0) return;
    const uint64_t key = (uint64_t(color->format) << 32) | color->multisampling.sampleCount;
    std::lock_guard<std::mutex> lock(resourceLock);
    const auto &pass = resources[renderer].try_emplace(key, worker->device, color).first->second;
    if (!pass.pipeline) return;
    auto *cmd = worker->commandList.get();
    cmd->setPipeline(pass.pipeline.get());
    cmd->setGraphicsPipelineLayout(pass.layout.get());
    cmd->setGraphicsPushConstants(0, &scene.cb);
    cmd->setViewports(scene.viewport);
    cmd->setScissors(RenderRect(0, 0, int32_t(color->width), int32_t(color->height)));
    cmd->setVertexBuffers(0, nullptr, 0, nullptr);
    const auto &effect = megamix::pyro::frame.draw;
    using namespace megamix::pyro;
    if (effect.graveTick) {
        auto mist=scene.cb;
        mist.upRig[3]=71.f;
        mist.rightTime[3]=float(effect.graveTick)*.018f;
        cmd->setGraphicsPushConstants(0,&mist);
        cmd->drawInstanced(6,2,0,0);
        if (effect.id==kGraves) return;
        cmd->setGraphicsPushConstants(0,&scene.cb);
    }
    unsigned count=320;
    if (effect.id==kGlacier) count=106+(effect.explosionSeconds>=0 ? 2450 : 0);
    else if (effect.id==kGoldberg) count=2402;
    else if (effect.id==kWater) count=640;
    else if (effect.id==kDiamond) count=3*112;
    else if (effect.id==kHaze) count=1;
    else if (effect.id==kTazz || effect.id==kTazzExplosion) count=effect.explosionSeconds>=0 ? 113 : 1;
    else if (effect.id==kDudleySky) count=128+(effect.groups ? 12*112 : 0);
    else if (effect.id==kDudleys || effect.id==kJericho || effect.id==kOriginal2 || effect.id==kOriginal7)
        count=12*112;
    else if (effect.id==kKane && !effect.ring && effect.venue==6) count=8*80;
    cmd->drawInstanced(6, count, 0, 0);
}
} // namespace RT64::PyroRenderer
