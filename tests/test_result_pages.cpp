#include "test_framework.h"
#include "gt4r/race/result_pages.h"
#include "gt4r/race/rewards.h"

#include <cctype>
#include <cstdlib>
#include <set>

using namespace gt4r;

TEST(result_page_boundaries) {
    for (int count : {1, 6, 7, 12, 31, 32}) {
        race::ResultPage page;
        page.reset(count, count - 1);
        CHECK(page.player_slot(count - 1) >= 0);
        CHECK(page.row(page.player_slot(count - 1)) == count - 1);
        while (page.turn(-1)) {}
        CHECK(page.first == 0 && !page.turn(-1));
        std::set<int> visited;
        do {
            for (int slot = 0; slot < 6; ++slot) {
                const int row = page.row(slot);
                if (row >= 0) visited.insert(row);
                CHECK(row < count);
            }
        } while (page.turn(1));
        CHECK(int(visited.size()) == count && !page.turn(1));
        CHECK(page.row(-1) == -1 && page.row(6) == -1);
        CHECK(page.player_slot(-1) == -1 && page.player_slot(count) == -1);
    }
}

// Exercise the actual disc timeline, including its invisible auto-advance timer. No rendering,
// simulation or sound playback is needed to verify the six display slots and explicit exit.
TEST(result_pages_movie_disc) {
    if (test::discs().empty()) SKIP("set GT4R_DISC");
    bool ran = false;
    for (const auto& disc : test::discs()) {
        const auto* entry = disc->volume().find("menu/common/result.strb");
        if (!entry) continue;
        ran = true;
        for (int count : {6, 7, 32}) {
            auto movie = std::make_shared<race::StrobeMovie>(race::StrobeMovie::parse(disc->volume().read(*entry)));
            race::prepare_result_pages(*movie, count > 6);
            const size_t fonts = movie->fonts.size(), texts = movie->texts.size(), tracks = movie->sprites[0].tracks.size();
            race::prepare_result_pages(*movie, count > 6);
            CHECK(movie->fonts.size() == fonts && movie->texts.size() == texts && movie->sprites[0].tracks.size() == tracks);
            race::ResultPage page;
            page.reset(count, count - 1);
            bool exited = false;
            auto host = [&](const std::string& name, const std::vector<race::StrobePlayer::Value>& args) {
                using V = race::StrobePlayer::Value;
                std::string n = name;
                for (char& c : n) c = char(std::toupper(static_cast<unsigned char>(c)));
                const int row = page.row(args.empty() ? -1 : args[0].to_int(-1));
                if (n == "CB_ISVISIBLE" || n == "CB_STABLE") return V::boolean(row >= 0);
                if (n == "CB_PLAYERRANK") return V::number(page.player_slot(count - 1));
                if (n == "CB_GETNAME") return V::string("Car " + std::to_string(row + 1));
                if (n == "CB_GETTIME") return V::string("Time " + std::to_string(row + 1));
                if (n == "CB_ENABLEEXIT") return V::number(1);
                if (n == "CB_RACEEXIT") exited = true;
                return V::number(0);
            };
            race::StrobePlayer player(movie, host);
            auto advance = [&](int steps) {
                for (int i = 0; i < steps; ++i) {
                    player.advance(1.0f / 60);
                    if (count > 6) race::refresh_result_page(player, page);
                }
            };
            advance(180);
            CHECK(player.frame() == 0); // FINISH / A-spec opening remains the movie's own.
            advance(60 * 40);
            CHECK(!exited && player.frame() == 20); // well past the former 15-second automatic dismissal
            auto check_page = [&] {
                std::set<std::string> words;
                int icons = 0;
                for (const auto& d : player.draw_list()) {
                    if (d.text) words.insert(d.words);
                    if (d.external.rfind("_EXT_CARICON", 0) == 0) ++icons;
                }
                CHECK(icons == std::min(6, count - page.first));
                for (int i = 0; i < count; ++i) {
                    const bool visible = i >= page.first && i < page.first + 6;
                    CHECK(words.count("Car " + std::to_string(i + 1)) == size_t(visible));
                    CHECK(words.count("Time " + std::to_string(i + 1)) == size_t(visible));
                    if (visible && count > 6) CHECK(words.count(std::to_string(i + 1)) == 1);
                }
                const int slot = page.player_slot(count - 1);
                if (slot >= 0 && count > 6) {
                    bool highlighted = false;
                    for (const auto& d : player.draw_list())
                        if (d.text && d.words == std::to_string(count) && d.text->color == 0x800099FFu) highlighted = true;
                    CHECK(highlighted);
                }
            };
            check_page();
            while (page.turn(-1)) {}
            advance(120);
            check_page(); // slots hidden on a short last page reappear, with fresh names and times.
            while (page.turn(1)) {}
            advance(120);
            check_page();
            CHECK(!exited);
            player.key(0x20);
            advance(120);
            CHECK(exited);
        }
    }
    if (!ran) SKIP("no result.strb on these discs");
}

