// runs the real program on a simulated ATmega164P: the same file that is flashed to a board
#include "board.hpp"
#include "check.hpp"

#include <algorithm>
#include <cmath>

static const char *hex;

static int count(const std::vector<std::string> &lines, const std::string &wanted) {
    return static_cast<int>(std::count(lines.begin(), lines.end(), wanted));
}

static void starts_with_everything_right() {
    Board board(hex, 64);
    board.run_ms(60);
    const auto lines = board.lines();
    CHECK(lines.size() == 1);
    CHECK(count(lines, "TANK L=320L (64%) PUMP=OFF") == 1);
    CHECK(board.pump() == -1);
    CHECK(!board.alarm());
}

static void every_percent_is_right() {
    const uint8_t digits[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    Board board(hex, 0);
    for (int percent = 0; percent <= 100; percent++) {
        board.level(percent);
        board.run_ms(510);
        board.lines();
        board.type('?');
        board.run_ms(60);
        const int litres = static_cast<int>(std::lround(Board::reading(percent) * 500.0 / 1023));
        const int shown = static_cast<int>(std::lround(Board::reading(percent) * 100.0 / 1023));
        const bool on = shown <= 80;         // the level only rises here
        const std::string status = "TANK L=" + std::to_string(litres) + "L (" + std::to_string(shown) + "%) PUMP=" + (on ? "ON" : "OFF");
        CHECK(shown == percent);
        CHECK(count(board.lines(), status) >= 1);
        CHECK(board.segments() == digits[std::min(shown / 10, 9)]);
        CHECK(board.pump() == (on ? (100 - shown) * 255 / 100 : -1));
    }
}

static void pump_remembers_between_20_and_80() {
    Board board(hex, 50);
    const auto running_at = [&board](int percent) {
        board.level(percent);
        board.run_ms(510);
        return board.pump() != -1;
    };
    CHECK(!running_at(50));
    CHECK(!running_at(20));
    CHECK(running_at(19));
    CHECK(running_at(20));
    CHECK(running_at(50));
    CHECK(running_at(80));
    CHECK(!running_at(81));
    CHECK(!running_at(80));
    CHECK(!running_at(20));
}

static void alarm_flashes_twice_a_second() {
    Board board(hex, 5);
    board.wait([&] { return board.alarm(); }, 1000);
    const double on = board.wait([&] { return !board.alarm(); }, 1000);
    const double off = board.wait([&] { return board.alarm(); }, 1000);
    std::printf("  alarm: on %.2f ms, off %.2f ms\n", on, off);
    CHECK(std::fabs(on + off - 500) < 1);
    CHECK(std::fabs(on - off) < 1);

    board.level(10);
    board.run_ms(510);
    CHECK(!board.alarm());
    CHECK(board.wait([&] { return board.alarm(); }, 1000) >= 1000);
    board.level(9);
    CHECK(board.wait([&] { return board.alarm(); }, 1000) < 1000);
}

static void alarm_stays_silent_until_the_tank_is_safe() {
    Board board(hex, 5);
    board.wait([&] { return board.alarm(); }, 1000);
    board.button(Board::alarm_button, true);
    const double off = board.wait([&] { return !board.alarm(); }, 1000);
    std::printf("  alarm off %.3f ms after the press\n", off);
    CHECK(off < 1);
    board.button(Board::alarm_button, false);

    board.level(9);
    CHECK(board.wait([&] { return board.alarm(); }, 3000) >= 3000);
    board.level(10);
    board.run_ms(510);
    board.level(5);
    CHECK(board.wait([&] { return board.alarm(); }, 1000) < 1000);
}

static void silence_with_no_alarm_does_nothing() {
    Board board(hex, 50);
    board.run_ms(100);
    board.press(Board::alarm_button);
    board.level(5);
    CHECK(board.wait([&] { return board.alarm(); }, 1000) < 1000);
}

// the length has to hold wherever the press lands between two ticks
static void pump_test_lasts_five_seconds() {
    double shortest = 1e9, longest = 0;
    for (int delay = 0; delay < 250; delay += 25) {
        Board board(hex, 50);
        board.run_ms(100 + delay);
        board.button(Board::test_button, true);
        board.wait([&] { return board.pump() == 255; }, 1000);
        const double length = board.wait([&] { return board.pump() != 255; }, 6000);
        CHECK(board.pump() == -1);
        shortest = std::min(shortest, length);
        longest = std::max(longest, length);
    }
    std::printf("  pump test: %.3f to %.3f s\n", shortest / 1000, longest / 1000);
    CHECK(shortest >= 5000);
    CHECK(longest <= 5251);
}

static void pump_test_hands_back_to_the_level() {
    Board board(hex, 50);
    board.run_ms(100);
    board.press(Board::test_button);
    board.level(15);
    board.run_ms(5500);
    CHECK(board.pump() == (100 - 15) * 255 / 100);
}

static void bounce_and_second_presses_do_not_stretch_it() {
    Board board(hex, 50);
    board.run_ms(100);
    const double begin = board.now();
    for (int i = 0; i < 6; i++) {            // a press that bounces for 6 ms
        board.button(Board::test_button, i % 2 == 0);
        board.run_ms(1);
    }
    board.button(Board::test_button, true);
    board.run_ms(2000);
    board.button(Board::test_button, false); // the release bounces as well
    board.run_ms(1);
    board.press(Board::test_button);
    board.type('T');
    board.wait([&] { return board.pump() != 255; }, 6000);
    const double length = board.now() - begin;
    CHECK(length >= 5000 && length <= 5251);
    CHECK(board.wait([&] { return board.pump() == 255; }, 1000) >= 1000);
}

static void pc_commands() {
    Board board(hex, 60);
    board.run_ms(100);
    board.lines();
    board.type('x');
    board.run_ms(60);
    CHECK(board.lines() == std::vector<std::string>{"Command=x"});
    CHECK(board.pump() == -1);

    board.type('\r');
    board.run_ms(60);
    CHECK(board.lines().empty());

    board.type('?');
    board.run_ms(60);
    CHECK((board.lines() == std::vector<std::string>{"Command=?", "TANK L=300L (60%) PUMP=OFF"}));

    board.type('T');
    board.run_ms(60);
    CHECK(board.lines() == std::vector<std::string>{"Command=T"});
    CHECK(board.pump() == 255);
    board.type('?');
    board.run_ms(60);
    CHECK(count(board.lines(), "TANK L=300L (60%) PUMP=ON") == 1);
}

static void status_every_two_seconds() {
    Board board(hex, 50);
    board.run_ms(20100);
    const auto &times = board.line_times();
    CHECK(times.size() == 11);
    for (size_t i = 2; i < times.size(); i++) {
        CHECK(std::fabs(times[i] - times[i - 1] - 2000) < 1);
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        std::printf("usage: test_board firmware.hex\n");
        return 2;
    }
    hex = argv[1];
    starts_with_everything_right();
    every_percent_is_right();
    pump_remembers_between_20_and_80();
    alarm_flashes_twice_a_second();
    alarm_stays_silent_until_the_tank_is_safe();
    silence_with_no_alarm_does_nothing();
    pump_test_lasts_five_seconds();
    pump_test_hands_back_to_the_level();
    bounce_and_second_presses_do_not_stretch_it();
    pc_commands();
    status_every_two_seconds();
    return report("board");
}
