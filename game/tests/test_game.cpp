// Sanity tests for the pure game logic. Build and run with the CMake target paperstest,
// or directly: g++ -std=c++17 -O2 -Wall -Wextra -Werror -I papers360 papers360/game/tests/test_game.cpp
//             papers360/game/game.cpp papers360/game/content.cpp -o test_game
#include "game/content.h"
#include "game/game.h"

#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool condition, const std::string& what) {
    if (condition) return;
    ++failures;
    std::printf("FAIL: %s\n", what.c_str());
}

bool has_violation_containing(const game::Verdict& v, const char* needle) {
    for (const std::string& s : v.violations) {
        if (s.find(needle) != std::string::npos) return true;
    }
    return false;
}

void test_content_and_rulebook() {
    const std::vector<game::DayDef> days = game::make_days();
    check(days.size() == 2, "two days defined");

    // Expected verdicts, written out by hand from the rulebook (independent of evaluate()).
    // Day 1: Anna (ok), Tomasz (ok, permit), Elena (Ostmark), Marek N. (no permit),
    //        Ivana (expired passport), Jonas (ok).
    const std::vector<game::Decision> day1 = {
        game::Decision::Approve, game::Decision::Approve, game::Decision::Deny,
        game::Decision::Deny, game::Decision::Deny, game::Decision::Approve,
    };
    check(days[0].entrants.size() == day1.size(), "day 1 entrant count");
    for (std::size_t i = 0; i < days[0].entrants.size() && i < day1.size(); ++i) {
        const game::Verdict v = game::evaluate(days[0], days[0].entrants[i]);
        check(v.correct == day1[i], "day 1 entrant " + std::to_string(i + 1) + " verdict");
    }

    // Day 1 specific reasons.
    const auto& d1 = days[0];
    check(has_violation_containing(game::evaluate(d1, d1.entrants[2]), "Ostmark"),
          "day1 Elena: country not admitted");
    check(has_violation_containing(game::evaluate(d1, d1.entrants[3]), "Work permit missing"),
          "day1 Marek N.: missing work permit");
    check(has_violation_containing(game::evaluate(d1, d1.entrants[4]), "expired"),
          "day1 Ivana: expired passport");
    check(game::evaluate(d1, d1.entrants[1]).violations.empty(),
          "day1 Tomasz: valid worker");

    // Day 2: Anna (ok), Tomasz (no ticket), Jonas (Port Alma), Klara (ok),
    //        Marek N. (ticket name mismatch), Dario (ok).
    const std::vector<game::Decision> day2 = {
        game::Decision::Approve, game::Decision::Deny, game::Decision::Deny,
        game::Decision::Approve, game::Decision::Deny, game::Decision::Approve,
    };
    check(days[1].entrants.size() == day2.size(), "day 2 entrant count");
    for (std::size_t i = 0; i < days[1].entrants.size() && i < day2.size(); ++i) {
        const game::Verdict v = game::evaluate(days[1], days[1].entrants[i]);
        check(v.correct == day2[i], "day 2 entrant " + std::to_string(i + 1) + " verdict");
    }

    const auto& d2 = days[1];
    check(has_violation_containing(game::evaluate(d2, d2.entrants[1]), "Entry ticket required"),
          "day2 Tomasz: missing ticket");
    check(has_violation_containing(game::evaluate(d2, d2.entrants[2]), "Port Alma"),
          "day2 Jonas: banned city of issue");
    {
        const game::Verdict v = game::evaluate(d2, d2.entrants[4]);
        check(v.violations.size() == 1 && has_violation_containing(v, "Name mismatch on entry ticket"),
              "day2 Marek N.: single name mismatch on ticket");
    }
    check(game::evaluate(d2, d2.entrants[0]).violations.empty(), "day2 Anna: valid docs");
    check(game::evaluate(d2, d2.entrants[5]).violations.empty(), "day2 Dario: valid docs");
}

