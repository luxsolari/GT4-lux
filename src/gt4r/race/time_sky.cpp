#include "gt4r/race/time_sky.h"

#include <SDL3/SDL_surface.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace gt4r::race {

using gt3r::u32, gt3r::u8;

const TimeSky kTimeSkies[kTimeSkyCount] = {
    {"dawn", 6.3f, {0.46f, 0.45f, 0.52f}, 0.85f},
    {"sunrise", 7.0f, {0.59f, 0.57f, 0.59f}, 0.9f},
    {"morning", 8.5f, {0.86f, 0.85f, 0.86f}, 1},
    {"mid_morning", 10.5f, {1, 1, 1}, 1},
    {"noon", 12.0f, {1, 1, 1}, 1},
    {"afternoon", 14.0f, {1, 1, 1}, 1},
    {"late_afternoon", 16.5f, {1, 1, 1}, 1},
    {"sunset", 17.8f, {1, 1, 1}, 1},
    {"dusk_1", 19.2f, {0.80f, 0.79f, 0.82f}, 0.95f},
    {"dusk_2", 20.0f, {0.46f, 0.46f, 0.56f}, 0.85f},
    {"night", 22.0f, {0.07f, 0.095f, 0.16f}, 0.45f},
    {"moonrise", 23.0f, {0.08f, 0.11f, 0.18f}, 0.65f},
    {"moon_noon", 1.0f, {0.08f, 0.11f, 0.18f}, 0.65f},
};

SkyBlend sky_blend(float hour) {
    // The last night sky holds until an hour before dawn: a straight blend over five hours would light the small hours.
    constexpr float kNightEnds = 5.3f;
    const int last = kTimeSkyCount - 1;
    const float first = kTimeSkies[0].hour;
    if (hour >= kTimeSkies[last].hour && hour < first)
        return {last, 0, std::clamp((hour - kNightEnds) / (first - kNightEnds), 0.0f, 1.0f)};
    for (int i = 0; i < last; ++i) {
        const float a = kTimeSkies[i].hour;
        float b = kTimeSkies[i + 1].hour, h = hour;
        if (b < a) b += 24; // (over midnight)
        if (h < a && b > 24) h += 24;
        if (h >= a && h < b) return {i, i + 1, (h - a) / (b - a)};
    }
    return {0, 0, 0};
}

namespace {
constexpr int kWidth = 2048, kHeight = 1024;
constexpr float kPi = 3.14159265f;

struct Panorama {
    int w = 0, h = 0;
    std::vector<u32> rgba;
};

bool load(const std::string& path, Panorama& p) {
    SDL_Surface* raw = SDL_LoadBMP(path.c_str());
    SDL_Surface* rgba = raw ? SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32) : nullptr;
    SDL_DestroySurface(raw);
    if (!rgba) return false;
    p.w = rgba->w, p.h = rgba->h;
    p.rgba.resize(size_t(p.w) * size_t(p.h));
    for (int y = 0; y < p.h; ++y)
        std::copy_n(reinterpret_cast<const u32*>(static_cast<const u8*>(rgba->pixels) + size_t(y) * size_t(rgba->pitch)), p.w, p.rgba.begin() + size_t(y) * size_t(p.w));
    SDL_DestroySurface(rgba);
    return true;
}

// The panorama's colour towards `d`, at the sky texels' half brightness (the game doubles the picture), in the sky's look.
u32 sample(const Panorama& p, const float d[3], const TimeSky& sky) {
    const float az = std::atan2(d[2], d[0]), el = std::atan2(d[1], std::hypot(d[0], d[2]));
    float u = az / (2 * kPi);
    u -= std::floor(u);
    const float x = u * float(p.w) - 0.5f, y = std::clamp((0.5f - el / kPi) * float(p.h) - 0.5f, 0.0f, float(p.h - 1));
    const int ix = int(std::floor(x)), iy = int(y);
    const float fx = x - float(ix), fy = y - float(iy);
    const int x0 = (ix + p.w) % p.w, x1 = (ix + 1) % p.w, y1 = std::min(iy + 1, p.h - 1);
    const u32 c[4] = {p.rgba[size_t(iy) * size_t(p.w) + size_t(x0)], p.rgba[size_t(iy) * size_t(p.w) + size_t(x1)],
                      p.rgba[size_t(y1) * size_t(p.w) + size_t(x0)], p.rgba[size_t(y1) * size_t(p.w) + size_t(x1)]};
    float rgb[3];
    for (int k = 0; k < 3; ++k) {
        const auto ch = [&](int i) { return float((c[i] >> (8 * k)) & 255u); };
        rgb[k] = 0.5f * ((ch(0) * (1 - fx) + ch(1) * fx) * (1 - fy) + (ch(2) * (1 - fx) + ch(3) * fx) * fy);
    }
    const float grey = 0.299f * rgb[0] + 0.587f * rgb[1] + 0.114f * rgb[2];
    u32 out = 0xFF000000u;
    for (int k = 0; k < 3; ++k) out |= u32(std::clamp((grey + (rgb[k] - grey) * sky.saturation) * sky.gain[k], 0.0f, 255.0f) + 0.5f) << (8 * k);
    return out;
}

