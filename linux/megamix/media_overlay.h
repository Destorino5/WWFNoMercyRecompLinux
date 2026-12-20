#pragma once

#include "media.h"
#include "RmlUi/Core.h"
#include <algorithm>

namespace megamix::media {
// Called on the normal UI presentation path. It already handles Vulkan SDR,
// scRGB and MSAA. One texture upload per new video frame, never per refresh.
class Overlay {
    std::shared_ptr<const Frame> shown;
    Rml::TextureHandle texture{};

    static void quad(Rml::RenderInterface& renderer, float x, float y, float w, float h,
                     Rml::TextureHandle handle, Rml::ColourbPremultiplied color) {
        Rml::Vertex vertices[] = {
            {{x, y}, color, {0, 0}}, {{x + w, y}, color, {1, 0}},
            {{x + w, y + h}, color, {1, 1}}, {{x, y + h}, color, {0, 1}}
        };
        constexpr int indices[]{0, 1, 2, 0, 2, 3};
        auto mesh = renderer.CompileGeometry({vertices, 4}, {indices, 6});
        if (mesh) {
            renderer.RenderGeometry(mesh, {0, 0}, handle);
            renderer.ReleaseGeometry(mesh);
        }
    }
public:
    // The RT64 UI renderer waits for the previous submission before the next
    // presentation. Release on the next call, never in the draw that used it.
    bool prepare(Rml::RenderInterface& renderer) {
        auto image = frame();
        if (image == shown) return texture != 0;
        if (texture) renderer.ReleaseTexture(texture);
        texture = 0;
        shown = std::move(image);
        if (shown) {
            texture = renderer.GenerateTexture({shown->rgba.data(), shown->rgba.size()},
                                              {shown->width, shown->height});
        }
        return texture != 0;
    }

    void draw(Rml::RenderInterface& renderer, float width, float height) {
        if (!texture || !shown || width <= 0 || height <= 0) return;
        renderer.SetTransform(nullptr);
        renderer.EnableScissorRegion(false);
        const float displayWidth = shown->width==64 ? 64.f*4/3 : shown->width;
        const float scale = std::min(width / displayWidth, height / shown->height);
        const float w = scale * displayWidth, h = scale * shown->height;
        if (width - w > .1f || height - h > .1f)
            quad(renderer, 0, 0, width, height, 0, {0, 0, 0, 255});
        quad(renderer, (width - w) / 2, (height - h) / 2, w, h, texture, {255, 255, 255, 255});
    }
};
} // namespace megamix::media
