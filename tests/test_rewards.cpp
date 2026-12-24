#include "test_framework.h"
#include "gt4r/race/rewards.h"
#include "gt4r/menu/game_bspec.h"

using namespace gt4r;

TEST(field_championship_reward_curve) {
    const int expected[] = {25, 20, 18, 16, 14, 12, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
    for (int place = 0; place < 32; ++place)
        CHECK(race::field_championship_points(32, place) == (place < 16 ? expected[place] : 0));
    for (int count = 1; count <= 32; ++count) {
        const int scoring = (count + 1) / 2;
        CHECK(race::field_championship_points(count, scoring - 1) == 1);
        CHECK(race::field_championship_points(count, -1) == 0);
        for (int p = 0; p < scoring - 1; ++p)
            CHECK(race::field_championship_points(count, p) > race::field_championship_points(count, p + 1));
        for (int p = scoring; p <= 32; ++p) CHECK(race::field_championship_points(count, p) == 0);
    }
}

TEST(field_credit_and_aspec_rewards) {
    const std::array<s64, 6> prizes{5000, 2500, 1500, 1000, 500, 100};
    for (int p = 0; p < 6; ++p) CHECK(race::field_prize(prizes, 6, 6, p) == prizes[size_t(p)]);
    CHECK(race::field_prize(prizes, 32, 6, 0) == 11547);
    CHECK(race::field_prize(prizes, 32, 6, 31) == 231);
    CHECK(race::field_prize(prizes, 32, 6, 15) != race::field_prize(prizes, 32, 6, 31));
    CHECK(race::field_prize(prizes, 32, 6, -1) == 0 && race::field_prize(prizes, 32, 6, 32) == 0);
    CHECK(race::field_prize(prizes, 2, 2, 1) == 2500); // an original two-car event retains its ladder
    CHECK(race::field_reward_multiplier(6, 6) == 1 && race::field_reward_multiplier(2, 2) == 1);
    for (int count = 2; count <= 32; ++count) {
        for (int p = 1; p < count; ++p) CHECK(race::field_prize(prizes, count, 6, p - 1) >= race::field_prize(prizes, count, 6, p));
        CHECK(race::field_prize({}, count, 6, 0) == 0);
    }
    CHECK(race::field_aspec_points(60, 32, 6, false) == 139);
    CHECK(race::field_aspec_points(140, 32, 6, false) == 200);
    CHECK(race::field_aspec_points(200, 32, 6, false) == 200);
    CHECK(race::field_aspec_points(60, 6, 6, false) == 60);
    CHECK(race::field_aspec_points(250, 32, 6, true) == 250);
    CHECK(race::field_aspec_points(0, 1, 6, false) == 0);
}

TEST(field_bspec_new_gains_only) {
    menu::bspec::Book book{};
    book[2] = 500; // class 2
    book[1 * 64 + 7 * 8] = 100;
    book[2 * 64 + 7 * 8] = 200;
    std::array<u8, 8> marks{10, 10, 10, 10, 20, 20, 20, 20};
    auto record = menu::bspec::race_record(book, 2, marks.data());
    record[0] = 254, record[1] = 1; // 510: ten newly earned units
    record[0x31] = 12; // two new course marks
    const auto before = book;
    menu::bspec::write_back(book, 2, record, false, 2, marks.data(), race::field_reward_multiplier(32, 6));
    CHECK(book[2] == 523); // 500 + round(10 * sqrt(32/6)), not round(510 * multiplier)
    CHECK(marks[0] == 15 && book[1 * 64 + 7 * 8] == 105 && book[2 * 64 + 7 * 8] == 200);
    CHECK(book[3] == before[3]);
    book = before;
    menu::bspec::write_back(book, 2, record, true, 0, nullptr, race::field_reward_multiplier(32, 6));
    CHECK(book[2] == 546); // existing win doubling, then field bonus on the gain
    const auto earned = book;
    record = menu::bspec::race_record(book, 2, nullptr);
    menu::bspec::write_back(book, 2, record, true, 0, nullptr, race::field_reward_multiplier(32, 6));
    CHECK(book == earned); // no gain is never a bonus to the existing book
    book[2] = 65530;
    record = menu::bspec::race_record(book, 2, nullptr);
    record[0] = record[1] = 255;
    menu::bspec::write_back(book, 2, record, true, 0, nullptr, race::field_reward_multiplier(32, 6));
    CHECK(book[2] == 65535);
    CHECK(menu::bspec::total_experience(book, {1, 1, 1, 1, 1, 1, 1, 1}) <= 10000);
}
