#include "gt4r/app/piece_pictures.h"

#include "gt4r/app/app.h"

#include "formats/tex1.h"

#include <algorithm>

namespace gt4r {

PiecePictures::~PiecePictures() {
    for (auto& [key, p] : pictures_)
        if (p.texture) SDL_DestroyTexture(p.texture);
}

PiecePictures::Picture* PiecePictures::get(App& app, const std::string& key, const std::string& path) {
    if (auto it = pictures_.find(key); it != pictures_.end()) {
        order_.splice(order_.end(), order_, it->second.used);
        return &it->second;
    }
    Picture p;
    try {
        if (app.vfs())
            if (const std::optional<Bytes> data = app.vfs()->read(path); data && gt3r::Tex1::is_tex1(*data)) {
                const gt3r::Tex1 set = gt3r::Tex1::parse(*data);
                if (!set.textures.empty()) {
                    gt3r::GsMemory gs;
                    set.upload(*data, gs);
                    const gt3r::Tex1::Image img = set.decode(gs, 0);
                    p.texture = SDL_CreateTexture(app.renderer(), SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, int(img.width), int(img.height));
                    if (p.texture) {
                        SDL_UpdateTexture(p.texture, nullptr, img.rgba.data(), int(img.width) * 4);
                        SDL_SetTextureBlendMode(p.texture, SDL_BLENDMODE_BLEND);
                        SDL_SetTextureScaleMode(p.texture, SDL_SCALEMODE_LINEAR);
                        p.w = int(img.width), p.h = int(img.height);
                    }
                }
            }
    } catch (const std::exception&) {
        // (no picture)
    }
    order_.push_back(key);
    p.used = std::prev(order_.end());
    Picture& out = pictures_[key] = p;
    while (pictures_.size() > kKept) { // (the least lately drawn let go)
        const std::string old = order_.front();
        order_.pop_front();
        if (auto it = pictures_.find(old); it != pictures_.end()) {
            if (it->second.texture) SDL_DestroyTexture(it->second.texture);
            pictures_.erase(it);
        }
    }
    return pictures_.count(key) ? &out : nullptr;
}

bool PiecePictures::has(App& app, const std::string& folder, const std::string& name) {
    const Picture* p = get(app, folder + "/" + name, "piece/" + folder + "/" + name + ".img");
    return p && p->texture;
}

bool PiecePictures::draw(App& app, const std::string& folder, const std::string& name, const SDL_FRect& box, float aspect, float opacity) {
    if (name.empty()) return false;
    Picture* p = get(app, folder + "/" + name, "piece/" + folder + "/" + name + ".img");
    if (!p || !p->texture || p->h <= 0) return false;
    const float a = aspect > 0 ? aspect : float(p->w) / float(p->h);
    float w = box.w, h = box.w / a;
    if (h > box.h) h = box.h, w = box.h * a;
    const SDL_FRect at{box.x + (box.w - w) / 2, box.y + (box.h - h) / 2, w, h};
    SDL_SetTextureAlphaModFloat(p->texture, std::clamp(opacity, 0.0f, 1.0f));
    SDL_RenderTexture(app.renderer(), p->texture, nullptr, &at);
    return true;
}

} // namespace gt4r
