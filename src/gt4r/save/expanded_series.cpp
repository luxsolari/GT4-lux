#include "gt4r/save/expanded_series.h"
#include "gt4r/race/race_log.h"

namespace gt4r::save {

int expanded_series_count(const menu::GameState& s) {
    const auto& b = s.championship_rest;
    if (!s.suspended || b.size() < 6 || b[1] != 'G' || b[2] != '4') return 0;
    return b[3] == 1 && b[4] > 6 && b[4] <= 32 ? b[4] : -1;
}

std::string expanded_series_file(u32 serial) {
    return "series-" + std::to_string(serial) + ".gt4r";
}

Bytes encode_expanded_series(const menu::GameState& s) {
    if (s.series.entrants.size() > 32) throw FormatError("championship: more than 32 entrants");
    race::ByteWriter w;
    w.u32v(1), w.u32v(s.garage_key), w.u32v(s.garage_serial);
    w.str(s.series.label), w.s32v(s.series.races_run), w.s32v(s.series.race_count);
    w.u32v(u32(s.series.entrants.size()));
    for (const auto& e : s.series.entrants)
        w.u32v(u32(e.code)), w.u32v(u32(e.code >> 32)), w.s32v(e.paint), w.s32v(e.points);
    return std::move(w.b);
}

bool decode_expanded_series(ByteSpan bytes, menu::GameState& s) {
    try {
        race::ByteReader r{bytes};
        if (r.u32v() != 1 || r.u32v() != s.garage_key || r.u32v() != s.garage_serial) return false;
        auto series = s.series;
        if (r.str(256) != series.label || r.s32v() != series.races_run || r.s32v() != series.race_count) return false;
        const u32 count = r.u32v();
        if (count <= 6 || count > 32 || int(count) != expanded_series_count(s) || series.entrants.size() != 6) return false;
        series.entrants.clear();
        for (u32 i = 0; i < count; ++i) {
            menu::GameState::Series::Entrant e;
            const u64 lo = r.u32v(), hi = r.u32v();
            e.code = lo | hi << 32, e.paint = r.s32v(), e.points = r.s32v();
            if (i < 6) {
                const auto& old = s.series.entrants[i];
                if (e.code != old.code || e.paint != old.paint || e.points != old.points) return false;
            }
            series.entrants.push_back(e);
        }
        if (!r.done()) return false;
        s.series = std::move(series);
        return true;
    } catch (const FormatError&) {
        return false;
    }
}

} // namespace gt4r::save
