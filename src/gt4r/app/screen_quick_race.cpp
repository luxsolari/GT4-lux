// Quick race: any event of the game with any car, nothing to unlock, nothing written to the saved game. Gran Turismo mode's events
// (each race of its event lists, championships' races one at a time), the license tests (the test itself, or a free run on its
// course), the missions and Arcade's single race on any course, each with the player's choice of car and color (car_picker.h).
//
// Pages: the event lists, an event list's events, then the setup (car, color, gearbox; Arcade: difficulty and laps; a license test:
// the test or a free run) and Start. The race runs on menus of its own (a new game's, booted for it, holding every license, so
// that an event asking for one offers A-spec; the player's options read from the data folder and never written back; the first view the last race's, [cameras] last_view): the event's own race sequence as Gran Turismo mode starts it (the event page's
// 0x... entry: race_code, no course, no opponents chosen; `solo_event`, `license`, `mission`), Arcade's single race as Arcade's
// GameRoot.doGame sets it up (its set_enemy_cars run in Arcade's own script, then every entry through MCarData.ShiftCarCode),
// with the pages the race sequence shows before and after the race. The race's results go into that new game only. Leaving the
// race comes back here. Replays saved from it go to the data folder's replays as any race's.
//
// The last choices are kept in config.ini [quickrace] (`event`, `car`, `paint`, `mt`, `level`, `laps`, `run`, `opponents`).
//
// Scripted runs (tests, pictures):
//   GT4R_QUICKRACE="event=am_sunday_0001,car=ka_01,paint=1,mt=1,start"
// selects the event (a race's label; `arcade:<course>` Arcade's single race there; `license:<test>` a test, `mission:<label>`)
// and the car; `level=<n>` Arcade's difficulty (the slider's value), `laps=<n>` its laps, `run=free` a license test's free run,
// `opponents=none` an event's race without its opponents;
// `page=setup` / `page=cars` opens that page; `start` starts the race at once.
// A custom race: `page=custom` (or `race=<saved name>`) with `course=<label>`, `car`, `paint`, `mt`, `laps=<n>`, `place=<n>` (1
// pole), `grid=<car>:<paint>[:<skill>]/...` (the opponents; skill 0 Beginner .. 4 Expert or its name, 3 Professional when not given; `grid=none` none), `order=listed|fastest|slowest|random`, `fill=<level>` (drawn as Arcade draws them), `save=<name>`, `start`;
// ours past those: `catchup=off|weak|strong` (or 0 .. 2), `ocars=any|class|model`, `qualify=1`, `tire=<kind>` (1, 3 .. 10),
// `otire=own`, `wear_rate=<original|off|0.5|1|2|3|5|10>`, `fuel_rate=<the same>` (the older `wear=0|1|2` maps Off/1x/2x),
// `tod=track|dawn|morning|midday|evening|sunset|dusk|twilight|night`, `tspeed=0 .. 6`.
//
// The custom race (the list's first item): any course, the laps, the player's car, color and place, none or up to 31 opponents on a
// circuit (a course whose own field, MCourseData.GetMaxCarNum, is 6), else up to the course's own field, each any car and color. It runs as Arcade's single race on its row sample_entry_6 (its
// start and drivers), the entry table as doGame leaves it. Ours on top of it, each from the game's own systems where it has one:
// a skill per opponent (race/pace), the online races' boost as a catch-up (net::lan_boost), the opponents' cars by a rule
// (class_pool: the player's car's kind and evaluation), Free Qualify before the race setting the grid, the tire kinds per car
// and independent tire-wear and fuel-consumption rates (race/consumption), and a time of day on a daytime course
// (race/time_of_day.h). The page draws
// in two columns (render_custom): the race's rows under the course's logo and map, the lineup in start order with the cars'
// pictures (piece_pictures.h), and the buttons.
// "Fill the grid like Arcade" draws the opponents with Arcade's own set_enemy_cars at a level of -10 .. 10. Saved under a name
// in [quickrace_race<n>]; the last in [quickrace_custom].
// "Grid order" places the opponents around the player's place as listed, fastest or slowest first (pace_of: the car's
// evaluation in the showroom data and the skill's lap factor), or shuffled at each start.

#include "gt4r/app/app.h"
#include "gt4r/app/car_picker.h"
#include "gt4r/app/page.h"
#include "gt4r/app/piece_pictures.h"
#include "gt4r/app/race_common.h"
#include "gt4r/app/text_field.h"

#include "base/log.h"
#include "gt4r/formats/course/course_file.h"
#include "gt4r/formats/db/race_events.h"
#include "gt4r/formats/db/race_labels.h"
#include "gt4r/menu/game.h"
#include "gt4r/menu/project.h"
#include "gt4r/menu/race_natives.h"
#include "gt4r/menu/runtime.h"
#include "gt4r/menu/save_editor.h"
#include "gt4r/race/consumption.h"
#include "gt4r/race/drive_camera.h"
#include "gt4r/race/time_of_day.h"
#include "gt4r/race/opponent_class.h"
#include "gt4r/save/host_files.h"
#include "gt4r/script/vm.h"
#include "gt4r/sim/equipment.h"
#include "gt4r/sim/program.h"
#include "gt4r/sim/showroom.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <set>

namespace gt4r {

namespace {

// The name Arcade's CarRoot keeps the paint under (the online public test's: last_color_index).
const char* arcade_paint_name(script::Vm& vm) {
    const std::shared_ptr<script::Module> root = vm.lookup("ArcadeProject::CarRoot").as<script::Module>();
    return root && !root->find("current_col") && root->find("last_color_index") ? "last_color_index" : "current_col";
}

using script::Value;

enum class Kind { Event, License, Mission, Arcade };

struct QuickEvent {
    std::string id;       // [quickrace] event: the race's label, or "arcade:<course>"
    std::string race;     // the RACE label as the menus give it ("am_sunday_0001", "l0b0001"; Arcade: none)
    std::string name;     // as listed
    std::string course;   // its course's label (crs/<course>)
    std::string course_name;
    Kind kind = Kind::Event;
    int laps = 0, grid = 0; // the event row's (0: none)
};

struct Category {
    std::string title, group; // group: the heading it is listed under
    std::vector<size_t> events;
};

constexpr const char* kSection = "quickrace";

// A script function called with these values.
Value call(script::Vm& vm, const Value& fn, std::vector<Value> args) { return vm.call(fn, args); }
Value call(script::Vm& vm, const std::string& path, std::vector<Value> args) { return vm.call(vm.lookup(path), args); }

menu::RuntimeConfig menus_config(App& app) {
    menu::RuntimeConfig config;
    gt3r::Vfs* vfs = app.vfs();
    config.list = [vfs](const std::string& folder) { return vfs->list_dir(folder); };
    if (Disc* disc = app.disc()) {
        config.program_image = [disc] { return disc->program_image(); };
        config.region = disc->info().region, config.product = disc->info().product;
    }
    const bool prologue = app.db() && app.db()->prologue();
    if (const std::vector<std::string> languages = menu::project_languages(config.list, prologue ? "prologue" : "boot"); !languages.empty()) {
        config.language = languages[0];
        if (Disc* disc = app.disc(); disc && std::find(languages.begin(), languages.end(), disc->info().language) != languages.end())
            config.language = disc->info().language;
    }
    return config; // (no data folder: no options file, no memory card; nothing is written)
}

std::string config_get(App& app, const char* key, const std::string& fallback = {}) {
    const std::optional<std::string> v = app.config().get(kSection, key);
    return v ? *v : fallback;
}
int config_int(App& app, const char* key, int fallback) {
    const std::string v = config_get(app, key);
    return v.empty() ? fallback : std::atoi(v.c_str());
}

// A custom race (config.ini: the last one in [quickrace_custom], saved ones in [quickrace_race<n>] with `name`).
constexpr const char* kCustomSection = "quickrace_custom";
constexpr const char* kSavedSection = "quickrace_race";
constexpr int kMaxLaps = 99;

// An opponent's skill (ours: the game sets none per driver): its computer driver's arcs' speeds, braking and throttle as
// percents of the event's own (sim::ai::Pace::skill_*). Professional is the game's own driving.
struct Skill {
    const char* name;
    u8 corner, brake, throttle;
};
constexpr Skill kSkills[] = {
    {"Beginner", 82, 76, 85}, {"Amateur", 88, 84, 92}, {"Intermediate", 93, 90, 100}, {"Professional", 100, 100, 100}, {"Expert", 104, 104, 100},
};
constexpr int kSkillCount = int(std::size(kSkills));
// An opponent's lap time at each skill over Professional's (measured: a car alone at Tsukuba and Grand Valley).
constexpr float kSkillLap[] = {1.115f, 1.066f, 1.032f, 1.0f, 0.982f};

// The order of the opponents on the grid (the player's place is kept): as listed, the fastest (their car's evaluation and
// their skill) ahead, the slowest ahead, or drawn at every start.
enum class GridOrder { Listed, Fastest, Slowest, Random };
constexpr const char* kGridOrderNames[] = {"As listed", "Fastest first", "Slowest first", "Random"};
constexpr const char* kGridOrderKeys[] = {"listed", "fastest", "slowest", "random"};
GridOrder grid_order_of(const std::string& t) {
    for (int i = 0; i < 4; ++i)
        if (t == kGridOrderKeys[i]) return GridOrder(i);
    return GridOrder::Listed;
}
// The catch-up: Gran Turismo 4's own online races' Boost (net::lan_boost): the cars behind hurried, by up to 7 % (Weak) or
// 10 % (Strong) a car's gap past 20 m and 10 m.
constexpr const char* kCatchUpNames[] = {"Off", "Weak", "Strong"};
constexpr const char* kCatchUpKeys[] = {"off", "weak", "strong"};
int catch_up_of(const std::string& t) {
    for (int i = 0; i < 3; ++i)
        if (t == kCatchUpKeys[i] || t == std::to_string(i)) return i;
    return t == "on" ? 1 : 0;
}
// Which cars the opponents race: any (as chosen), the player's car's class (its kind, road or race car by its tires as
// MCarData.IsTireNormal tells them, and an evaluation near its own, as Arcade draws opponents around it), or its model.
constexpr const char* kOpponentCarNames[] = {"Any", "Same class", "Same model"};
constexpr const char* kOpponentCarKeys[] = {"any", "class", "model"};
int opponent_cars_of(const std::string& t) {
    for (int i = 0; i < 3; ++i)
        if (t == kOpponentCarKeys[i] || t == std::to_string(i)) return i;
    return 0;
}
// The tires (ours, as Arcade's setting page offers them: its SettingPopup's tire_type_N, the race's tire kind N): -1 Arcade's
// own choice for the player's car (Sports: Medium on a road car, Racing: Hard on a race car); dirt and snow courses put their
// own kinds on every car.
constexpr std::pair<int, const char*> kTireKinds[] = {{-1, "Arcade's choice"}, {1, "Comfort"}, {3, "Sports: Hard"}, {4, "Sports: Medium"},
                                                      {5, "Sports: Soft"}, {6, "Racing: Super Hard"}, {7, "Racing: Hard"}, {8, "Racing: Medium"},
                                                      {9, "Racing: Soft"}, {10, "Racing: Super Soft"}};
const char* tire_name(int kind) {
    for (const auto& [k, n] : kTireKinds)
        if (k == kind) return n;
    return "Arcade's choice";
}
constexpr int kDefaultSkill = 3;
int skill_of(const std::string& t) { // a number (0 Beginner .. 4 Expert) or a name; "" the default
    if (t.empty()) return kDefaultSkill;
    const auto lower = [](std::string v) {
        for (char& c : v) c = char(std::tolower(u8(c)));
        return v;
    };
    for (int i = 0; i < kSkillCount; ++i)
        if (lower(t) == lower(kSkills[i].name)) return i;
    return std::isdigit(u8(t[0])) ? std::clamp(std::atoi(t.c_str()), 0, kSkillCount - 1) : kDefaultSkill;
}

struct CustomRace {
    std::string name; // a saved race's ("" : not saved)
    std::string course;
    int laps = 2, place = -1; // the player's start place (0 the front; -1 the back)
    GridOrder order = GridOrder::Listed;
    int catch_up = 0; // kCatchUpNames
    int opponent_cars = 0; // kOpponentCarNames
    bool qualifying = false; // a Free Qualify before the race (the grid by best laps)
    int tire = -1;           // the player's tire kind (kTireKinds; -1 Arcade's choice)
    bool own_tires = false;  // each opponent its own kind (road cars Sports: Medium, race cars Racing: Hard), else the player's
    race::Consumption consumption; // independent tire-wear and fuel-consumption rates
    int tod = 0, tod_speed = 0; // the time of day (race::time_name: 0 the course's own) and the clock's speed (race::speed_name)
    PickedCar car;
    std::vector<PickedCar> opponents;
    bool chosen = false; // its opponents were chosen (none too); a race never chosen is filled like Arcade when it opens
    std::vector<int> skills; // by the opponent's number (kSkills; past its end: kDefaultSkill)