void test_flow_and_scoring() {
    game::Game g(game::make_days());
    check(g.phase() == game::Phase::DayIntro, "starts at DayIntro");
    check(g.current() == nullptr, "no current entrant at DayIntro");

    // Cannot stamp or advance before starting the shift.
    g.stamp(game::Decision::Approve);
    check(g.phase() == game::Phase::DayIntro, "stamp ignored at DayIntro");
    g.advance();
    check(g.phase() == game::Phase::DayIntro, "advance ignored at DayIntro");

    g.begin_day();
    check(g.phase() == game::Phase::Inspection, "begin_day enters Inspection");
    check(g.time_left() == 150.0f, "shift clock starts at 150s");

    // Day 1, entrant 1 (Anna): approve -> correct, +10.
    g.stamp(game::Decision::Approve);
    check(g.phase() == game::Phase::Feedback, "stamp enters Feedback");
    check(g.last_outcome().is_correct && g.last_outcome().credits_delta == 10, "correct approve gives +10");
    check(g.credits() == 10, "credits 10");
    g.advance();
    check(g.phase() == game::Phase::Inspection && g.entrant_index() == 1, "advance to entrant 2");

    // Day 1, entrant 2 (Tomasz): deny wrongly -> mistake, -5.
    g.stamp(game::Decision::Deny);
    check(!g.last_outcome().is_correct && g.last_outcome().credits_delta == -5, "wrong deny gives -5");
    check(g.last_outcome().correct == game::Decision::Approve, "outcome records correct decision");
    check(g.credits() == 5, "credits 10 - 5 = 5");
    g.advance();

    // Finish the day with the remaining hand-written answers.
    const game::Decision rest[] = {
        game::Decision::Deny,    // Elena
        game::Decision::Deny,    // Marek N.
        game::Decision::Deny,    // Ivana
        game::Decision::Approve, // Jonas
    };
    for (game::Decision d : rest) {
        g.stamp(d);
        g.advance();
    }
    check(g.phase() == game::Phase::DayEnd, "day ends after last entrant");
    check(g.day_stats().processed == 6 && g.day_stats().correct == 5 && g.day_stats().wrong == 1,
          "day 1 stats");
    check(g.day_stats().credits_earned == 10 - 5 + 10 + 10 + 10 + 10, "day 1 credits delta");
    check(g.total_stats().processed == 6, "total stats processed");

    // Next day.
    g.advance();
    check(g.phase() == game::Phase::DayIntro && g.day_index() == 1, "advance to day 2 intro");
    check(g.day_stats().processed == 0, "day stats reset on new day");
    g.begin_day();
    check(g.phase() == game::Phase::Inspection && g.time_left() == 150.0f, "day 2 inspection");
    check(g.entrant_index() == 0 && g.current() != nullptr && g.current()->name == "Anna Kovalenko",
          "day 2 starts with Anna");

    // Time runs out mid-shift -> DayEnd.
    g.tick(100.0f);
    check(g.phase() == game::Phase::Inspection && g.time_left() == 50.0f, "tick counts down");
    g.tick(60.0f);
    check(g.phase() == game::Phase::DayEnd && g.time_left() == 0.0f, "clock zero ends the day");
    g.tick(10.0f);
    check(g.phase() == game::Phase::DayEnd, "tick ignored at DayEnd");

    // Day 2 skipped by timeout -> Finished.
    g.advance();
    check(g.phase() == game::Phase::Finished, "after last day comes Finished");

    // Restart resets everything.
    g.restart();
    check(g.phase() == game::Phase::DayIntro && g.day_index() == 0 && g.credits() == 0,
          "restart resets state");
    check(g.total_stats().processed == 0, "restart resets stats");
}

void test_credits_floor() {
    game::Game g(game::make_days());
    g.begin_day();
    // Entrant 1 (Anna) should be approved; deny her -> -5 from 0 credits, clamped at 0.
    g.stamp(game::Decision::Deny);
    check(!g.last_outcome().is_correct, "wrong deny detected");
    check(g.credits() == 0, "credits never go below zero");
    check(g.day_stats().credits_earned == -5, "raw delta still recorded in stats");
}

}  // namespace

int main() {
    test_content_and_rulebook();
    test_flow_and_scoring();
    test_credits_floor();
    if (failures == 0) {
        std::printf("All game logic tests passed.\n");
        return 0;
    }
    std::printf("%d check(s) failed.\n", failures);
    return 1;
}