// The primitives that draw texture `index`, rasterised over it: each texel takes the sky in its point's direction.
void paint(const gt3r::scene::Model& m, int index, const Panorama& p, const TimeSky& sky, std::vector<u32>& out) {
    std::vector<u8> done(size_t(kWidth) * kHeight, 0);
    for (const gt3r::scene::Mesh& mesh : m.meshes)
        for (const gt3r::scene::Primitive& prim : mesh.primitives) {
            if (prim.texture != index) continue;
            for (u32 i = prim.first_index; i + 2 < prim.first_index + prim.index_count; i += 3) {
                const gt3r::scene::Vertex* v[3];
                for (int k = 0; k < 3; ++k) v[k] = &mesh.vertices[mesh.indices[i + u32(k)]];
                float tx[3], ty[3];
                for (int k = 0; k < 3; ++k) tx[k] = v[k]->uv[0] * kWidth, ty[k] = v[k]->uv[1] * kHeight;
                const float ax = tx[1] - tx[0], ay = ty[1] - ty[0], bx = tx[2] - tx[0], by = ty[2] - ty[0];
                const float det = ax * by - bx * ay;
                if (std::fabs(det) < 1e-6f) continue;
                const int x0 = std::max(int(std::floor(std::min({tx[0], tx[1], tx[2]}) - 1)), 0), x1 = std::min(int(std::ceil(std::max({tx[0], tx[1], tx[2]}) + 1)), kWidth);
                const int y0 = std::max(int(std::floor(std::min({ty[0], ty[1], ty[2]}) - 1)), 0), y1 = std::min(int(std::ceil(std::max({ty[0], ty[1], ty[2]}) + 1)), kHeight);
                for (int y = y0; y < y1; ++y)
                    for (int x = x0; x < x1; ++x) {
                        const float dx = float(x) + 0.5f - tx[0], dy = float(y) + 0.5f - ty[0];
                        const float l1 = (dx * by - bx * dy) / det, l2 = (ax * dy - dx * ay) / det, l0 = 1 - l1 - l2;
                        if (l0 < -0.02f || l1 < -0.02f || l2 < -0.02f) continue;
                        float d[3];
                        for (int k = 0; k < 3; ++k) d[k] = l0 * v[0]->pos[k] + l1 * v[1]->pos[k] + l2 * v[2]->pos[k];
                        const size_t at = size_t(y) * kWidth + size_t(x);
                        out[at] = sample(p, d, sky), done[at] = 1;
                    }
            }
        }
    // Texels no triangle covers take the nearest covered one above or below.
    for (const int step : {1, -1})
        for (int n = 1; n < kHeight; ++n) {
            const int y = step > 0 ? n : kHeight - 1 - n;
            for (int x = 0; x < kWidth; ++x) {
                const size_t at = size_t(y) * kWidth + size_t(x), from = size_t(y - step) * kWidth + size_t(x);
                if (!done[at] && done[from]) out[at] = out[from], done[at] = 1;
            }
        }
}
} // namespace

bool paint_sky(gt3r::scene::Model& dome, const std::string& folder, const TimeSky& sky) {
    Panorama p;
    if (!load(folder + "/" + sky.name + ".bmp", p)) return false;
    std::vector<int> named;
    for (const gt3r::scene::Mesh& mesh : dome.meshes)
        for (const gt3r::scene::Primitive& prim : mesh.primitives)
            if (prim.texture >= 0 && std::find(named.begin(), named.end(), prim.texture) == named.end()) named.push_back(prim.texture);
    for (const int index : named) {
        std::vector<u32> pixels(size_t(kWidth) * kHeight, 0xFF000000u);
        paint(dome, index, p, sky, pixels);
        gt3r::scene::Texture& t = dome.textures[size_t(index)];
        t.width = kWidth, t.height = kHeight;
        t.rgba = std::move(pixels);
        t.clamp_u = t.clamp_v = true; // (each texture is part of the dome: its edges' neighbours are not its opposite edges)
    }
    return !named.empty();
}

} // namespace gt4r::race