    int skill(size_t k) const { return k < skills.size() ? skills[k] : kDefaultSkill; }
    void set_skill(size_t k, int s) {
        if (skills.size() <= k) skills.resize(k + 1, kDefaultSkill);
        skills[k] = std::clamp(s, 0, kSkillCount - 1);
    }
    // "label:paint[:skill]"
    static PickedCar parse(const std::string& t, int* skill = nullptr) {
        PickedCar c;
        const size_t colon = t.find(':');
        c.label = t.substr(0, colon);
        if (colon != std::string::npos) c.paint = std::max(0, std::atoi(t.c_str() + colon + 1));
        const size_t second = colon == std::string::npos ? colon : t.find(':', colon + 1);
        if (skill) *skill = skill_of(second == std::string::npos ? std::string() : t.substr(second + 1));
        return c;
    }
    void add(const std::string& t) {
        int s = kDefaultSkill;
        opponents.push_back(parse(t, &s));
        set_skill(opponents.size() - 1, s);
    }
    void read(const gt3r::IniDocument& cfg, const std::string& section) {
        const auto get = [&](const char* k) { return cfg.get(section, k).value_or(""); };
        name = get("name"), course = get("course");
        if (const std::string v = get("laps"); !v.empty()) laps = std::clamp(std::atoi(v.c_str()), 1, kMaxLaps);
        if (const std::string v = get("place"); !v.empty()) place = std::atoi(v.c_str());
        order = grid_order_of(get("grid_order"));
        catch_up = catch_up_of(get("catch_up"));
        opponent_cars = opponent_cars_of(get("opponent_cars"));
        qualifying = get("qualifying") == "on";
        tire = get("tires").empty() || get("tires") == "arcade" ? -1 : std::clamp(std::atoi(get("tires").c_str()), 0, 10);
        own_tires = get("opponent_tires") == "own";
        consumption = race::Consumption::load_migrating(cfg, section.c_str());
        tod = 0, tod_speed = 0;
        for (int i = 0; i < race::kTimeCount; ++i)
            if (get("time_of_day") == race::time_key(i)) tod = i;
        for (int i = 0; i < race::kSpeedCount; ++i)
            if (get("time_speed") == std::to_string(int(race::speed_value(i)))) tod_speed = i;
        car = parse(get("car"));
        opponents.clear(), skills.clear();
        chosen = cfg.get(section, "opponents").has_value();
        const int n = std::clamp(std::atoi(get("opponents").c_str()), 0, 63);
        for (int k = 1; k <= n; ++k) add(cfg.get(section, "opponent" + std::to_string(k)).value_or(""));
    }
    void write(gt3r::IniDocument& cfg, const std::string& section) const {
        std::vector<gt3r::IniDocument::Section>& all = cfg.sections(); // (written anew: no opponents left over from a larger field)
        all.erase(std::remove_if(all.begin(), all.end(), [&](const gt3r::IniDocument::Section& x) { return x.name == section; }), all.end());
        cfg.set(section, "name", name), cfg.set(section, "course", course), cfg.set(section, "laps", std::to_string(laps));
        cfg.set(section, "place", std::to_string(place)), cfg.set(section, "car", car.label + ":" + std::to_string(car.paint));
        cfg.set(section, "grid_order", kGridOrderKeys[int(order)]);
        cfg.set(section, "catch_up", kCatchUpKeys[std::clamp(catch_up, 0, 2)]);
        cfg.set(section, "opponent_cars", kOpponentCarKeys[std::clamp(opponent_cars, 0, 2)]);
        cfg.set(section, "qualifying", qualifying ? "on" : "off");
        cfg.set(section, "tires", tire < 0 ? std::string("arcade") : std::to_string(tire));
        cfg.set(section, "opponent_tires", own_tires ? "own" : "same");
        consumption.store(cfg, section.c_str());
        cfg.set(section, "time_of_day", race::time_key(tod)), cfg.set(section, "time_speed", std::to_string(int(race::speed_value(tod_speed))));
        cfg.set(section, "opponents", std::to_string(opponents.size()));
        for (size_t k = 0; k < opponents.size(); ++k)
            cfg.set(section, "opponent" + std::to_string(k + 1), opponents[k].label + ":" + std::to_string(opponents[k].paint) + ":" + std::to_string(skill(k)));
    }
    // Each entry's start place by its number (0 the player's): the player's place, the opponents in the others in `ranked`
    // order (opponent indices, the first nearest the front; empty: as listed).
    std::vector<int> grid_slots(const std::vector<int>& ranked = {}, bool draw_place = false) const {
        const int n = int(opponents.size()) + 1;
        int mine = qualifying || place < 0 ? n - 1 : std::min(place, n - 1);
        if (!qualifying && place == -2 && draw_place) {
            std::mt19937 random(std::random_device{}());
            mine = std::uniform_int_distribution<int>(0, n - 1)(random);
        }
        std::vector<int> out(size_t(n), 0);
        out[0] = mine;
        for (int r = 0; r < n - 1; ++r) {
            const int k = size_t(n - 1) == ranked.size() ? ranked[size_t(r)] : r;
            out[size_t(k) + 1] = r < mine ? r : r + 1;
        }
        return out;
    }
};

class QuickRaceScreen : public Screen {
public:
    explicit QuickRaceScreen(App& app) : app_(app) {
        db::SpecDb* sdb = app.db();
        if (!sdb || !app.vfs()) throw FormatError("This disc's events are not read yet.");
        prologue_ = sdb->prologue();
        cars_ = CarCatalog::of(app);
        if (prologue_) read_prologue(app);
        else read_events(app);
        // The last choices.
        car_.label = config_get(app, "car");
        car_.paint = config_int(app, "paint", 0);
        if (!cars_->find(car_.label) && !cars_->cars().empty()) car_ = {cars_->cars().front().label, 0};
        if (prologue_ && !prologue_races_.count(car_.label) && !prologue_races_.empty()) car_ = {prologue_races_.begin()->first, 0};
        manual_ = config_int(app, "mt", 0) != 0;
        level_ = config_int(app, "level", 0);
        laps_ = std::clamp(config_int(app, "laps", 0), 0, 99);
        free_run_ = config_get(app, "run") == "free";
        alone_ = config_get(app, "opponents") == "none";
        const std::string last = config_get(app, "event");
        for (size_t i = 0; i < events_.size(); ++i)
            if (events_[i].id == last) event_ = int(i);
        custom_.read(app.config(), kCustomSection);
        if (!cars_->find(custom_.car.label)) custom_.car = car_;
        read_saved();
        pages_.push_back({Page::Top});
        script_from_env();
    }

    void update(App& app, double) override {
        if (name_field_.active()) return edit(app);
        if (!error_.empty() && app.menu().pressed(PadButton::Cross)) error_.clear();
        if (script_start_) {
            script_start_ = false;
            start(app);
            return;
        }
        if (std::exchange(script_cars_, false)) {
            CarPickerOptions o;
            o.title = "QUICK RACE: YOUR CAR", o.now = car_;
            with_classes(o);
            app.push(make_car_picker(app, cars_, o, [this](const PickedCar& c) { car_ = c, keep(); }));
            return;
        }
        if (script_custom_start_) {
            script_custom_start_ = false;
            start_custom(app);
            return;
        }
        Page& p = pages_.back();
        if (p.kind == Page::Setup) build_ahead(app);
        if (p.kind == Page::Custom) {
            app.course_ahead().want(app.vfs(), app.gpu(), custom_.course);
            update_custom(app);
        } else {
            build(p);
            p.rows.update(app);
        }
        if (go_) {
            const std::function<void()> go = std::exchange(go_, {});
            go();
            return;
        }
        if (app.menu().pressed(PadButton::Triangle)) {
            if (pages_.size() > 1) pages_.pop_back();
            else app.course_ahead().drop(), app.pop();
        }
    }

    void on_event(App&, const SDL_Event& e) override {
        name_field_.event(e);
    }

    void render(App& app, Ui& ui) override {
        Page& p = pages_.back();
        build(p);
        if (name_field_.keyboard_open()) {
            page_header(app, ui, "QUICK RACE", "Save the custom race");
            return name_field_.draw(ui);
        }
        if (p.kind == Page::Custom) return render_custom(app, ui);
        page_header(app, ui, "QUICK RACE", title(p));
        p.rows.render(ui, {20, 28, 410, 17 * 18 + 1});
        float y = 34;
        const auto line = [&](const std::string& t, Color c = colors::kText) {
            for (const std::string& l : Ui::wrap(t, 180)) ui.text(446, y, l, c), y += 12;
        };
        const QuickEvent* e = shown_event(p);
        if (e) {
            line(e->name);
            line(e->course_name, colors::kDim);
            if (e->kind == Kind::Event && e->laps > 0) line(std::to_string(e->laps) + (e->laps == 1 ? " lap" : " laps"), colors::kDim);
            if (e->kind == Kind::Event && e->grid > 1) line(alone_ ? std::string("You race alone.") : std::to_string(e->grid - 1) + " opponents", colors::kDim);
            y += 8;
        }
        if (p.kind == Page::Custom) {
            line("Custom race", colors::kText);
            line(course_name(custom_.course), colors::kDim);
            const int field = field_size(custom_.course);
            line(field <= 1 ? std::string("This course races one car.") : "Up to " + std::to_string(field) + " cars on this course.", colors::kDim);
            y += 8;
            if (custom_.opponents.empty()) line("You race alone.", colors::kDim);
            line("Fill the grid like Arcade draws the opponents at a level, or choose each car. Each opponent's skill (left and right on its row) sets how fast its driver takes the corners, how late it brakes and how hard it accelerates; Professional is the game's own driving.", colors::kDim);
            if (name_field_.active()) y += 8, line("Type a name, then Enter.", colors::kAccent), line(name_field_.text + "_", colors::kText);
        } else if (p.kind == Page::Top)
            line("Any event of the game with any car. Nothing is unlocked and nothing is saved to your game.", colors::kDim);
        if (p.kind == Page::Tires) {
            line("Tires", colors::kText);
            line("Arcade puts one kind on every car: the one chosen for yours. \"Each its own kind\" puts Sports: Medium on the road cars and Racing: Hard on the race cars among the opponents.", colors::kDim);
            y += 6;
            line("Tire wear and fuel consumption are independent rates: Original uses the race's rules, Off disables the wear or fuel use, and 0.5x through 10x scales it. A positive tire rate enables wear even in a race without it; new tires take about 15 km to reach full grip. Dirt and snow courses take their own tires.", colors::kDim);
        }
        if (p.kind == Page::Setup) {
            line("The event's entry rules are not asked for. The results are not kept in your game.", colors::kDim);
        }
        if (!error_.empty()) y += 8, line(error_, colors::kBad);
        const std::string hint = p.rows.hint();
        ui.footer(hint + (hint.empty() ? "" : "  ") + "{Triangle}: back");
    }

private:
    struct Page {
        enum Kind { Top, List, Setup, Custom, Courses, Tires } kind = Top;
        size_t category = 0;
        PageRows rows;
    };

    // ---- The events ----------------------------------------------------------------------------------------------------
    // Gran Turismo 4 Prologue: its arcade's courses and cars (the configuration script's main::prologue ArcadeCourseList and
    // ArcadeCarList), the race as its arcade's setupRace sets it up.
    void read_prologue(App& app) {
        probe_ = new_menus(app);
        script::Vm& vm = probe_->vm();
        std::map<std::string, std::string> names;
        for (const db::CourseEntry& c : app.db()->courses())
            if (!c.name.empty() && can_show(c.name)) names[c.label] = c.name;
        Category cat{"Single Race", "Arcade", {}};
        if (const std::vector<Value>* crs = vm.attribute(vm.lookup("main::prologue::ArcadeCourseList"), "crs_list").items())
            for (const Value& c : *crs) {
                QuickEvent q;
                q.kind = Kind::Arcade, q.course = vm.attribute(c, "code").to_string();
                if (q.course.empty() || !app.vfs()->exists("crs/" + q.course)) continue;
                std::string name = names.count(q.course) ? names[q.course] : q.course; // (the label, where the disc's name cannot be shown)
                if (!name.empty()) name[0] = char(std::toupper(static_cast<unsigned char>(name[0])));
                q.id = "arcade:" + q.course, q.name = q.course_name = name;
                q.grid = std::max(1, int(vm.attribute(c, "max_entry").as_float()));
                prologue_dirt_[q.course] = vm.attribute(c, "is_dirt").truthy();
                cat.events.push_back(events_.size());
                events_.push_back(std::move(q));
            }
        if (const std::vector<Value>* cars = vm.attribute(vm.lookup("main::prologue::ArcadeCarList"), "car_list").items())
            for (const Value& c : *cars) prologue_races_[vm.attribute(c, "car_code").to_string()] = vm.attribute(c, "race_code").to_string();
        if (!cat.events.empty()) categories_.push_back(std::move(cat));
        LOG_INFO("Quick race: Prologue's arcade, %zu courses, %zu cars", events_.size(), prologue_races_.size());
    }

