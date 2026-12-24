#pragma once

// The menus' small pictures of the disc (piece/<folder>/<name>.img: car_pict a car's picture, crs_map a course's map, crs_logo
// its name's logo), read when first drawn and kept while they are drawn (the least lately drawn let go past a few dozen).

#include <SDL3/SDL_render.h>

#include <list>
#include <map>
#include <string>

namespace gt4r {

class App;

class PiecePictures {
public:
    ~PiecePictures();
    // The picture fitted inside `box` (its proportions kept, centered); false when the disc has none (nothing drawn).
    // `aspect`: the proportions it is shown at (width over height; 0 its texels'): the menus show car_pict 4:3 whatever its texels.
    bool draw(App& app, const std::string& folder, const std::string& name, const SDL_FRect& box, float aspect = 0, float opacity = 1);
    // Whether the disc has it (read if it is not yet).
    bool has(App& app, const std::string& folder, const std::string& name);

private:
    struct Picture {
        SDL_Texture* texture = nullptr;
        int w = 0, h = 0;
        std::list<std::string>::iterator used;
    };
    Picture* get(App& app, const std::string& key, const std::string& path);
    std::map<std::string, Picture> pictures_;
    std::list<std::string> order_; // the least lately drawn first
    static constexpr size_t kKept = 64;
};

} // namespace gt4r
