#include "gt4r/race/result_pages.h"

#include <set>

namespace gt4r::race {

void prepare_result_pages(StrobeMovie& movie, bool numbered) {
    if (movie.sprites.empty()) return;
    auto& root = movie.sprites[0];
    std::set<std::pair<int, int>> confirmations;
    for (const auto& t : root.tracks)
        if (t.kind == StrobeMovie::kButton) confirmations.emplace(t.first, t.end);
    std::erase_if(root.tracks, [&](const StrobeMovie::Track& t) {
        return t.kind == StrobeMovie::kSprite && t.name.empty() && t.index < movie.sprites.size() &&
               movie.sprites[t.index].tracks.empty() && confirmations.count({t.first, t.end});
    });
    if (!numbered) return;

    std::set<size_t> ranks;
    for (const auto& sprite : movie.sprites)
        for (const auto& t : sprite.tracks)
            if (t.name == "RANK" && t.kind == StrobeMovie::kSprite && t.index < movie.sprites.size()) ranks.insert(t.index);
    const bool baked = std::any_of(ranks.begin(), ranks.end(), [&](size_t index) {
        const auto& tracks = movie.sprites[index].tracks;
        return std::any_of(tracks.begin(), tracks.end(), [](const auto& t) { return t.kind == 0; });
    });
    if (!baked) return; // already adapted (a retry uses the same movie).
    const int font = int(movie.fonts.size());
    movie.fonts.push_back("FC_26*70,70");
    for (size_t index : ranks) {
        for (auto& t : movie.sprites[index].tracks) {
            if (t.kind != 0 || t.index >= movie.shapes.size()) continue;
            // Keep both frames: the disc movie selects the second (orange) frame for the player.
            StrobeMovie::TextField text;
            text.x0 = -22, text.y0 = -18, text.x1 = 22, text.y1 = 20;
            text.font = font, text.height = 26, text.align = 2;
            text.color = t.first == 0 ? 0x80FFFFFFu : 0x800099FFu;
            text.text = "1";
            t.kind = StrobeMovie::kText, t.index = u16(movie.texts.size()), t.name = "NUMBER";
            movie.texts.push_back(std::move(text));
        }
    }
}

void refresh_result_page(StrobePlayer& player, const ResultPage& page, bool points) {
    using V = StrobePlayer::Value;
    for (int slot = 0; slot < ResultPage::kRows; ++slot) {
        const std::string path = "R" + std::to_string(slot + 1);
        const int row = page.row(slot);
        player.set(path, "_visible", V::boolean(row >= 0));
        if (row >= 0) {
            player.set(path + ".BAR.RANK.NUMBER", "text", V::string(std::to_string(row + 1)));
            // The movie updates names/times each frame, but caches POINT when entering the stage.
            // Refresh that field as well when the viewport changes, retaining its own animations.
            if (points) player.set(path + ".BAR.TIME.POINT", "text", player.call("", "getPoint", {V::string(path)}));
        }
    }
}

} // namespace gt4r::race