    void read_events(App& app) {
        gt3r::Vfs* vfs = app.vfs();
        const auto read = [vfs](const std::string& path) { return vfs->read(path); };
        menu::SaveEditor editor(read, menus_config(app));
        editor.start(menu::GameState{});
        const db::RaceEvents rows(*app.db(), read);
        const std::string region = app.disc() ? app.disc()->info().region : std::string("us");
        std::map<std::string, std::string> course_names;
        // (names the app's pages cannot show are made of the database's American names or the labels)
        for (const menu::SaveEditor::Course& c : editor.courses())
            if (can_show(c.name)) course_names[c.label] = c.name;
        for (const db::CourseEntry& c : app.db()->courses())
            if (!course_names.count(c.label) && !c.name.empty() && can_show(c.name)) course_names[c.label] = c.name;
        const auto course_name = [&](const std::string& label) {
            const auto it = course_names.find(label);
            return it != course_names.end() ? it->second : label;
        };
        const auto row = [&](const std::string& label) -> std::optional<db::RaceEvent> {
            for (const std::string& l : db::race_labels(label, region))
                if (std::optional<db::RaceEvent> e = rows.event(l)) return e;
            return std::nullopt;
        };
        const auto add = [&](Category& cat, QuickEvent q) {
            if (const std::optional<db::RaceEvent> e = row(q.race)) {
                q.course = e->course, q.laps = e->laps, q.grid = e->grid;
                if (q.course_name.empty() || !can_show(q.course_name)) q.course_name = course_name(e->course);
            }
            if (!can_show(q.name)) q.name = cat.title + " " + std::to_string(cat.events.size() + 1) + ": " + q.course_name;
            if (q.course.empty() || !app.vfs()->exists("crs/" + q.course)) return; // (an event without a course of the disc's)
            cat.events.push_back(events_.size());
            events_.push_back(std::move(q));
        };
        // Gran Turismo mode's event lists, each race of an event.
        for (const menu::SaveEditor::EventList& l : editor.events()) {
            Category cat{can_show(l.title) ? l.title : "Events " + std::to_string(categories_.size() + 1), "Gran Turismo mode", {}};
            for (const menu::SaveEditor::Event& e : l.events)
                for (size_t r = 0; r < e.races.size(); ++r) {
                    QuickEvent q;
                    q.kind = Kind::Event, q.race = q.id = e.races[r].label, q.course_name = e.races[r].name;
                    q.name = e.races.size() > 1 ? e.name + " " + std::to_string(r + 1) + ": " + e.races[r].name : e.name;
                    add(cat, std::move(q));
                }
            if (!cat.events.empty()) categories_.push_back(std::move(cat));
        }
        // The license tests.
        for (const menu::SaveEditor::License& l : editor.licenses()) {
            std::string license = l.name;
            if (!can_show(license)) { // ("l0b" .. : the license's letters)
                license = l.category.size() > 2 ? l.category.substr(2) : l.category;
                for (char& ch : license) ch = char(std::toupper(static_cast<unsigned char>(ch)));
                license += " License";
            }
            Category cat{license, "License tests", {}};
            for (const menu::SaveEditor::LicenseTest& t : l.tests) {
                QuickEvent q;
                q.kind = Kind::License, q.race = t.label, q.id = "license:" + t.label, q.name = t.name;
                add(cat, std::move(q));
            }
            if (!cat.events.empty()) categories_.push_back(std::move(cat));
        }
        // The missions.
        {
            Category cat{"Missions", "Missions", {}};
            for (const menu::SaveEditor::Mission& m : editor.missions()) {
                QuickEvent q;
                q.kind = Kind::Mission, q.race = m.label, q.id = "mission:" + m.label, q.name = m.name;
                add(cat, std::move(q));
            }
            if (!cat.events.empty()) categories_.push_back(std::move(cat));
        }
        // Arcade's single race: every course of the disc's lists that has a course file.
        {
            Category cat{"Single Race", "Arcade", {}};
            std::set<std::string> seen;
            for (const menu::SaveEditor::Course& c : editor.courses()) {
                if (!seen.insert(c.label).second || c.photo || !app.vfs()->exists("crs/" + c.label)) continue;
                QuickEvent q;
                q.kind = Kind::Arcade, q.id = "arcade:" + c.label, q.course = c.label, q.name = q.course_name = course_name(c.label);
                cat.events.push_back(events_.size());
                events_.push_back(std::move(q));
            }
            // The mods' courses (db::SpecDb::mod_courses) after the disc's.
            for (const db::SpecDb::ModCourse& m : app.db()->mod_courses()) {
                if (!m.id || !seen.insert(m.label).second || !app.vfs()->exists("crs/" + m.label)) continue;
                QuickEvent q;
                q.kind = Kind::Arcade, q.id = "arcade:" + m.label, q.course = m.label;
                q.name = q.course_name = can_show(m.name) ? m.name : m.label;
                cat.events.push_back(events_.size());
                events_.push_back(std::move(q));
            }
            if (!cat.events.empty()) categories_.push_back(std::move(cat));
        }
        LOG_INFO("Quick race: %zu events in %zu lists", events_.size(), categories_.size());
    }

    // ---- Pages ---------------------------------------------------------------------------------------------------------
    std::string title(const Page& p) const {
        if (p.kind == Page::List) return categories_[p.category].group + ": " + categories_[p.category].title;
        if (p.kind == Page::Setup && event_ >= 0) return events_[size_t(event_)].name;
        if (p.kind == Page::Custom) return custom_.name.empty() ? std::string("Custom race") : "Custom race: " + custom_.name;
        if (p.kind == Page::Courses) return "Custom race: the course";
        if (p.kind == Page::Tires) return "Custom race: the tires";
        return "Choose an event";
    }
    const QuickEvent* shown_event(const Page& p) const {
        if (p.kind == Page::Setup) return event_ >= 0 ? &events_[size_t(event_)] : nullptr;
        if (p.kind == Page::List) {
            const std::vector<size_t>& list = categories_[p.category].events;
            if (p.rows.selected >= 0 && p.rows.selected < int(list.size())) return &events_[list[size_t(p.rows.selected)]];
        }
        return nullptr;
    }

    void build(Page& p) {
        PageRows& r = p.rows;
        r.rows.clear();
        if (p.kind == Page::Top) {
            if (!prologue_) r.heading("Custom race");
            if (!prologue_) r.action("Custom race", custom_.name.empty() ? course_name(custom_.course) : custom_.name, "set it up", [this] {
                go_ = [this] { open_custom(); };
            });
            for (size_t i = 0; i < saved_.size() && !prologue_; ++i) {
                PageRow& row = r.action(saved_[i].name, course_name(saved_[i].course), "set it up", [this, i] {
                    go_ = [this, i] { custom_ = saved_[i], open_custom(); };
                });
                row.other = [this, i] { go_ = [this, i] { remove_saved(i); }; }, row.other_hint = "delete it";
            }
            if (event_ >= 0) r.action("Last event", events_[size_t(event_)].name, "set it up", [this] { go_ = [this] { open_setup(); }; });
            std::string group = prologue_ ? std::string() : std::string("Custom race");
            for (size_t i = 0; i < categories_.size(); ++i) {
                if (categories_[i].group != group) r.heading(group = categories_[i].group);
                r.action(categories_[i].title, std::to_string(categories_[i].events.size()), "list its events", [this, i] {
                    go_ = [this, i] {
                        Page n{Page::List, i, {}};
                        const std::vector<size_t>& list = categories_[i].events;
                        for (size_t k = 0; k < list.size(); ++k)
                            if (int(list[k]) == event_) n.rows.selected = int(k), n.rows.scroll.first = std::max(0, int(k) - 8);
                        pages_.push_back(std::move(n));
                    };
                });
            }
            return;
        }
        if (p.kind == Page::List) {
            for (size_t k : categories_[p.category].events) {
                const QuickEvent& e = events_[k];
                r.action(e.name, e.kind == Kind::Arcade || e.name.find(e.course_name) != std::string::npos ? std::string() : e.course_name, "set it up", [this, k] {
                    go_ = [this, k] { event_ = int(k), open_setup(); };
                });
            }
            return;
        }
        if (p.kind == Page::Courses) {
            for (const std::string& c : course_list_)
                r.action(course_name(c), "", "race here", [this, c] {
                    go_ = [this, c] {
                        custom_.course = c;
                        fit_field(), keep_custom(), pages_.pop_back();
                    };
                });
            return;
        }
        if (p.kind == Page::Custom) return; // (a page of its own: render_custom)
        if (p.kind == Page::Tires) {
            std::vector<std::pair<std::string, std::string>> kinds;
            for (const auto& [k, n] : kTireKinds) kinds.push_back({std::to_string(k), n});
            r.pick("Your tires", kinds, std::to_string(custom_.tire), [this](const std::string& v) { custom_.tire = std::atoi(v.c_str()), keep_custom(); });
            r.choice("Opponents' tires", {"The same as yours", "Each its own kind"}, custom_.own_tires ? 1 : 0, [this](size_t i) { custom_.own_tires = i == 1, keep_custom(); });
            const std::vector<std::string> rates(std::begin(race::Consumption::labels), std::end(race::Consumption::labels));
            r.choice("Tire wear", rates, size_t(race::Consumption::index(custom_.consumption.tires)),
                     [this](size_t i) { custom_.consumption.tires = race::Consumption::rates[i], keep_custom(); });
            r.choice("Fuel consumption", rates, size_t(race::Consumption::index(custom_.consumption.fuel)),
                     [this](size_t i) { custom_.consumption.fuel = race::Consumption::rates[i], keep_custom(); });
            return;
        }
        // The setup.
        if (event_ < 0) return;
        const QuickEvent& e = events_[size_t(event_)];
        r.info("Course", e.course_name);
        r.action("Car", cars_->name(car_.label), "choose another", [this] {
            go_ = [this] {
                CarPickerOptions o;
                o.title = "QUICK RACE: YOUR CAR", o.now = car_;
                if (prologue_) o.allowed = [this](const CarCatalog::Car& c) { return prologue_races_.count(c.label) > 0; }; // (its arcade's cars)
                with_classes(o);
                app_.push(make_car_picker(app_, cars_, o, [this](const PickedCar& c) { car_ = c, keep(); }));
            };
        });
        {
            const std::vector<CarCatalog::Paint>& paints = cars_->paints(car_.label);
            std::vector<std::string> names;
            for (const CarCatalog::Paint& c : paints) names.push_back(c.name);
            r.choice("Color", names, size_t(std::clamp(car_.paint, 0, int(names.size()) - 1)), [this](size_t i) { car_.paint = int(i), keep(); });
        }
        r.choice("Transmission", {"Automatic", "Manual"}, manual_ ? 1 : 0, [this](size_t i) { manual_ = i == 1, keep(); });
        if (e.kind == Kind::Arcade && prologue_) {
            r.choice("Difficulty", {"1", "2", "3"}, size_t(std::clamp(level_, 0, 2)), [this](size_t i) { level_ = int(i), keep(); });
            std::vector<std::string> laps{"The race's"};
            for (int n = 1; n <= 99; ++n) laps.push_back(std::to_string(n));
            r.choice("Laps", laps, size_t(laps_), [this](size_t i) { laps_ = int(i), keep(); });
        } else if (e.kind == Kind::Arcade) {
            // The difficulty as Arcade's slider has it: -1 .. 1 for a car with races of its own on this kind of course, else -10 .. 10.
            const int lo = arcade_has_races() ? -1 : -10, hi = -lo;
            std::vector<std::string> names;
            for (int v = lo; v <= hi; ++v) names.push_back(v > 0 ? "+" + std::to_string(v) : std::to_string(v));
            r.choice("Difficulty", names, size_t(std::clamp(level_, lo, hi) - lo), [this, lo](size_t i) { level_ = int(i) + lo, keep(); });
            std::vector<std::string> laps{"Your option's"};
            for (int n = 1; n <= 99; ++n) laps.push_back(std::to_string(n));
            r.choice("Laps", laps, size_t(laps_), [this](size_t i) { laps_ = int(i), keep(); });
        } else if (e.kind == Kind::License) {
            r.choice("Run", {"The test", "A free run on its course"}, free_run_ ? 1 : 0, [this](size_t i) { free_run_ = i == 1, keep(); });
        } else {
            if (e.laps > 0) r.info("Laps", std::to_string(e.laps));
            if (e.grid > 1)
                r.choice("Opponents", {"The event's " + std::to_string(e.grid - 1), "None"}, alone_ ? 1 : 0, [this](size_t i) { alone_ = i == 1, keep(); });
        }
        r.action("Start", "", "start the race", [this] { go_ = [this] { start(app_); }; });
    }

