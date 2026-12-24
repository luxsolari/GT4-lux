#pragma once

#include "gt4r/formats/db/specdb.h"

namespace gt4r::db {

enum class EventCategory { Other, Beginner, Professional, Extreme, Endurance, National, OneMake };

// Total entrants, including the player; 0 leaves an unclassified event's authored count alone.
int category_field(EventCategory category, int license, int corner);

// Category membership comes from the disc's EventData lists, not race-code prefixes.
// One size per event/series, using its strongest round's license and AI corner-speed setting.
class EventFields {
public:
    static EventFields read(ByteSpan adc, const Table& races, const Labels& labels);
    int field(std::string_view label, int original) const;
    EventCategory category(std::string_view label) const;

private:
    struct Rule {
        EventCategory category = EventCategory::Other;
        int license = 0, corner = 0;
    };
    std::map<std::string, Rule, std::less<>> rules_;
};

} // namespace gt4r::db