TEST(result_pages_championship_waits_for_confirmation_disc) {
    if (test::discs().empty()) SKIP("set GT4R_DISC");
    bool ran = false;
    for (const auto& disc : test::discs()) {
        const auto* entry = disc->volume().find("menu/common/result.strb");
        if (!entry) continue;
        ran = true;
        for (bool stage1 : {true, false}) {
            auto movie = std::make_shared<race::StrobeMovie>(race::StrobeMovie::parse(disc->volume().read(*entry)));
            race::prepare_result_pages(*movie, true);
            race::ResultPage page;
            page.reset(32, 31);
            bool exited = false;
            auto host = [&](const std::string& name, const std::vector<race::StrobePlayer::Value>& args) {
                using V = race::StrobePlayer::Value;
                std::string n = name;
                for (char& c : n) c = char(std::toupper(static_cast<unsigned char>(c)));
                const int row = page.row(args.empty() ? -1 : args[0].to_int(-1));
                if (n == "ISCHAMPIONSHIP") return V::boolean(true);
                if (n == "ISSTAGE1") return V::boolean(stage1);
                if (n == "CB_ISVISIBLE" || n == "CB_STABLE") return V::boolean(row >= 0);
                if (n == "CB_PLAYERRANK") return V::number(page.player_slot(31));
                if (n == "CB_GETNAME") return V::string("Car " + std::to_string(row + 1));
                if (n == "CB_GETTIME") return V::string("1'00.000");
                if (n == "GETPOINT") return V::string("+10 pt");
                if (n == "CB_ENABLEEXIT") return V::number(1);
                if (n == "CB_RACEEXIT") exited = true;
                return V::number(0);
            };
            race::StrobePlayer player(movie, host);
            auto advance = [&](int steps) {
                for (int i = 0; i < steps; ++i) {
                    player.advance(1.0f / 60);
                    race::refresh_result_page(player, page);
                }
            };
            advance(60 * 10);
            int confirms = 0;
            while (!exited && confirms < 6) {
                const int frame = player.frame();
                advance(60 * 40);
                CHECK(!exited && player.frame() == frame);
                player.key(0x20);
                ++confirms;
                advance(60 * 10);
            }
            CHECK(exited && confirms >= 2);
        }
    }
    if (!ran) SKIP("no result.strb on these discs");
}

TEST(result_pages_championship_points_follow_page_disc) {
    if (test::discs().empty()) SKIP("set GT4R_DISC");
    bool ran = false;
    for (const auto& disc : test::discs()) {
        const auto* entry = disc->volume().find("menu/common/result.strb");
        if (!entry) continue;
        ran = true;
        auto movie = std::make_shared<race::StrobeMovie>(race::StrobeMovie::parse(disc->volume().read(*entry)));
        race::prepare_result_pages(*movie, true);
        race::ResultPage page;
        page.reset(32, 16);
        bool points = false;
        using V = race::StrobePlayer::Value;
        auto score = [&](int slot) { return "+" + std::to_string(race::field_championship_points(32, page.row(slot))) + " pt"; };
        race::StrobePlayer player(movie, [&](const std::string& name, const std::vector<V>& args) {
            std::string n = name;
            for (char& c : n) c = char(std::toupper(static_cast<unsigned char>(c)));
            const int row = page.row(args.empty() ? -1 : args[0].to_int(-1));
            if (n == "ISCHAMPIONSHIP" || n == "ISSTAGE1" || n == "CB_ENABLEEXIT") return V::boolean(true);
            if (n == "TOPOINTDISP") points = true;
            if (n == "CB_ISVISIBLE" || n == "CB_STABLE") return V::boolean(row >= 0);
            if (n == "CB_PLAYERRANK") return V::number(page.player_slot(16));
            if (n == "CB_GETNAME") return V::string("Car " + std::to_string(row + 1));
            if (n == "CB_GETTIME") return V::string("1'00.000");
            if (n == "GETPOINT") {
                const std::string at = args.empty() ? "" : args[0].to_string();
                return V::string(score(at.size() > 1 ? std::atoi(at.c_str() + 1) - 1 : -1));
            }
            return V{};
        });
        auto advance = [&] {
            for (int i = 0; i < 600; ++i) {
                player.advance(1.0f / 60);
                race::refresh_result_page(player, page, points);
            }
        };
        advance();
        for (int i = 0; i < 3 && !points; ++i) player.key(0x20), advance();
        CHECK(points);
        if (!points) continue;
        auto check = [&] {
            for (int i = 0; i < 6 && page.row(i) >= 0; ++i)
                CHECK(player.variable("R" + std::to_string(i + 1) + ".BAR.TIME.POINT.text").to_string() == score(i));
        };
        check(); // P13..P18: 4,3,2,1,0,0
        page.turn(1), advance(), check(); // P19..P24: all zero, not the previous page's cached points
        page.turn(1), advance(), check();
        while (page.turn(-1)) {}
        advance(), check(); // P1: 25
        while (page.turn(1)) {}
        advance(), check(); // short final page
    }
    if (!ran) SKIP("no result.strb");
}