    // ---- The custom race ------------------------------------------------------------------------------------------------
    void open_custom() {
        if (course_list_.empty())
            for (const QuickEvent& e : events_)
                if (e.kind == Kind::Arcade) course_list_.push_back(e.course);
        if (custom_.course.empty() && !course_list_.empty()) custom_.course = course_list_.front();
        if (!cars_->find(custom_.car.label)) custom_.car = car_;
        fit_field();
        if (!custom_.chosen && custom_.opponents.empty() && field_size(custom_.course) > 1) fill_like_arcade(std::min(5, field_size(custom_.course) - 1));
        custom_.chosen = true;
        pages_.push_back({Page::Custom});
        keep_custom();
    }
    std::string course_name(const std::string& label) const {
        for (const QuickEvent& e : events_)
            if (e.kind == Kind::Arcade && e.course == label) return e.course_name;
        return label;
    }
    // The custom race's most cars, the player's included: kBigField on a course whose own field is a full one (6 or more:
    // the circuits), else the course's own (MCourseData.GetMaxCarNum: two on the dirt, snow and one-on-one courses, one on a
    // course that races alone).
    static constexpr int kBigField = 32;
    int field_size(const std::string& course) {
        const int own = course_field(course);
        return own >= 6 ? kBigField : own;
    }
    // A course drawn at night (its Env0's night flag: Special Stage Route 5, Hong Kong, Las Vegas, Seattle's dusk): it keeps its own
    // light (the time of day is for the daytime courses).
    bool course_night(const std::string& course) {
        if (course.empty()) return false;
        if (const auto it = nights_.find(course); it != nights_.end()) return it->second;
        bool night = false;
        try {
            if (const std::optional<Bytes> f = app_.vfs()->read("crs/" + course); f && course::CourseFile::looks_like_course(*f)) {
                const ByteSpan env = course::CourseFile::parse(*f).section(*f, course::kSlotEnv);
                night = env.size() >= 0x14 && (u32(env[0x10]) | u32(env[0x11]) << 8 | u32(env[0x12]) << 16 | u32(env[0x13]) << 24) & 0x8000;
            }
        } catch (const std::exception& e) {
            LOG_WARN("Quick race: the course's light: %s", e.what());
        }
        return nights_[course] = night;
    }
    // The course's most cars (MCourseData.GetMaxCarNum: COURSE +0x11), the player's included.
    int course_field(const std::string& course) {
        if (course.empty()) return 1;
        if (const auto it = fields_.find(course); it != fields_.end()) return it->second;
        int n = 1;
        try {
            if (!probe_) probe_ = new_menus(app_);
            script::Vm& vm = probe_->vm();
            n = std::max(1, int(call(vm, "main::menu::MCourseData::GetMaxCarNum", {Value::string(course)}).as_float()));
        } catch (const std::exception& e) {
            LOG_WARN("Quick race: the course's field: %s", e.what());
        }
        return fields_[course] = n;
    }
    void fit_field() {
        const int most = field_size(custom_.course) - 1;
        if (int(custom_.opponents.size()) > most) custom_.opponents.resize(size_t(std::max(0, most)));
        if (custom_.place > int(custom_.opponents.size())) custom_.place = -1;
    }
    // `count` opponents as Arcade draws them for the player's car on the course at Arcade's level (GameRoot.set_enemy_cars in
    // Arcade's own script: MCarData.PickUpEnemyCars around the car's evaluation; a field past Arcade's five draws them all, the
    // window of evaluations widened to hold them); places past what it drew keep their cars.
    void fill_like_arcade(int count, bool any = true) {
        if (any) custom_.opponent_cars = 0, any_lineup_.clear(); // (Arcade's draw is a lineup of its own)
        try {
            if (!probe_) probe_ = new_menus(app_);
            menu::Runtime& rt = *probe_;
            if (!probe_arcade_) rt.start_project("arcade"), probe_arcade_ = true;
            script::Vm& vm = rt.vm();
            const auto set = [&](const char* module, const char* name, const Value& v) {
                if (std::shared_ptr<script::Reference> m = vm.member(vm.lookup(module), name)) m->set(vm, v);
            };
            menu::RaceRequest& q = rt.game().race;
            set("ArcadeProject::CourseRoot", "current_crs", Value::string(custom_.course));
            set("ArcadeProject::CarRoot", "current_car", Value::string(custom_.car.label));
            set("ArcadeProject::CarRoot", arcade_paint_name(vm), Value::integer(custom_.car.paint));
            set("ArcadeProject::GameRoot", "current_game", Value::string("SingleRace"));
            q.course = custom_.course, q.car = custom_.car.label, q.paint = custom_.car.paint, q.enemy_level = std::clamp(fill_level_, -10, 10);
            q.difficulty = "NORMAL", q.overwrite_enemy_num = 0, q.max_entry = count + 1, q.entries.clear(), q.entry_paints.clear();
            q.enemy_field = count > 5 ? count : 0; // (Arcade's draw takes five; a larger field draws them all)
            call(vm, "ArcadeProject::GameRoot::set_enemy_cars", {Value::string(custom_.course)});
            q.enemy_field = 0;
            std::vector<PickedCar> drawn;
            for (int i = 1; i <= q.overwrite_enemy_num && i < int(q.entries.size()); ++i)
                if (!q.entries[size_t(i)].empty()) drawn.push_back({q.entries[size_t(i)], i < int(q.entry_paints.size()) ? q.entry_paints[size_t(i)] : 0});
            if (drawn.empty()) {
                error_ = "Arcade draws no opponents for this car: choose them one by one.";
                return;
            }
            std::vector<PickedCar> out = drawn;
            for (size_t k = out.size(); k < size_t(count) && k < custom_.opponents.size(); ++k) out.push_back(custom_.opponents[k]);
            while (int(out.size()) < count) out.push_back(drawn[out.size() % drawn.size()]);
            custom_.opponents = out;
        } catch (const std::exception& e) {
            error_ = std::string("Arcade's draw failed: ") + e.what();
            LOG_WARN("Quick race: %s", error_.c_str());
        }
    }
    // ---- The custom race's page ----------------------------------------------------------------------------------------
    // The course, the race's rows and the car under the cursor at the left; the field's rows and the lineup in its start order
    // (each car's picture, name and color, and its driver's skill) at the right; Save, Delete and Start along the bottom. The
    // pad's Up and Down go through every row in that order, Left and Right change the row's value (on the buttons: the next
    // button), Cross presses it.
    enum class CRow { Course, Laps, Gearbox, CatchUp, Order, Vehicles, TimeOfDay, TimeSpeed, Qualifying, Tires, Opponents, Place, SkillAll, Fill, Grid, Save, Delete, Start };
    struct CRowAt {
        CRow kind;
        int grid; // Grid: the lineup's row
        gt3r::UiRect r;
    };
    static constexpr float kLeftX = 8, kLeftW = 232, kLeftY = 88, kRowH = 17, kRightX = 248, kRightR = 632, kTopY = 26;
    static constexpr float kButtonY = 316, kButtonH = 22, kLineH = 26, kGridBottom = kButtonY - 4;
    enum PointerList { kListRow, kListBack, kListForward, kListLineup };

    std::vector<CRow> left_rows() const { return {CRow::Course, CRow::Laps, CRow::Gearbox, CRow::CatchUp, CRow::Order, CRow::Vehicles, CRow::TimeOfDay, CRow::TimeSpeed, CRow::Qualifying, CRow::Tires}; }
    std::vector<CRow> right_rows() {
        if (field_size(custom_.course) <= 1) return {CRow::Opponents};
        return {CRow::Opponents, CRow::Place, CRow::SkillAll, CRow::Fill};
    }
    int saved_index() const {
        for (size_t i = 0; i < saved_.size() && !custom_.name.empty(); ++i)
            if (saved_[i].name == custom_.name) return int(i);
        return -1;
    }
    // The lineup in its start order: -1 the player, else the opponent's index. Fastest and Slowest first show the order the
    // race will have; Random is drawn at the start (shown as listed).
    std::vector<int> lineup() {
        const int n = int(custom_.opponents.size());
        std::vector<int> ranked;
        if (custom_.order == GridOrder::Fastest || custom_.order == GridOrder::Slowest) {
            std::string key = kGridOrderKeys[int(custom_.order)];
            for (int k = 0; k < n; ++k) key += "/" + custom_.opponents[size_t(k)].label + ":" + std::to_string(custom_.skill(size_t(k)));
            if (key != rank_key_) rank_key_ = key, rank_ = ranked_opponents(n, false);
            ranked = rank_;
        }
        const std::vector<int> slots = custom_.grid_slots(ranked);
        std::vector<int> out(slots.size(), -1);
        for (size_t i = 0; i < slots.size(); ++i) out[size_t(slots[i])] = int(i) - 1;
        return out;
    }
    float lineup_top() { return kTopY + float(right_rows().size()) * kRowH + 4; }
    std::vector<CRowAt> custom_rows() {
        std::vector<CRowAt> rows;
        float y = kLeftY;
        for (CRow k : left_rows()) rows.push_back({k, -1, {kLeftX, y, kLeftW, kRowH}}), y += kRowH;
        y = kTopY;
        for (CRow k : right_rows()) rows.push_back({k, -1, {kRightX, y, kRightR - kRightX, kRowH}}), y += kRowH;
        y = lineup_top() - lineup_scroll_;
        for (int r = 0; r < int(lineup_.size()) && field_size(custom_.course) > 1; ++r) rows.push_back({CRow::Grid, r, {kRightX, y, kRightR - kRightX, kLineH}}), y += kLineH;
        rows.push_back({CRow::Save, -1, {kLeftX, kButtonY, 112, kButtonH}});
        if (saved_index() >= 0) rows.push_back({CRow::Delete, -1, {kLeftX + 118, kButtonY, 114, kButtonH}});
        rows.push_back({CRow::Start, -1, {kRightR - 200, kButtonY, 200, kButtonH}});
        return rows;
    }
    float lineup_content() const { return float(lineup_.size()) * kLineH; }
    void clamp_lineup_scroll() {
        const float room = kGridBottom - lineup_top();
        lineup_scroll_ = std::clamp(lineup_scroll_, 0.0f, std::max(0.0f, lineup_content() - room));
    }
    // The lineup scrolled so that the selected row shows.
    void follow(const std::vector<CRowAt>& rows) {
        if (custom_sel_ < 0 || custom_sel_ >= int(rows.size()) || rows[size_t(custom_sel_)].kind != CRow::Grid) return;
        const float top = lineup_top(), at = float(rows[size_t(custom_sel_)].grid) * kLineH;
        if (at < lineup_scroll_) lineup_scroll_ = at;
        if (at + kLineH > lineup_scroll_ + (kGridBottom - top)) lineup_scroll_ = at + kLineH - (kGridBottom - top);
        clamp_lineup_scroll();
    }
    std::string place_name(int k) const { // k 1 ..
        const int t = k % 100 >= 11 && k % 100 <= 13 ? 0 : k % 10;
        return k == 1 ? std::string("1st (pole)") : std::to_string(k) + (t == 1 ? "st" : t == 2 ? "nd" : t == 3 ? "rd" : "th");
    }
    bool skills_same() const {
        for (size_t k = 1; k < custom_.opponents.size(); ++k)
            if (custom_.skill(k) != custom_.skill(0)) return false;
        return true;
    }
    std::string custom_value(CRow k) {
        const int cars = int(custom_.opponents.size()) + 1;
        switch (k) {
        case CRow::Course: return course_name(custom_.course);
        case CRow::Laps: return std::to_string(custom_.laps);
        case CRow::Gearbox: return manual_ ? "Manual" : "Automatic";
        case CRow::Order: return kGridOrderNames[int(custom_.order)];
        case CRow::CatchUp: return kCatchUpNames[std::clamp(custom_.catch_up, 0, 2)];
        case CRow::Vehicles: return kOpponentCarNames[std::clamp(custom_.opponent_cars, 0, 2)];
        case CRow::TimeOfDay:
            if (course_night(custom_.course)) return "The course's own";
            return custom_.tod == 0 && custom_.tod_speed > 0 ? std::string("Midday") : race::time_name(custom_.tod);
        case CRow::TimeSpeed: return course_night(custom_.course) ? std::string("Off") : race::speed_name(custom_.tod_speed);
        case CRow::Tires: {
            std::string v = tire_name(custom_.tire);
            if (custom_.consumption.tires != -1) v += std::string(", wear ") + race::Consumption::labels[race::Consumption::index(custom_.consumption.tires)];
            if (custom_.consumption.fuel != -1) v += std::string(", fuel ") + race::Consumption::labels[race::Consumption::index(custom_.consumption.fuel)];
            return v;
        }
        case CRow::Qualifying: return field_size(custom_.course) <= 1 ? std::string("Off (one car)") : custom_.qualifying ? "On" : "Off";
        case CRow::Opponents: return field_size(custom_.course) <= 1 ? std::string("None on this course") : std::to_string(custom_.opponents.size());
        case CRow::Place:
            if (custom_.qualifying) return "By qualifying";
            if (custom_.place == -2) return "Random";
            return place_name((custom_.place < 0 ? cars - 1 : std::min(custom_.place, cars - 1)) + 1) + " of " + std::to_string(cars);
        case CRow::SkillAll: return custom_.opponents.empty() ? std::string("-") : skills_same() ? std::string(kSkills[custom_.skill(0)].name) : std::string("Mixed");
        case CRow::Fill: return fill_level_ > 0 ? "+" + std::to_string(fill_level_) : std::to_string(fill_level_);
        default: return {};
        }
    }
    static const char* custom_label(CRow k) {
        switch (k) {
        case CRow::Laps: return "Laps";
        case CRow::Gearbox: return "Transmission";
        case CRow::Order: return "Grid order";
        case CRow::CatchUp: return "Catch-up";
        case CRow::Vehicles: return "Opponents' cars";
        case CRow::Qualifying: return "Qualifying";
        case CRow::Tires: return "Tires";
        case CRow::TimeOfDay: return "Time of day";
        case CRow::TimeSpeed: return "Time speed";
        case CRow::Opponents: return "Opponents";
        case CRow::Place: return "Your place";
        case CRow::SkillAll: return "Skill for all";
        case CRow::Fill: return "Fill like Arcade";
        default: return "";
        }
    }
    std::string custom_hint(const CRowAt& r) {
        switch (r.kind) {
        case CRow::Course: return "{Left/Right}: change  {Cross}: the list";
        case CRow::Fill: return "{Left/Right}: level  {Cross}: draw the opponents";
        case CRow::Grid: return lineup_[size_t(r.grid)] < 0 ? "{Cross}: your car" : "{Left/Right}: skill  {Cross}: its car";
        case CRow::Save: return "{Cross}: keep it under a name";
        case CRow::Delete: return delete_armed_ ? "{Cross}: delete it" : "{Cross}: delete this saved race";
        case CRow::Tires: return "{Cross}: the tires, tire wear and fuel consumption";
        case CRow::TimeOfDay: return course_night(custom_.course) ? "This course has its own night" : "{Left/Right}: change  (the race's light and the cars' lamps)";
        case CRow::TimeSpeed: return "{Left/Right}: change  (the clock against the race's: x60 an hour a minute)";
        case CRow::Qualifying: return "{Left/Right}: change  (choose Qualifying on the pre-race page; Exit returns to that page)";
        case CRow::Start: return custom_.order == GridOrder::Random ? "{Cross}: start (the grid drawn now)" : "{Cross}: start the race";
        default: return "{Left/Right}: change";
        }
    }

