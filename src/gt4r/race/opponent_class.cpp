#include "gt4r/race/opponent_class.h"
#include "gt4r/formats/db/specdb.h"
#include "gt4r/sim/showroom.h"

namespace gt4r::race {

std::vector<std::string> event_opponent_pool(db::SpecDb& db, const sim::Program& program,
                                           const std::string& player, int mode) {
    if (mode == 2) return {player};
    if (mode != 1) return {};
    sim::Showroom showroom(db, program);
    const auto* labels = db.labels("ARCADEINFO_NORMAL");
    const auto* table = db.table("ARCADEINFO_NORMAL");
    const auto rated = [&](const std::string& label) {
        RatedOpponent r;
        r.label = label;
        if (const auto f = showroom.stock(label)) r.evaluation = f->evaluation.host();
        const auto id = labels ? labels->id(label) : std::nullopt;
        const ByteSpan row = table && id ? table->row(*id) : ByteSpan{};
        r.racing = !(row.size() > 0x40 && row[0x40] != 0); // MCarData.IsTireNormal, as in Custom race
        return r;
    };
    const auto reference = rated(player);
    std::vector<RatedOpponent> candidates;
    for (const auto& car : db.cars()) candidates.push_back(rated(car.label));
    return opponent_class(reference, candidates);
}

} // namespace gt4r::race
