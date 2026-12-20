#pragma once

// Procedural match HUD for the Linux port. Author in the game's texel
// coordinates, then rasterise once per cache entry. The original sprites
// still own layout, palette changes, fades, draw order and player state.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace nomercy::hud {
    inline unsigned scale() {
        const char *s = std::getenv("NM_HUD_SCALE");
        if (s && std::strcmp(s, "0") == 0) return 0;
        if (s && std::strcmp(s, "4") == 0) return 4;
        if (s && std::strcmp(s, "12") == 0) return 12;
        return 8;
    }

    // RT64 v5 identities. Only the timing sprites and match prompts are
    // invariant. Names and meters are recognised by layout below.
    inline int clockIndex(uint64_t hash) {
        constexpr uint64_t ticks[] = {
            0xeb0f5f19e37f7386ULL, 0xd713447a2e6d145eULL, 0x943212b47bf6a129ULL,
            0x49ae046944b9409fULL, 0xe1335f47b2c7ec1aULL, 0xb156caf91f46268cULL,
            0xa8641754512aafedULL, 0x4083a689d995bb02ULL, 0xa95caeabc2b03957ULL,
            0x6de90af3d2573519ULL, 0xa1078b98b84e675aULL
        };
        for (int i = 0; i < 11; ++i)
            if (ticks[i] == hash) return i;
        return -1;
    }
    constexpr uint64_t getIn = 0x9482e1deee0c7a62ULL;
    constexpr uint64_t fightFace = 0x52355fba80ba1189ULL;
    constexpr uint64_t fightGlow = 0x5ce8d3926a24fa5eULL;

    inline float unit(float f) { return std::clamp(f, 0.f, 1.f); }
    inline float mix(float a, float b, float t) { return a + (b - a) * t; }
    inline uint8_t channel(float f) { return uint8_t(std::clamp(f + .5f, 0.f, 255.f)); }

    struct Point {
        float x, y;
    };

    // Closed paths with even-odd counters. Distances give both the face and
    // its stroke, so outlines cannot detach at fractional display scales.
    struct Glyph {
        struct Edge { Point a, d; float invLen2; };
        std::vector<Edge> edges;
        Point pen{}, first{};

        void start(float x, float y) { pen = first = {x, y}; }
        void line(float x, float y) {
            Point d{x - pen.x, y - pen.y};
            const float length2 = d.x * d.x + d.y * d.y;
            if (length2 > 0) edges.push_back({pen, d, 1.f / length2});
            pen = {x, y};
        }
        void curve(float x, float y, float endX, float endY) {
            const auto a = pen;
            for (int i = 1; i <= 6; ++i) {
                const float t = float(i) / 6.f, u = 1.f - t;
                line(u*u*a.x + 2*t*u*x + t*t*endX, u*u*a.y + 2*t*u*y + t*t*endY);
            }
        }
        void close() { line(first.x, first.y); }
        void oval(float x, float y, float w, float h) {
            start(x+w, y);
            curve(x+w, y+h, x, y+h); curve(x-w, y+h, x-w, y);
            curve(x-w, y-h, x, y-h); curve(x+w, y-h, x+w, y);
        }
        float distance(float x, float y) const {
            float d2 = 1000.f;
            bool inside = false;
            for (const Edge &e : edges) {
                const float px = x - e.a.x, py = y - e.a.y;
                const float t = unit((e.d.x * px + e.d.y * py) * e.invLen2);
                const float dx = px - t * e.d.x, dy = py - t * e.d.y;
                d2 = std::min(d2, dx * dx + dy * dy);
                if ((py < 0) != (py < e.d.y)) {
                    if ((px * e.d.y < py * e.d.x) == (e.d.y > 0)) inside = !inside;
                }
            }
            return (inside ? -1.f : 1.f) * std::sqrt(d2);
        }
    };

    // Heavy condensed numerals in an 8 by 11 em. Apply the slant only on
    // the clock. Its colon and the straight player markers share the baseline.
    inline Glyph digit(int n) {
        Glyph g;
        switch (n) {
        case 0:
            g.start(4,0); g.curve(8,0,8,4.6f); g.line(8,6.4f);
            g.curve(8,11,4,11); g.curve(0,11,0,6.4f); g.line(0,4.6f); g.curve(0,0,4,0);
            g.start(4,2); g.curve(5.4f,2,5.4f,4.7f); g.line(5.4f,6.3f);
            g.curve(5.4f,9,4,9); g.curve(2.6f,9,2.6f,6.3f); g.line(2.6f,4.7f);
            g.curve(2.6f,2,4,2);
            break;
        case 1:
            g.start(.8f,2.4f); g.curve(3,1.8f,3.7f,0); g.line(5.9f,0);
            g.line(5.9f,11); g.line(3.1f,11); g.line(3.1f,3.9f);
            g.curve(2,4.7f,.8f,5); g.close();
            break;
        case 2:
            g.start(.1f,3.5f); g.curve(.2f,0,4.2f,0); g.curve(8,0,8,3.2f);
            g.curve(8,5.2f,5.3f,7); g.curve(3.6f,8.2f,3.4f,8.8f);
            g.line(8,8.8f); g.line(8,11); g.line(0,11);
            g.curve(0,8.3f,3,6); g.curve(5.4f,4.1f,5.4f,3.2f);
            g.curve(5.4f,2,4.2f,2); g.curve(2.9f,2,2.8f,3.5f); g.close();
            break;
        case 3:
            g.start(.2f,3); g.curve(.5f,0,4,0); g.curve(7.8f,0,7.8f,2.9f);
            g.curve(7.8f,4.7f,6.2f,5.2f); g.curve(8,5.6f,8,7.7f);
            g.curve(8,11,4,11); g.curve(.3f,11,0,7.6f); g.line(2.6f,7.6f);
            g.curve(2.8f,9,4,9); g.curve(5.4f,9,5.4f,7.6f);
            g.curve(5.4f,6.3f,3.9f,6.3f); g.line(3,6.3f); g.line(3,4.4f);
            g.line(3.9f,4.4f); g.curve(5.2f,4.4f,5.2f,3.1f);
            g.curve(5.2f,2,4,2); g.curve(3,2,2.7f,3); g.close();
            break;
        case 4:
            g.start(4.2f,0); g.line(7.1f,0); g.line(7.1f,6.6f); g.line(8.4f,6.6f);
            g.line(8.4f,8.7f); g.line(7.1f,8.7f); g.line(7.1f,11);
            g.line(4.6f,11); g.line(4.6f,8.7f); g.line(-.2f,8.7f); g.line(-.2f,6.5f); g.close();
            g.start(4.6f,2.9f); g.line(2.1f,6.6f); g.line(4.6f,6.6f); g.close();
            break;
        case 5:
            g.start(1,0); g.line(7.6f,0); g.line(7.6f,2.1f);
            g.line(3.1f,2.1f); g.line(2.9f,4); g.curve(3.7f,3.5f,4.8f,3.5f);
            g.curve(8,3.5f,8,7); g.curve(8,11,4,11); g.curve(.5f,11,0,7.9f);
            g.line(2.6f,7.7f); g.curve(2.9f,9,4,9); g.curve(5.4f,9,5.4f,7.2f);
            g.curve(5.4f,5.5f,4,5.5f); g.curve(3.1f,5.5f,2.6f,6.3f); g.line(.3f,6); g.close();
            break;
        case 6: case 9:
            g.start(7.8f,2.8f); g.line(5.3f,3); g.curve(5.1f,1.9f,4.1f,1.9f);
            g.curve(2.6f,1.9f,2.5f,4.7f); g.curve(3.2f,3.8f,4.8f,3.8f);
            g.curve(8,3.8f,8,7.2f); g.curve(8,11,4,11); g.curve(0,11,0,5.8f);
            g.curve(0,0,4.2f,0); g.curve(7.3f,0,7.8f,2.8f);
            g.oval(4,7.4f,1.4f,1.7f);
            if (n == 9) for (auto &e : g.edges) {
                e.a = {8 - e.a.x, 11 - e.a.y};
                e.d = {-e.d.x, -e.d.y};
            }
            break;
        case 8:
            g.start(4,0); g.curve(7.7f,0,7.7f,2.9f); g.curve(7.7f,4.6f,6.2f,5.1f);
            g.curve(8,5.7f,8,7.8f); g.curve(8,11,4,11); g.curve(0,11,0,7.8f);
            g.curve(0,5.7f,1.8f,5.1f); g.curve(.3f,4.6f,.3f,2.9f); g.curve(.3f,0,4,0);
            g.oval(4,3.2f,1.3f,1.25f); g.oval(4,7.7f,1.45f,1.4f);
            break;
        case 7:
            g.start(0,0); g.line(8,0); g.line(8,2); g.curve(4.6f,5.6f,4.3f,11);
            g.line(1.5f,11); g.curve(1.8f,6,5.2f,2.2f); g.line(0,2.2f); g.close();
            break;
        case 10:
            g.oval(4,2.3f,1.7f,1.7f); g.oval(4,9.3f,1.7f,1.7f);
            break;
        case 11: // CPU
            g.start(8,4.6f); g.line(5.3f,4.6f); g.line(5.3f,3.1f);
            g.curve(5.3f,1.9f,4,1.9f); g.curve(2.7f,1.9f,2.7f,3.1f);
            g.line(2.7f,7.9f); g.curve(2.7f,9,4,9); g.curve(5.3f,9,5.3f,7.9f);
            g.line(5.3f,6.5f); g.line(8,6.5f); g.line(8,7.7f);
            g.curve(8,11,4,11); g.curve(0,11,0,7.7f); g.line(0,3.3f);
            g.curve(0,0,4,0); g.curve(8,0,8,3.3f); g.close();
            break;
        }
        return g;
    }

    inline Glyph partner() {
        // The two lines occupy their original 32 x 16 partner-command tile.
        Glyph g;
        g.start(10.3f,1); g.line(3.8f,1); g.curve(2.6f,1,2.6f,2.3f); g.line(2.6f,6.7f);
        g.curve(2.6f,8,3.8f,8); g.line(10.3f,8); g.line(10.3f,4);
        g.line(6,4); g.line(6,5.35f); g.line(8.7f,5.35f); g.line(8.7f,6.5f);
        g.line(4.25f,6.5f); g.line(4.25f,2.5f); g.line(10.3f,2.5f); g.close();
        g.start(12,1); g.line(20,1); g.line(20,2.5f); g.line(13.7f,2.5f);
        g.line(13.7f,3.9f); g.line(20,3.9f); g.line(20,5.25f); g.line(13.7f,5.25f);
        g.line(13.7f,6.5f); g.line(20,6.5f); g.line(20,8); g.line(12,8); g.close();
        g.start(21,1); g.line(29.5f,1); g.line(29.5f,2.65f); g.line(26,2.65f);
        g.line(26,8); g.line(24.4f,8); g.line(24.4f,2.65f); g.line(21,2.65f); g.close();
        g.start(8,9); g.line(9.7f,9); g.line(9.7f,14.7f); g.line(8,14.7f); g.close();
        g.start(11,9); g.line(12.75f,9); g.line(17.4f,12.6f); g.line(17.4f,9);
        g.line(19,9); g.line(19,14.7f); g.line(17.4f,14.7f); g.line(12.6f,11);
        g.line(12.6f,14.7f); g.line(11,14.7f); g.close();
        g.start(23,9); g.line(24.8f,9); g.line(24.5f,12.6f); g.line(23.3f,12.6f); g.close();
        g.start(23.1f,13.35f); g.line(24.7f,13.35f); g.line(24.7f,14.7f); g.line(23.1f,14.7f); g.close();
        return g;
    }

    using Pixels = std::vector<uint8_t>;

    // Draw the original outline, retaining the contrast against the apron.
    inline Pixels lettering(int id, unsigned s) {
        const bool prompt = id == 12;
        const auto glyph = prompt ? partner() : digit(id);
        const unsigned width = (prompt ? 32 : 16) * s;
        Pixels result(width * 16 * s * 4);
        for (unsigned j = 0; j < 16*s; ++j) {
            const float y = (j+.5f)/s;
            for (unsigned i = 0; i < width; ++i) {
                const float x = (i+.5f)/s;
                float d;
                uint8_t *p = &result[(j * width + i) * 4];
                if (prompt) {
                    d = glyph.distance(x, y);
                    const float ink = unit(.5f - d * 3.8f);
                    const float edge = unit(1.6f - d * 1.55f);
                    p[0] = channel(mix(49 + 107 * edge, 255, ink));
                    p[1] = channel(255 * ink);
                    p[2] = channel(mix(8 + 16 * edge, 255, ink));
                    p[3] = channel(255 * unit(.5f + (1.5f - d) * s));
                }
                else {
                    d = glyph.distance(x - 4.25f + (y - 8.25f) * .21f, y - 2.75f);
                    p[0] = p[1] = p[2] = channel(24 + 231 * unit(.5f - d * 2.95f));
                    p[3] = channel(255 * unit(.5f + (1.38f - d) * s));
                }
            }
        }
        return result;
    }

    // The opening call has two separate IA palettes. Draw both from the
    // same outlines, leaving the tint, animation and blending to the game.
    inline void opening(Pixels &face, Pixels &glow, unsigned s) {
        Glyph g;
        g.start(24,17); g.line(24,2); g.line(25.8f,0); g.line(38,0);
        g.line(38,3.4f); g.line(29.4f,3.4f); g.line(29.4f,7.1f);
        g.line(36,7.1f); g.line(36,10.2f); g.line(29.4f,10.2f); g.line(29.4f,17); g.close();
        g.start(39.8f,0); g.line(45,0); g.line(45,17); g.line(39.8f,17); g.close();
        g.start(47.5f,2); g.line(49.5f,0); g.line(61,0); g.line(61,3.4f);
        g.line(52.8f,3.4f); g.line(52.8f,13.6f); g.line(56.8f,13.6f);
        g.line(56.8f,7); g.line(62,7); g.line(62,14.5f); g.line(59.5f,17);
        g.line(49.5f,17); g.line(47.5f,15); g.close();
        g.start(64.6f,0); g.line(69.8f,0); g.line(69.8f,7); g.line(73.2f,7);
        g.line(73.2f,0); g.line(78.4f,0); g.line(78.4f,17); g.line(73.2f,17);
        g.line(73.2f,10); g.line(69.8f,10); g.line(69.8f,17); g.line(64.6f,17); g.close();
        g.start(80,0); g.line(95.3f,0); g.line(95.3f,3.4f); g.line(90.4f,3.4f);
        g.line(90.4f,17); g.line(85,17); g.line(85,3.4f); g.line(80,3.4f); g.close();
        g.start(101.5f,0); g.line(106.7f,0); g.line(106.7f,12); g.line(101.5f,12); g.close();
        g.start(101.5f,13.8f); g.line(106.7f,13.8f); g.line(106.7f,17); g.line(101.5f,17); g.close();

        face.resize(128 * 32 * 4 * s * s);
        glow.resize(face.size());
        auto draw = [](uint8_t *p, float intensity) {
            p[0] = p[1] = p[2] = channel(255 * intensity);
            p[3] = channel(255 * std::sin(1.57079633f * intensity));
        };
        for (unsigned j = 2*s; j < 31*s; ++j) {
            const float y = (j+.5f)/s - 8;
            for (unsigned i = 11*s; i < 115*s; ++i) {
                const float x = (i+.5f)/s + .36f*y;
                const float d = g.distance(x, y);
                const unsigned offset = 4 * (128*s*j + i);
                draw(&face[offset], unit(.5f - d*s));
                draw(&glow[offset], unit(.85f - .21f*d));
            }
        }
    }

    // The timer can introduce a previously unseen digit on any frame.
    // Build the fixed vector art on the cache thread during game startup.
    struct Atlas {
        const unsigned density;
        std::array<Pixels, 11> clock;
        Pixels call, face, glow;
        explicit Atlas(unsigned s) : density(s <= 12 && s >= 2 ? s : 0) {
            if (density) {
                for (int i = 0; i < 11; ++i) clock[i] = lettering(i, density);
                call = lettering(12, density);
                opening(face, glow, density);
            }
        }
    };

    struct Strip {
        const Pixels &pixels;
        const uint8_t *at(int x, int y) const {
            return &pixels[4 * (128 * y + x)];
        }
        uint8_t background(int y) const {
            // Initials can reach either edge of a custom nameplate. Each
            // horizontal row still has some unprinted gradient pixels.
            uint8_t v = 255;
            for (int x = 5; x <= 100; ++x) v = std::min(v, at(x,y)[0]);
            return v;
        }
        bool plate() const {
            // Dynamic wrestler name. Require both square brackets, the
            // transparent gutters and the neutral ramp, even for CAWs.
            for (int y = 0; y < 16; ++y) {
                const bool visible = y >= 2 && y < 14;
                for (int x = 0; x < 128; ++x) {
                    const uint8_t *p = at(x, y);
                    if (!visible || x < 3 || x >= 103) {
                        if (p[3]) return false;
                    }
                    else {
                        if (p[3] != 255 || p[0] != p[1] || p[0] != p[2]) return false;
                        if ((x == 3 || x == 102) && p[0] != 198) return false;
                    }
                }
            }
            return background(2) == 33 && background(13) == 115;
        }

        // Each gauge has a 62-texel lip over a dark inset. These coordinates
        // cover both player sides. Require the whole mask, never just a size.
        int gauge() const {
            for (int x : {7, 27}) {
                const uint8_t *top = at(x, 5), *base = at(x, 13);
                if (base[0] != base[1] || base[1] != base[2] || base[0] < 120 ||
                    top[1] >= base[1] || top[1] <= at(x+6, 9)[1]) continue;
                bool lip = true;
                for (int j = x; j < x+62 && lip; ++j) {
                    lip = std::memcmp(top, at(j, 5), 4) == 0 && std::memcmp(base, at(j, 13), 4) == 0;
                }
                if (!lip) continue;
                for (int y = 0; y < 16; ++y)
                    for (int i = 0; i < 128; ++i)
                        if (at(i, y)[3] != (i < 96 ? 255 : 0)) return -1;
                return x;
            }
            return -1;
        }

        // Read the printed marker from the source. In a tag match the
        // controller numbers and CPU badges need not match screen corners.
        int marker(int inset) const {
            const int left = inset == 27 ? 8 : 80;
            const float threshold = at(inset, 13)[0] * .88f;
            auto lit = [&](int x, int y) {
                const uint8_t *p = at(left+x, y);
                return std::min({p[0], p[1], p[2]}) >= threshold;
            };
            auto span = [&](int y) {
                int count = 0;
                for (int x = 0; x < 8; ++x) count += lit(x, y);
                return count;
            };
            if (span(13) >= 5) return 2;
            if (span(10) >= 5) return 4;
            if (span(2) == 0 && span(13) == 2 && span(4) >= 3) return 1;
            if (span(13) >= 3 && span(3) >= 4) {
                if (lit(2, 8) && !lit(5, 8)) return 11;
                if (!lit(2, 8) && lit(5, 8)) return 3;
            }
            return -1;
        }

        Pixels name(unsigned s) const {
            // Reconstruct a continuous coverage field from the game's name
            // mask, including punctuation and initials. A small cross filter
            // rounds single-pixel steps whilst leaving vertical stems intact.
            std::array<float, 128 * 16> mask{};
            auto white = [&](int x, int y) { return int(at(x, y)[0] == 255); };
            for (int y = 1; y < 15; ++y) {
                for (int x = 2; x < 104; ++x) {
                    mask[128*y+x] = .56f * white(x, y) + .11f *
                        (white(x-1, y) + white(x+1, y) + white(x, y-1) + white(x, y+1));
                }
            }
            Pixels result(128 * 16 * 4 * s * s);
            for (unsigned j = 2*s; j < 14*s; ++j) {
                const float y = (j+.5f)/s;
                const int y0 = int(y-.5f);
                const float fy = y-.5f-y0;
                const float ramp = mix(background(std::max(2, y0)), background(std::min(13, y0+1)), fy);
                for (unsigned i = 3*s; i < 103*s; ++i) {
                    const float x = (i+.5f)/s;
                    const int x0 = int(x-.5f);
                    const float fx = x-.5f-x0;
                    const auto *m = &mask[128*y0 + x0];
                    const float d = mix(mix(m[0], m[1], fx), mix(m[128], m[129], fx), fy);
                    const float coverage = unit(.5f + (d - .475f) * 4.2f);
                    const bool bracket = at(i/s, j/s)[0] == 198;
                    uint8_t *p = &result[(128 * s * j + i) * 4];
                    p[0] = p[1] = p[2] = bracket ? 198 : channel(mix(ramp, 255.f, coverage));
                    p[3] = 255;
                }
            }
            return result;
        }

        Pixels meter(int inset, int id, unsigned s) const {
            const int badgeX = inset == 27 ? 8 : 80;
            const float intensity = at(inset, 13)[0];
            const auto glyph = digit(id);
            Pixels result(128 * 16 * 4 * s * s);

            // The original metal surround uses quantised gradients. Read
            // the highlight, shadow and lip from the active game's palette
            // and rebuild those ramps continuously, mirroring the right bar.
            const bool left = inset == 27;
            auto swatch = [&](int x, int y) { return at(left ? x : 95-x, y); };
            const auto *top = swatch(32,0), *body = swatch(21,3), *bottom = swatch(19,15);
            const auto *side = swatch(6,1), *rim = swatch(94,12);
            const auto *specular = swatch(93,0), *cap = swatch(6,0);
            const auto *lower = swatch(37,14), *sheen = swatch(66,14);
            const auto *inner = at(inset+20,9);
            auto ramp = [](float t) { t = unit(t); return t*t*(3.f-2.f*t); };
            for (unsigned j = 0; j < 16*s; ++j) {
                const float y = (j+.5f)/s;
                const float edge = unit(1.5f-y);
                const float shade = ramp((y-4.f)/12.f);
                const float glare = ramp(1.f-y/12.f);
                const float bevel = unit(y-10.f)*unit(16.5f-y);
                for (unsigned i = 0; i < 96*s; ++i) {
                    const float x = (i+.5f)/s;
                    const float u = left ? x : 96.f-x;
                    uint8_t *p = &result[(128 * s * j + i) * 4];
                    if (x >= inset && x < inset+62 && y >= 5 && y < 14) {
                        // Keep both horizontal rules exactly one logical texel
                        // deep, so the game's live fill remains unobstructed.
                        const int row = y < 6 ? 5 : (y >= 13 ? 13 : 9);
                        std::memcpy(p, at(inset+20, row), 4);
                        continue;
                    }

                    float ink = 0;
                    if (x >= badgeX && x < badgeX+8 && y >= 1 && y <= 15) {
                        ink = unit(.5f - 3.5f * glyph.distance((x-badgeX-1)*8.f/6.f, (y-2)*11.f/12.f));
                    }
                    const float along = ramp(1.f - std::abs(u-6.4f)/7.2f);
                    const float end = ramp(1.f - std::abs(u - 94.25f) / (7.f - y*.19f));
                    const float band = ramp((u-24.f)/3.f) * ramp((92.f-u)/3.f);
                    const float shine = ramp(1.f - std::abs(u-66.f)/26.f);
                    for (int c = 0; c < 3; ++c) {
                        float v = mix(body[c], bottom[c], shade);
                        v = mix(v, top[c], edge);
                        v = mix(v, mix(side[c], cap[c], edge), along);
                        v = mix(v, mix(rim[c], specular[c], glare), end);
                        const float base = mix(lower[c], sheen[c], shine);
                        if (y < 14.f) {
                            v = mix(v, mix(inner[c], base, ramp((y-9.f)/5.f)), bevel * band);
                        }
                        else {
                            v = mix(v, mix(base, bottom[c], .55f * unit(y-14.f)), band);
                        }
                        p[c] = channel(mix(v, intensity, ink));
                    }
                    p[3] = 255;
                }
            }
            return result;
        }
    };

    inline Pixels remaster(const Pixels &rgba, unsigned s) {
        if (rgba.size() != 128*16*4 || s < 1 || s > 12) return {};
        const Strip strip{rgba};
        if (strip.plate()) return strip.name(s);
        const int x = strip.gauge();
        if (x < 0) return {};
        const int marker = strip.marker(x);
        return marker < 0 ? Pixels{} : strip.meter(x, marker, s);
    }
}