    void custom_change(const std::vector<CRowAt>& rows, int at, int d) {
        const CRowAt& r = rows[size_t(at)];
        const int cars = int(custom_.opponents.size()) + 1, most = field_size(custom_.course) - 1;
        const int step = d > 0 ? 1 : -1;
        switch (r.kind) {
        case CRow::Course: {
            if (course_list_.empty()) return;
            int i = 0;
            for (size_t c = 0; c < course_list_.size(); ++c)
                if (course_list_[c] == custom_.course) i = int(c);
            i = (i + step + int(course_list_.size())) % int(course_list_.size());
            custom_.course = course_list_[size_t(i)];
            fit_field();
            if (custom_.opponents.empty() && field_size(custom_.course) > 1) fill_like_arcade(std::min(5, field_size(custom_.course) - 1));
            break;
        }
        case CRow::Laps: custom_.laps = std::clamp(custom_.laps + d, 1, kMaxLaps); break;
        case CRow::Gearbox: manual_ = !manual_, keep(); break;
        case CRow::Order: custom_.order = GridOrder((int(custom_.order) + step + 4) % 4); break;
        case CRow::CatchUp: custom_.catch_up = (custom_.catch_up + step + 3) % 3; break;
        case CRow::Vehicles: set_opponent_cars((custom_.opponent_cars + step + 3) % 3); break;
        case CRow::Qualifying: custom_.qualifying = !custom_.qualifying; break;
        case CRow::Tires: return custom_press(rows, at);
        case CRow::TimeOfDay: custom_.tod = (custom_.tod + step + race::kTimeCount) % race::kTimeCount; break;
        case CRow::TimeSpeed: custom_.tod_speed = (custom_.tod_speed + step + race::kSpeedCount) % race::kSpeedCount; break;
        case CRow::Opponents: {
            if (most <= 0) return;
            const int n = std::clamp(int(custom_.opponents.size()) + d, 0, most);
            if (n < int(custom_.opponents.size())) custom_.opponents.resize(size_t(n));
            else if (n > int(custom_.opponents.size())) {
                fill_like_arcade(n, false);
                apply_opponent_cars();
            }
            fit_field();
            break;
        }
        case CRow::Place: {
            if (custom_.qualifying) return;
            const int mine = custom_.place == -2 ? cars : custom_.place < 0 ? cars - 1 : std::min(custom_.place, cars - 1);
            const int now = std::clamp(mine + d, 0, cars);
            custom_.place = now == cars ? -2 : now == cars - 1 ? -1 : now;
            break;
        }
        case CRow::SkillAll: {
            const int s = std::clamp(custom_.skill(0) + step, 0, kSkillCount - 1);
            for (size_t k = 0; k < custom_.opponents.size(); ++k) custom_.set_skill(k, skills_same() ? s : custom_.skill(0));
            if (!skills_same()) return;
            break;
        }
        case CRow::Fill: fill_level_ = std::clamp(fill_level_ + step, -10, 10), keep(); return;
        case CRow::Grid: {
            const int k = lineup_[size_t(r.grid)];
            if (k < 0) return;
            custom_.set_skill(size_t(k), custom_.skill(size_t(k)) + step);
            break;
        }
        case CRow::Save:
        case CRow::Delete:
        case CRow::Start: { // (the next button that way)
            for (int i = at + step; i >= 0 && i < int(rows.size()); i += step)
                if (rows[size_t(i)].kind == CRow::Save || rows[size_t(i)].kind == CRow::Delete || rows[size_t(i)].kind == CRow::Start) {
                    custom_sel_ = i, delete_armed_ = false;
                    break;
                }
            return;
        }
        }
        keep_custom();
    }
    void custom_press(const std::vector<CRowAt>& rows, int at) {
        const CRowAt& r = rows[size_t(at)];
        switch (r.kind) {
        case CRow::Course:
            go_ = [this] {
                Page n{Page::Courses, 0, {}};
                for (size_t i = 0; i < course_list_.size(); ++i)
                    if (course_list_[i] == custom_.course) n.rows.selected = int(i), n.rows.scroll.first = std::max(0, int(i) - 8);
                pages_.push_back(std::move(n));
            };
            return;
        case CRow::Fill: fill_like_arcade(int(custom_.opponents.size())), keep_custom(); return;
        case CRow::Grid: {
            const int k = lineup_[size_t(r.grid)];
            go_ = [this, k] { pick(k); };
            return;
        }
        case CRow::Save: go_ = [this] { ask_name(); }; return;
        case CRow::Tires: go_ = [this] { pages_.push_back({Page::Tires}); }; return;
        case CRow::Delete:
            if (!delete_armed_) {
                delete_armed_ = true;
                return;
            }
            delete_armed_ = false;
            if (const int i = saved_index(); i >= 0) remove_saved(size_t(i));
            return;
        case CRow::Start: go_ = [this] { start_custom(app_); }; return;
        default: custom_change(rows, at, 1); return;
        }
    }

    void update_custom(App& app) {
        lineup_ = lineup();
        clamp_lineup_scroll();
        std::vector<CRowAt> rows = custom_rows();
        const int n = int(rows.size());
        custom_sel_ = std::clamp(custom_sel_, 0, n - 1);
        const MenuInput& m = app.menu();
        if (const int v = m.vertical()) {
            custom_sel_ = (custom_sel_ + v + n) % n;
            delete_armed_ = false;
            follow(rows);
            return;
        }
        int h = m.horizontal();
        if (m.pressed(PadButton::L1)) h = -10;
        if (m.pressed(PadButton::R1)) h = 10;
        if (h) return custom_change(rows, custom_sel_, h);
        if (m.pressed(PadButton::Cross)) return custom_press(rows, custom_sel_);
        // The mouse: a row under it is selected, a click presses it (on an arrow: steps its value); the wheel or a drag
        // scrolls the lineup.
        if (const float turns = pointer_.wheel(app, kListLineup); turns != 0) lineup_scroll_ -= turns * kLineH, clamp_lineup_scroll();
        for (const RowPointer::Hit& hit : pointer_.read(app)) {
            if (hit.row < 0 || hit.row >= n) continue;
            if (hit.list == kListRow) {
                if (custom_sel_ != hit.row) delete_armed_ = false;
                custom_sel_ = hit.row;
                if (hit.click) return custom_press(rows, hit.row);
            } else if (hit.click && (hit.list == kListBack || hit.list == kListForward)) {
                custom_sel_ = hit.row;
                return custom_change(rows, hit.row, hit.list == kListBack ? -1 : 1);
            }
        }
    }

    // A value between two arrow buttons: the arrows the mouse clicks.
    void value_arrows(Ui& ui, const gt3r::UiRect& b, const std::string& value, bool focused, int row, bool arrows = true) {
        const float aw = 16, ty = b.y + (b.h - Ui::kChar) / 2;
        if (!arrows) {
            ui.text(b.x + aw + 6, ty, Ui::clip(value, b.w - aw - 8), focused ? colors::kText : colors::kText);
            return;
        }
        const gt3r::UiRect back{b.x, b.y, aw, b.h}, fwd{b.right() - aw, b.y, aw, b.h};
        for (const gt3r::UiRect& a : {back, fwd}) {
            ui.fill_round(a.x, a.y, a.w, a.h, 3, colors::kPanel);
            ui.frame_round(a.x, a.y, a.w, a.h, 3, 1, focused ? colors::kAccent : colors::kHighlight);
        }
        ui.text_center_in(back.x, back.w, ty, "<", focused ? colors::kAccent : colors::kText);
        ui.text_center_in(fwd.x, fwd.w, ty, ">", focused ? colors::kAccent : colors::kText);
        ui.text(back.right() + 6, ty, Ui::clip(value, b.w - 2 * aw - 12), colors::kText);
        pointer_.place(kListBack, row, back);
        pointer_.place(kListForward, row, fwd);
    }

    void render_custom(App& app, Ui& ui) {
        Page& p = pages_.back();
        lineup_ = lineup();
        clamp_lineup_scroll();
        const std::vector<CRowAt> rows = custom_rows();
        custom_sel_ = std::clamp(custom_sel_, 0, int(rows.size()) - 1);
        page_header(app, ui, "QUICK RACE", title(p));
        pointer_.begin();
        // The course: its map and its name's logo.
        const float artH = kLeftY - kTopY - 4;
        ui.fill_round(kLeftX, kTopY, kLeftW, artH, 6, colors::kPanel);
        const std::string base = custom_.course.rfind("r_", 0) == 0 ? custom_.course.substr(2) : custom_.course;
        pictures_.draw(app, "crs_map", base, SDL_FRect{kLeftX + 4, kTopY + 3, artH - 6, artH - 6});
        const SDL_FRect logo{kLeftX + artH + 4, kTopY + 6, kLeftW - artH - 12, artH - 22};
        if (!pictures_.draw(app, "crs_logo", custom_.course, logo)) pictures_.draw(app, "crs_logo", base, logo);
        const int field = field_size(custom_.course);
        ui.text(logo.x, kTopY + artH - 13, Ui::clip(field <= 1 ? std::string("One car on this course") : "Up to " + std::to_string(field) + " cars", logo.w), colors::kDim);
        // The rows.
        const float top = lineup_top();
        for (size_t i = 0; i < rows.size(); ++i) {
            const CRowAt& r = rows[i];
            const gt3r::UiRect& b = r.r;
            const bool f = int(i) == custom_sel_;
            if (r.kind == CRow::Grid) {
                if (b.y < top - 0.5f || b.bottom() > kGridBottom + 0.5f) continue; // (scrolled out of the column)
                render_line(app, ui, r, f, int(i));
                continue;
            }
            if (r.kind == CRow::Save || r.kind == CRow::Delete || r.kind == CRow::Start) {
                const std::string label = r.kind == CRow::Save ? "Save race" : r.kind == CRow::Start ? "Start race" : delete_armed_ ? "Press again" : "Delete race";
                ui.button(b, label, f, false, r.kind == CRow::Start);
                pointer_.place(kListRow, int(i), b);
                continue;
            }
            if (f) ui.fill_round(b.x, b.y, b.w, b.h - 1, 4, colors::kHighlight);
            pointer_.place(kListRow, int(i), {b.x, b.y, b.w, b.h - 1});
            const std::string label = custom_label(r.kind);
            if (!label.empty()) ui.text(b.x + 6, b.y + (b.h - 1 - Ui::kChar) / 2, label, f ? colors::kAccent : colors::kText);
            const float vx = label.empty() ? b.x + 2 : b.x + (r.r.x >= kRightX ? 130 : 92);
            const bool steps = !(r.kind == CRow::Opponents && field <= 1) && r.kind != CRow::Tires &&
                               !(r.kind == CRow::Place && custom_.qualifying);
            value_arrows(ui, {vx, b.y + 1, b.right() - vx - 2, b.h - 3}, custom_value(r.kind), f, int(i), steps);
        }
        if (const float content = lineup_content(); content > kGridBottom - top)
            ui.scrollbar(gt3r::UiRect{kRightX, top, kRightR - kRightX + 6, kGridBottom - top}, content, lineup_scroll_);
        pointer_.rows(kListLineup, 0, 1, kRightX, top, kRightR - kRightX, kGridBottom - top);
        // The car under the cursor (an opponent's, else the player's).
        const CRowAt& at = rows[size_t(custom_sel_)];
        const int who = at.kind == CRow::Grid ? lineup_[size_t(at.grid)] : -1;
        const PickedCar& shown = who >= 0 && who < int(custom_.opponents.size()) ? custom_.opponents[size_t(who)] : custom_.car;
        const float sy = kLeftY + float(left_rows().size()) * kRowH + 4;
        const SDL_FRect stage{kLeftX, sy, kLeftW, kGridBottom - sy};
        ui.fill_round(stage.x, stage.y, stage.w, stage.h, 6, colors::kPanel);
        // The car's picture on the right at the box's height (4:3), its name and color on the left.
        const float ph = std::max(0.0f, stage.h - 8), pw = std::min(ph * 4 / 3, stage.w / 2);
        const float tw = stage.w - 16 - (pw > 0 ? pw + 6 : 0);
        ui.text(stage.x + 8, stage.y + 6, Ui::clip((who >= 0 ? "" : "Your car: ") + cars_->name(shown.label), tw), colors::kText);
        paint_swatch(ui, stage.x + 8, stage.y + 17, shown);
        ui.text(stage.x + 20, stage.y + 17, Ui::clip(paint_name(shown) + (who >= 0 ? std::string(", ") + kSkills[custom_.skill(size_t(who))].name : std::string()), tw - 12), colors::kDim);
        if (!error_.empty()) {
            const std::vector<std::string> lines = Ui::wrap(error_, tw);
            const float top = std::max(stage.y + 30, stage.y + stage.h - 4 - float(lines.size()) * 11);
            for (size_t l = 0; l < lines.size() && top + float(l + 1) * 11 <= stage.y + stage.h; ++l) ui.text(stage.x + 8, top + float(l) * 11, lines[l], colors::kBad);
        }
        if (pw > 0) pictures_.draw(app, "car_pict", shown.label, SDL_FRect{stage.x + stage.w - 4 - pw, stage.y + 4, pw, ph}, 4.0f / 3.0f);
        ui.footer(custom_hint(at) + "  {Triangle}: back");
    }
    // A lineup row: its start place, the car's picture, its name and color, and its driver's skill.
    void render_line(App& app, Ui& ui, const CRowAt& r, bool f, int i) {
        const gt3r::UiRect& b = r.r;
        const int k = lineup_[size_t(r.grid)];
        const bool mine = k < 0;
        const PickedCar& c = mine ? custom_.car : custom_.opponents[size_t(k)];
        if (f) ui.fill_round(b.x, b.y, b.w, b.h - 1, 4, colors::kHighlight);
        else if (mine) ui.fill_round(b.x, b.y, b.w, b.h - 1, 4, colors::kPanel);
        pointer_.place(kListRow, i, {b.x, b.y, b.w, b.h - 1});
        const float ty = b.y + 3;
        ui.text_right(b.x + 18, b.y + (b.h - Ui::kChar) / 2, custom_.order == GridOrder::Random && !mine ? "?" : std::to_string(r.grid + 1), colors::kDim);
        pictures_.draw(app, "car_pict", c.label, SDL_FRect{b.x + 24, b.y + 1, (b.h - 3) * 4 / 3, b.h - 3}, 4.0f / 3.0f);
        const float nx = b.x + 24 + (b.h - 3) * 4 / 3 + 6, skill_w = 132;
        const float room = b.right() - skill_w - 8 - nx;
        ui.text(nx, ty, Ui::clip((mine ? "You: " : "") + cars_->name(c.label), room), mine ? colors::kAccent : f ? colors::kText : colors::kText);
        paint_swatch(ui, nx, ty + 11, c);
        ui.text(nx + 12, ty + 11, Ui::clip(paint_name(c), room - 12), colors::kDim);
        if (mine) {
            ui.text(b.right() - skill_w + 22, b.y + (b.h - Ui::kChar) / 2, "Your car", colors::kDim);
            return;
        }
        value_arrows(ui, {b.right() - skill_w, b.y + 4, skill_w - 4, b.h - 9}, kSkills[custom_.skill(size_t(k))].name, f, i);
    }
    // The car's color as a small square (the disc's pictures show each car in one color).
    void paint_swatch(Ui& ui, float x, float y, const PickedCar& c) {
        const std::vector<CarCatalog::Paint>& p = cars_->paints(c.label);
        const std::array<u8, 3>& rgb = p[size_t(std::clamp(c.paint, 0, int(p.size()) - 1))].rgb;
        ui.fill_round(x, y, 8, 8, 2, Color{rgb[0], rgb[1], rgb[2]});
        ui.frame_round(x, y, 8, 8, 2, 1, colors::kDim);
    }
    std::string paint_name(const PickedCar& c) {
        const std::vector<CarCatalog::Paint>& p = cars_->paints(c.label);
        return p[size_t(std::clamp(c.paint, 0, int(p.size()) - 1))].name;
    }
    void pick(int who) { // -1 the player's car
        CarPickerOptions o;
        o.title = who < 0 ? std::string("CUSTOM RACE: YOUR CAR") : "CUSTOM RACE: OPPONENT " + std::to_string(who + 1);
        o.now = who < 0 ? custom_.car : custom_.opponents[size_t(who)];
        with_classes(o);
        app_.push(make_car_picker(app_, cars_, o, [this, who](const PickedCar& c) {
            if (who < 0) {
                custom_.car = c;
                apply_opponent_cars(); // (the rule follows the player's car)
            } else if (who < int(custom_.opponents.size())) {
                custom_.opponents[size_t(who)] = c;
                if (!obeys_rule(c)) custom_.opponent_cars = 0, any_lineup_.clear(); // (a car the rule does not take: Any)
            }
            keep_custom();
        }));
    }
    void keep_custom() {
        custom_.write(app_.config(), kCustomSection);
        keep();
    }
    void read_saved() {
        saved_.clear();
        for (int n = 1; n < 1000; ++n) {
            const std::string section = kSavedSection + std::to_string(n);
            if (!app_.config().find(section)) break;
            CustomRace c;
            c.read(app_.config(), section);
            if (!c.name.empty()) saved_.push_back(std::move(c));
        }
    }
    void write_saved() {
        std::vector<gt3r::IniDocument::Section>& all = app_.config().sections();
        all.erase(std::remove_if(all.begin(), all.end(), [](const gt3r::IniDocument::Section& s) { return s.name.rfind(kSavedSection, 0) == 0; }), all.end());
        for (size_t i = 0; i < saved_.size(); ++i) saved_[i].write(app_.config(), kSavedSection + std::to_string(i + 1));
        app_.save_config();
    }
    void save_as(const std::string& name) {
        custom_.name = name;
        bool replaced = false;
        for (CustomRace& c : saved_)
            if (c.name == name) c = custom_, replaced = true; // (the same name replaces it)
        if (!replaced) saved_.push_back(custom_);
        write_saved(), keep_custom();
    }
    void remove_saved(size_t i) {
        if (i >= saved_.size()) return;
        if (custom_.name == saved_[i].name) custom_.name.clear(), keep_custom();
        saved_.erase(saved_.begin() + long(i));
        write_saved();
    }
    void ask_name() {
        name_field_.open(app_, "Name of this race", "Save", custom_.name, true);
    }
    void edit(App& app) {
        const TextField::Result r = name_field_.update(app);
        if (r != TextField::Result::Done) return;
        const std::string t(gt3r::trim(name_field_.text));
        if (!t.empty()) save_as(t);
    }

    // Arcade's single race (its race row sample_entry_6: its start, tires and drivers) with the custom race's cars and places.
    void start_custom(App& app) {
        if (custom_.course.empty() || !cars_->find(custom_.car.label)) return;
        app.course_ahead().want(app.vfs(), app.gpu(), custom_.course);
        try {
            std::unique_ptr<menu::Runtime> rt = new_menus(app);
            rt->start_project("arcade");
            menu::GameState& g = rt->game();
            menu::RaceRequest& q = g.race;
            q = menu::RaceRequest{};
            q.sequence = "single_race", q.race = "sample_entry_6", q.course = custom_.course, q.laps = std::clamp(custom_.laps, 1, kMaxLaps);
            q.car = custom_.car.label, q.paint = custom_.car.paint, q.manual = manual_ ? 1 : 0, q.garage_slot = -1;
            q.assist_asm = g.option_int("assist_asm", 0), q.assist_tcs = g.option_int("assist_tcs", 0);
            const int n = std::min(int(custom_.opponents.size()), field_size(custom_.course) - 1);
            q.max_entry = n + 1, q.overwrite_enemy_num = 0;
            q.field_size = -1; // this custom grid is explicit, not the ordinary-race default
            script::Vm& vm = rt->vm();
            const Value game = vm.lookup("main::game");
            const Value shift = vm.lookup("main::menu::MCarData::ShiftCarCode");
            // The entry table as Arcade's doGame leaves it: every entry through ShiftCarCode (the dirt and snow versions).
            for (int i = 0; i <= n; ++i) {
                const PickedCar& c = i == 0 ? custom_.car : custom_.opponents[size_t(i - 1)];
                const Value car = call(vm, shift, {Value::string(c.label), Value::string(custom_.course)});
                call(vm, vm.attribute(game, "setEntryCarCode"), {Value::integer(i), car, Value::integer(c.paint)});
            }
            q.overwrite_enemy_num = n;
            const Value type = call(vm, "main::menu::MCourseData::GetType", {Value::string(custom_.course)});
            const bool loose = type.as_string() == "dirt" || type.as_string() == "snow";
            const bool normal = call(vm, "main::menu::MCarData::IsTireNormal", {Value::string(custom_.car.label)}).truthy();
            q.tire = loose ? 11 : custom_.tire >= 0 ? custom_.tire : normal ? 4 : 1 + 6;
            g.major_menu_project = "arcade", g.next_sequence = "single_race", g.next_menu_project = "arcade";
            g.options["automatic_gear"] = s32(manual_ ? 0 : 1);
            menu::start_quick_work(*rt, q);
            RaceStart s;
            s.course = q.course, s.car = q.car, s.paint = q.paint, s.cars = n + 1, s.laps = q.laps;
            s.menus = rt.get(), s.sequence = "single_race";
            custom_.place = std::min(custom_.place, n);
            s.grid_slots = custom_.grid_slots(ranked_opponents(n), true);
            s.quick_race = true;
            s.boost = std::clamp(custom_.catch_up, 0, 2);
            s.qualifying = custom_.qualifying && n > 0;
            if (!course_night(custom_.course) && (custom_.tod > 0 || custom_.tod_speed > 0)) {
                s.tod_hour = custom_.tod > 0 ? race::time_hour(custom_.tod) : 12.0f; // (a moving clock from the course's own: midday)
                s.tod_speed = race::speed_value(custom_.tod_speed);
            }
            s.consumption = custom_.consumption;
            if (custom_.own_tires && !loose)
                for (int i = 1; i <= n; ++i) s.opponent_tires.push_back(race_tires(custom_.opponents[size_t(i - 1)].label) ? 7 : 4);
            LOG_INFO("Quick race: tires %s (kind %d), the opponents' %s, tire wear %s, fuel %s", tire_name(custom_.tire), q.tire,
                     custom_.own_tires ? "their own" : "the same", race::Consumption::labels[race::Consumption::index(custom_.consumption.tires)],
                     race::Consumption::labels[race::Consumption::index(custom_.consumption.fuel)]);
            s.skills.assign(size_t(n) + 1, {100, 100, 100});
            for (int i = 1; i <= n; ++i) {
                const Skill& k = kSkills[custom_.skill(size_t(i - 1))];
                s.skills[size_t(i)] = {k.corner, k.brake, k.throttle};
                LOG_INFO("Quick race: opponent %d %s, %s (arcs %d %%, braking %d %%, throttle %d %%)", i, custom_.opponents[size_t(i - 1)].label.c_str(), k.name, k.corner, k.brake, k.throttle);
            }
            LOG_INFO("Quick race: custom race at %s, %d laps, %s and %d opponents, the player %d", q.course.c_str(), q.laps, q.car.c_str(), n, s.grid_slots[0] + 1);
            std::unique_ptr<Screen> race = make_race_screen(app, s);
            race_menus_ = std::move(rt);
            error_.clear();
            app.push(std::move(race));
        } catch (const std::exception& ex) {
            error_ = std::string("The race could not be started: ") + ex.what();
            LOG_WARN("Quick race: %s", error_.c_str());
        }
    }

    // ---- The opponents' cars' rule ----------------------------------------------------------------------------------------
    // The car races on racing tires (a race car: MCarData.IsTireNormal false).
    bool race_tires(const std::string& label) {
        if (const auto it = race_tires_.find(label); it != race_tires_.end()) return it->second;
        bool race = false;
        try {
            if (!probe_) probe_ = new_menus(app_);
            race = !call(probe_->vm(), "main::menu::MCarData::IsTireNormal", {Value::string(label)}).truthy();
        } catch (const std::exception& e) {
            LOG_WARN("Quick race: %s's tires: %s", label.c_str(), e.what());
        }
        return race_tires_[label] = race;
    }
    // The cars of the player's car's class, the nearest in evaluation first: its kind (road or race car), an evaluation within
    // 0.02 of its own (a Ka's 0.36, a race car's 0.75), at least the 12 nearest.
    std::vector<std::string> class_pool(const PickedCar& me) {
        std::vector<race::RatedOpponent> candidates;
        for (const auto& c : cars_->cars()) candidates.push_back({c.label, evaluation(c.label), race_tires(c.label)});
        return race::opponent_class({me.label, evaluation(me.label), race_tires(me.label)}, candidates);
    }
    bool obeys_rule(const PickedCar& c) {
        if (custom_.opponent_cars == 2) return c.label == custom_.car.label;
        if (custom_.opponent_cars == 1) {
            const std::vector<std::string> pool = class_pool(custom_.car);
            return c.label == custom_.car.label || std::find(pool.begin(), pool.end(), c.label) != pool.end();
        }
        return true;
    }
    void set_opponent_cars(int mode) {
        if (custom_.opponent_cars == 0 && mode != 0) any_lineup_ = custom_.opponents; // (Any again brings it back)
        custom_.opponent_cars = mode;
        apply_opponent_cars();
    }
    // The lineup under the rule: Any, the lineup as it was before another rule; Same class, the opponents already of the
    // class kept, the others on its other cars in turn (an order drawn from the player's car, so the same car draws the same
    // lineup); Same model, the player's car in its other colors in turn.
    void apply_opponent_cars() {
        const size_t n = custom_.opponents.size();
        if (n == 0) return;
        if (custom_.opponent_cars == 0) {
            if (!any_lineup_.empty()) {
                for (size_t k = 0; k < n && k < any_lineup_.size(); ++k) custom_.opponents[k] = any_lineup_[k];
                any_lineup_.clear();
            }
            return;
        }
        if (custom_.opponent_cars == 2) {
            const int paints = int(cars_->paints(custom_.car.label).size());
            for (size_t k = 0; k < n; ++k)
                custom_.opponents[k] = {custom_.car.label, paints > 1 ? (custom_.car.paint + 1 + int(k) % (paints - 1)) % paints : 0};
            return;
        }
        std::vector<std::string> pool = class_pool(custom_.car);
        if (pool.empty()) {
            error_ = "This car has no evaluation to find its class by.";
            return;
        }
        std::mt19937 rng(u32(std::hash<std::string>{}(custom_.car.label)));
        std::shuffle(pool.begin(), pool.end(), rng);
        std::map<std::string, int> used;
        for (const PickedCar& o : custom_.opponents)
            if (std::find(pool.begin(), pool.end(), o.label) != pool.end()) ++used[o.label];
        size_t next = 0;
        for (size_t k = 0; k < n; ++k) {
            if (std::find(pool.begin(), pool.end(), custom_.opponents[k].label) != pool.end()) continue;
            size_t best = next % pool.size(); // (the pool's next car used least so far)
            for (size_t t = 0; t < pool.size(); ++t) {
                const size_t c = (next + t) % pool.size();
                if (used[pool[c]] < used[pool[best]]) best = c;
            }
            next = best + 1;
            ++used[pool[best]];
            const int paints = int(cars_->paints(pool[best]).size());
            custom_.opponents[k] = {pool[best], paints > 0 ? int(rng() % u32(paints)) : 0};
        }
        LOG_INFO("Quick race: opponents' cars of %s's class (evaluation %.3f): %zu cars", custom_.car.label.c_str(), double(evaluation(custom_.car.label)), pool.size());
    }

    // The car picker's classes (ours): road cars in five bands of their evaluation as sold (Class S .. D, about a fifth of
    // the road cars each on the US disc), race cars (racing tires) in three. Prologue's picker keeps its plain list.
    void with_classes(CarPickerOptions& o) {
        if (prologue_) return;
        o.class_order = {"Class S", "Class A", "Class B", "Class C", "Class D", "Race cars A", "Race cars B", "Race cars C"};
        o.car_class = [this](const CarCatalog::Car& c) -> std::string {
            const float e = evaluation(c.label);
            if (e <= 0.05f) return "";
            if (race_tires(c.label)) return e >= 0.75f ? "Race cars A" : e >= 0.62f ? "Race cars B" : "Race cars C";
            return e >= 0.57f ? "Class S" : e >= 0.52f ? "Class A" : e >= 0.48f ? "Class B" : e >= 0.44f ? "Class C" : "Class D";
        };
    }
    // A car's evaluation as sold (the showroom's, P +0xFE0: what Arcade picks opponents by); 0 when it cannot be built.
    float evaluation(const std::string& label) {
        if (const auto it = evaluations_.find(label); it != evaluations_.end()) return it->second;
        float v = 0;
        try {
            db::SpecDb* db = app_.db();
            if (db && app_.disc()) {
                if (!showroom_) program_ = std::make_unique<sim::Program>(sim::Program::load(*app_.disc())), showroom_ = std::make_unique<sim::Showroom>(*db, *program_);
                if (const std::optional<sim::ShowroomFigures> f = showroom_->stock(label)) v = f->evaluation.host();
            }
        } catch (const std::exception& e) {
            LOG_WARN("Quick race: %s's evaluation: %s", label.c_str(), e.what());
        }
        return evaluations_[label] = v;
    }
    // An opponent's expected pace (higher faster): minus its expected lap, in units of a lap's evaluation term. The lap from
    // the car's evaluation e as 13.4 + 1 / e^2 (fitted to the computer's laps at Professional at Tsukuba, from a Ka at 0.36 to
    // the race cars at 0.74: within 2 % of the measured), times its skill's lap (kSkillLap). A car without one at the back.
    float pace_of(size_t k, bool log = true) {
        const float e = evaluation(custom_.opponents[k].label);
        const float lap = e > 0.05f ? (13.4f + 1.0f / (e * e)) * kSkillLap[custom_.skill(k)] : 1e6f;
        if (log) LOG_INFO("Quick race: opponent %zu %s: evaluation %.4f, %s, expected lap %.3f", k + 1, custom_.opponents[k].label.c_str(), double(e), kSkills[custom_.skill(k)].name, double(lap));
        return -lap;
    }
    // The first `n` opponents' indices in the grid order's order, the first nearest the front (empty: as listed).
    std::vector<int> ranked_opponents(int n, bool log = true) {
        std::vector<int> idx;
        for (int k = 0; k < n; ++k) idx.push_back(k);
        switch (custom_.order) {
        case GridOrder::Listed: return {};
        case GridOrder::Random: {
            std::mt19937 rng(std::random_device{}());
            std::shuffle(idx.begin(), idx.end(), rng);
            break;
        }
        case GridOrder::Fastest:
        case GridOrder::Slowest: {
            std::vector<float> pace(static_cast<size_t>(n), 0.0f);
            for (int k = 0; k < n; ++k) pace[size_t(k)] = pace_of(size_t(k), log);
            const bool fast = custom_.order == GridOrder::Fastest;
            std::stable_sort(idx.begin(), idx.end(), [&](int a, int b) { return fast ? pace[size_t(a)] > pace[size_t(b)] : pace[size_t(a)] < pace[size_t(b)]; });
            break;
        }
        }
        if (!log) return idx;
        std::string line;
        for (int k : idx) line += " " + std::to_string(k + 1);
        LOG_INFO("Quick race: grid order %s, the opponents front to back:%s", kGridOrderKeys[int(custom_.order)], line.c_str());
        return idx;
    }

    void open_setup() {
        Page n{Page::Setup, 0, {}};
        pages_.push_back(std::move(n));
        keep();
    }

    void keep() {
        gt3r::IniDocument& c = app_.config();
        if (event_ >= 0) c.set(kSection, "event", events_[size_t(event_)].id);
        c.set(kSection, "car", car_.label), c.set(kSection, "paint", std::to_string(car_.paint));
        c.set(kSection, "mt", manual_ ? "1" : "0"), c.set(kSection, "level", std::to_string(level_)), c.set(kSection, "laps", std::to_string(laps_));
        c.set(kSection, "run", free_run_ ? "free" : "test");
        c.set(kSection, "opponents", alone_ ? "none" : "event");
        app_.save_config();
    }

    // ---- The race ------------------------------------------------------------------------------------------------------
    std::unique_ptr<menu::Runtime> new_menus(App& app) {
        gt3r::Vfs* vfs = app.vfs();
        auto rt = std::make_unique<menu::Runtime>([vfs](const std::string& path) { return vfs->read(path); }, menus_config(app));
        rt->boot();
        menu::hold_every_license(*rt); // (nothing to unlock: an event that asks for a license offers A-spec)
        // The player's options (the view, the units, the sound's volumes) as the data folder keeps them, read only.
        if (const std::optional<std::string> t = host::read_text(app.games_dir() + "gt4r-options.txt")) rt->game().options_from_text(*t);
        resume_playlist(app, rt->game().bgm_playlist); // (its next song, not the list's first in every race)
        // The first view: the one the last race was left in ([cameras] last_view, kept by every race), as in the player's game.
        if (const std::string last = app.config().get("cameras", "last_view").value_or(""); !last.empty())
            rt->game().options["view_type"] = std::string(race::DriveCamera::option(std::atoi(last.c_str())));
        return rt;
    }

    // Arcade's car has races of its own on the course's kind (MCarData.GetRaceCode, ARCADEINFO_NORMAL).
    bool arcade_has_races() {
        if (event_ < 0 || events_[size_t(event_)].kind != Kind::Arcade) return false;
        const std::string key = car_.label + "@" + events_[size_t(event_)].course;
        if (const auto it = has_races_.find(key); it != has_races_.end()) return it->second;
        bool has = false;
        try {
            if (!probe_) probe_ = new_menus(app_);
            script::Vm& vm = probe_->vm();
            const Value type = call(vm, "main::menu::MCourseData::GetType", {Value::string(events_[size_t(event_)].course)});
            const int kind = type.as_string() == "wet" ? 1 : type.as_string() == "dirt" ? 2 : type.as_string() == "snow" ? 3 : 0;
            has = !call(vm, "main::menu::MCarData::GetRaceCode", {Value::string(car_.label), Value::integer(kind), Value::string("NORMAL")}).is_nil();
        } catch (const std::exception& e) {
            LOG_WARN("Quick race: the car's Arcade races: %s", e.what());
        }
        return has_races_[key] = has;
    }

    // Arcade's single race as GameRoot.doGame sets it up for "SingleRace", in Arcade's own script.
    void arcade_setup(menu::Runtime& rt, const QuickEvent& e) {
        menu::GameState& g = rt.game();
        menu::RaceRequest& q = g.race;
        rt.start_project("arcade");
        script::Vm& vm = rt.vm();
        const auto set = [&](const char* module, const char* name, const Value& v) {
            if (std::shared_ptr<script::Reference> m = vm.member(vm.lookup(module), name)) m->set(vm, v);
        };
        set("ArcadeProject::CourseRoot", "current_crs", Value::string(e.course));
        set("ArcadeProject::CarRoot", "current_car", Value::string(car_.label));
        set("ArcadeProject::CarRoot", arcade_paint_name(vm), Value::integer(car_.paint));
        set("ArcadeProject::GameRoot", "current_game", Value::string("SingleRace"));
        q.course = e.course, q.car = car_.label, q.paint = car_.paint;
        if (arcade_has_races()) q.difficulty = level_ < 0 ? "EASY" : level_ > 0 ? "HARD" : "NORMAL";
        else q.enemy_level = std::clamp(level_, -10, 10);
        q.overwrite_enemy_num = 0;
        g.major_menu_project = "arcade", g.next_sequence = "single_race", g.next_menu_project = "arcade";
        // The field: the course's most cars, two for an open car of model type 2 (the open-top option's page is not asked).
        int max_entry = int(call(vm, "main::menu::MCourseData::GetMaxCarNum", {Value::string(e.course)}).as_float());
        if (call(vm, "main::menu::MCarData::GetOpenModelType", {Value::string(car_.label)}).as_float() == 2 && max_entry > 2) max_entry = 2;
        q.max_entry = std::max(1, max_entry);
        call(vm, "ArcadeProject::GameRoot::set_enemy_cars", {Value::string(e.course)});
        // Every entry through ShiftCarCode (the dirt and snow versions).
        const Value game = vm.lookup("main::game");
        const Value shift = vm.lookup("main::menu::MCarData::ShiftCarCode");
        for (int i = 0; i < q.overwrite_enemy_num + 1; ++i) {
            const Value got = call(vm, vm.attribute(game, "getEntryCarCode"), {Value::integer(i)});
            const std::vector<Value>* pair = got.items();
            if (!pair || pair->size() < 2) continue;
            const Value car = call(vm, shift, {(*pair)[0], Value::string(e.course)});
            call(vm, vm.attribute(game, "setEntryCarCode"), {Value::integer(i), car, (*pair)[1]});
        }
        if (laps_ > 0) q.laps = laps_;
        // The setting page's tire: on dirt 11, else its default (the fifth of the normal tires, the second of the racing ones).
        const Value type = call(vm, "main::menu::MCourseData::GetType", {Value::string(e.course)});
        const bool loose = type.as_string() == "dirt" || type.as_string() == "snow";
        const bool normal = call(vm, "main::menu::MCarData::IsTireNormal", {Value::string(car_.label)}).truthy();
        q.tire = loose ? 11 : normal ? 4 : 1 + 6;
    }

    // Prologue's arcade's setupRace: its dirt race on a dirt course (the car's dirt version), else the car's own race, "_h" or "_p"
    // after it at the second and third difficulty; the course's field.
    void prologue_setup(menu::Runtime& rt, const QuickEvent& e) {
        script::Vm& vm = rt.vm();
        menu::RaceRequest& q = rt.game().race;
        const bool dirt = prologue_dirt_[e.course];
        std::string race = dirt ? vm.lookup("main::prologue::DIRT_RACECODE").to_string() : prologue_races_[car_.label];
        const int level = std::clamp(level_, 0, 2);
        if (level == 1) race += "_h";
        if (level == 2) race += "_p";
        q.race = race, q.course = e.course, q.max_entry = e.grid, q.paint = car_.paint;
        const std::string car = dirt ? vm.lookup("main::prologue::DIRT_PREFIX").to_string() + car_.label : car_.label;
        vm.member(vm.lookup("main::game"), "car_code")->set(vm, Value::string(car)); // (the dirt version's row kept beside its car)
        rt.game().options["difficulty"] = s32(level);
        if (laps_ > 0) q.laps = laps_;
    }

    // The event's course read and built while the rest goes on; not a license test's or a mission's, which has its road section's
    // own cones.
    void build_ahead(App& app) {
        if (event_ < 0) return;
        const QuickEvent& e = events_[size_t(event_)];
        if (e.kind == Kind::Mission || (e.kind == Kind::License && !free_run_)) return;
        app.course_ahead().want(app.vfs(), app.gpu(), e.course);
    }

    void start(App& app) {
        if (event_ < 0) return;
        build_ahead(app);
        const QuickEvent& e = events_[size_t(event_)];
        try {
            std::unique_ptr<menu::Runtime> rt = new_menus(app);
            menu::GameState& g = rt->game();
            menu::RaceRequest& q = g.race;
            q = menu::RaceRequest{};
            q.car = car_.label, q.paint = car_.paint, q.manual = manual_ ? 1 : 0, q.garage_slot = -1;
            q.assist_asm = g.option_int("assist_asm", 0), q.assist_tcs = g.option_int("assist_tcs", 0);
            std::string sequence;
            switch (e.kind) {
            case Kind::Event:
                // The event page's entry: the race's label, no course, no opponents of the scripts'; one car when the
                // player races alone.
                sequence = "solo_event", q.race = e.race, q.course = e.course, q.max_entry = alone_ ? 1 : e.grid > 0 ? e.grid : 6;
                break;
            case Kind::License:
                if (free_run_) sequence = "freerun", q.course = e.course, q.max_entry = 1;
                else sequence = "license", q.race = e.race, q.course = e.course, q.max_entry = std::max(1, e.grid);
                break;
            case Kind::Mission: sequence = "mission", q.race = e.race, q.course = e.course, q.max_entry = std::max(1, e.grid); break;
            case Kind::Arcade:
                sequence = "single_race";
                if (prologue_) prologue_setup(*rt, e);
                else arcade_setup(*rt, e);
                break;
            }
            q.sequence = sequence;
            g.next_sequence = sequence;
            g.options["automatic_gear"] = s32(manual_ ? 0 : 1); // (the gearbox a race of the menus reads)
            menu::start_quick_work(*rt, q);
            RaceStart s;
            s.course = q.course, s.car = q.car, s.paint = q.paint, s.cars = std::max(1, q.max_entry), s.laps = q.laps > 0 ? q.laps : 3;
            s.menus = rt.get(), s.sequence = sequence;
            s.quick_race = true;
            LOG_INFO("Quick race: %s (%s) at %s with %s, paint %d, %d cars", e.name.c_str(), sequence.c_str(), q.course.c_str(), q.car.c_str(), q.paint, s.cars);
            std::unique_ptr<Screen> race = make_race_screen(app, s);
            race_menus_ = std::move(rt); // (they outlive the race screen: it runs its menus on them)
            error_.clear();
            app.push(std::move(race));
        } catch (const std::exception& ex) {
            error_ = std::string("The race could not be started: ") + ex.what();
            LOG_WARN("Quick race: %s", error_.c_str());
        }
    }

    void script_from_env() {
        const char* env = SDL_getenv("GT4R_QUICKRACE");
        if (!env) return;
        std::string page, save_name;
        bool fill = false;
        int ocars = -1;
        for (std::string_view kv : gt3r::split(env, ',')) {
            const size_t eq = kv.find('=');
            const std::string k(gt3r::trim(kv.substr(0, eq))), v(eq == std::string_view::npos ? std::string() : std::string(gt3r::trim(kv.substr(eq + 1))));
            if (k == "event") {
                event_ = -1;
                for (size_t i = 0; i < events_.size(); ++i)
                    if (events_[i].id == v || events_[i].race == v) event_ = int(i);
                if (event_ < 0) {
                    std::string near;
                    for (const QuickEvent& e : events_)
                        if (e.id.find(v) != std::string::npos && near.size() < 400) near += " " + e.id;
                    LOG_WARN("Quick race: no event %s (%s)", v.c_str(), near.c_str());
                }
            } else if (k == "car") car_.label = v;
            else if (k == "paint") car_.paint = std::atoi(v.c_str());
            else if (k == "mt") manual_ = v != "0";
            else if (k == "level") level_ = std::atoi(v.c_str());
            else if (k == "laps") laps_ = std::clamp(std::atoi(v.c_str()), 0, 99);
            else if (k == "run") free_run_ = v == "free";
            else if (k == "opponents") alone_ = v == "none";
            else if (k == "page") page = v;
            else if (k == "start") script_start_ = true;
            else if (k == "course") custom_.course = v;
            else if (k == "place") custom_.place = v == "random" ? -2 : std::atoi(v.c_str()) - 1;
            else if (k == "order") custom_.order = grid_order_of(v);
            else if (k == "catchup") custom_.catch_up = catch_up_of(v);
            else if (k == "tod") {
                for (int i = 0; i < race::kTimeCount; ++i)
                    if (v == race::time_key(i)) custom_.tod = i;
            } else if (k == "tspeed") custom_.tod_speed = std::clamp(std::atoi(v.c_str()), 0, race::kSpeedCount - 1);
            else if (k == "tire") custom_.tire = v == "arcade" ? -1 : std::atoi(v.c_str());
            else if (k == "otire") custom_.own_tires = v == "own" || v == "1";
            else if (k == "wear_rate") custom_.consumption.tires = race::Consumption::parse(v);
            else if (k == "fuel_rate") custom_.consumption.fuel = race::Consumption::parse(v);
            else if (k == "wear") custom_.consumption.tires = race::Consumption::legacy_tire_wear(v);
            else if (k == "qualify") custom_.qualifying = v != "0" && v != "off";
            else if (k == "ocars") ocars = opponent_cars_of(v);
            else if (k == "race") {
                for (const CustomRace& c : saved_)
                    if (c.name == v) custom_ = c, page = "custom";
            } else if (k == "grid") {
                custom_.opponents.clear(), custom_.skills.clear(), custom_.chosen = true;
                if (v != "none")
                    for (std::string_view o : gt3r::split(v, '/')) custom_.add(std::string(gt3r::trim(o)));
            } else if (k == "save") save_name = v;
            else if (k == "fill") fill_level_ = std::atoi(v.c_str()), fill = true;
        }
        if (page == "custom") {
            const int laps = laps_;
            if (laps > 0) custom_.laps = laps;
            if (cars_->find(car_.label) && SDL_getenv("GT4R_QUICKRACE") && std::string(SDL_getenv("GT4R_QUICKRACE")).find("car=") != std::string::npos) custom_.car = car_;
            open_custom();
            if (fill) fill_like_arcade(int(custom_.opponents.size()));
            if (ocars >= 0) {
                const auto t0 = SDL_GetTicks();
                set_opponent_cars(ocars);
                LOG_INFO("Quick race: the opponents' cars' rule in %llu ms", (unsigned long long)(SDL_GetTicks() - t0));
            }
            if (!save_name.empty()) save_as(save_name);
            if (script_start_) script_start_ = false, script_custom_start_ = true;
            return;
        }
        if (event_ >= 0 && (page == "setup" || page == "cars")) pages_.push_back({Page::Setup});
        script_cars_ = page == "cars";
        if (page == "list" && event_ >= 0)
            for (size_t c = 0; c < categories_.size(); ++c)
                for (size_t k = 0; k < categories_[c].events.size(); ++k)
                    if (int(categories_[c].events[k]) == event_) {
                        Page n{Page::List, c, {}};
                        n.rows.selected = int(k);
                        pages_.push_back(std::move(n));
                    }
    }

    App& app_;
    std::shared_ptr<CarCatalog> cars_;
    std::vector<QuickEvent> events_;
    std::vector<Category> categories_;
    std::vector<Page> pages_;
    std::function<void()> go_;
    int event_ = -1;
    PickedCar car_;
    bool manual_ = false, free_run_ = false, script_start_ = false;
    bool alone_ = false; // a Gran Turismo mode event's race without its opponents ([quickrace] opponents = none)
    int level_ = 0, laps_ = 0;
    std::map<std::string, bool> has_races_;
    std::unique_ptr<menu::Runtime> probe_;      // menus for the natives' answers on the setup page
    std::unique_ptr<sim::Program> program_;     // for the cars' evaluations (grid order)
    std::unique_ptr<sim::Showroom> showroom_;
    std::map<std::string, float> evaluations_;
    std::map<std::string, bool> race_tires_;
    std::vector<PickedCar> any_lineup_; // the lineup before Same class or Same model (not kept across restarts)
    std::unique_ptr<menu::Runtime> race_menus_; // the last race's
    // The custom race.
    CustomRace custom_;
    std::vector<CustomRace> saved_;
    std::vector<std::string> course_list_;
    std::map<std::string, int> fields_;
    std::map<std::string, bool> nights_;
    int fill_level_ = 0;
    // The custom race's page.
    int custom_sel_ = 0;
    float lineup_scroll_ = 0;
    bool delete_armed_ = false;
    std::vector<int> lineup_, rank_;
    std::string rank_key_;
    RowPointer pointer_;
    PiecePictures pictures_;
    // Prologue's arcade: the cars' own races, the dirt courses.
    bool prologue_ = false;
    std::map<std::string, std::string> prologue_races_;
    std::map<std::string, bool> prologue_dirt_;
    bool probe_arcade_ = false, script_custom_start_ = false, script_cars_ = false;
    // A name typed.
    TextField name_field_;
    std::string error_;
};

} // namespace

std::unique_ptr<Screen> make_quick_race_screen(App& app) { return std::make_unique<QuickRaceScreen>(app); }

} // namespace gt4r
