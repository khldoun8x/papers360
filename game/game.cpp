#include "game/game.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <tuple>
#include <utility>

namespace game {

bool operator<(const Date& a, const Date& b) {
    return std::tie(a.year, a.month, a.day) < std::tie(b.year, b.month, b.day);
}

bool operator==(const Date& a, const Date& b) {
    return std::tie(a.year, a.month, a.day) == std::tie(b.year, b.month, b.day);
}

std::string format_date(const Date& d) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", d.year, d.month, d.day);
    return std::string(buf);
}

const char* doc_type_name(DocType type) {
    switch (type) {
    case DocType::Passport: return "Passport";
    case DocType::WorkPermit: return "Work permit";
    case DocType::EntryTicket: return "Entry ticket";
    case DocType::IdCard: return "ID card";
    }
    return "Document";
}

const char* purpose_name(Purpose purpose) {
    switch (purpose) {
    case Purpose::Visit: return "Visit";
    case Purpose::Work: return "Work";
    case Purpose::Transit: return "Transit";
    }
    return "Visit";
}

const char* decision_name(Decision decision) {
    switch (decision) {
    case Decision::None: return "None";
    case Decision::Approve: return "Approve";
    case Decision::Deny: return "Deny";
    }
    return "None";
}

namespace {

const Document* find_doc(const Entrant& entrant, DocType type) {
    for (const Document& d : entrant.docs) {
        if (d.type == type) return &d;
    }
    return nullptr;
}

bool contains(const std::vector<std::string>& list, const std::string& value) {
    return std::find(list.begin(), list.end(), value) != list.end();
}

std::string lower_first(const char* text) {
    std::string s(text);
    if (!s.empty()) s[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[0])));
    return s;
}

}  // namespace

Verdict evaluate(const DayDef& day, const Entrant& entrant) {
    Verdict v;
    const Document* passport = find_doc(entrant, DocType::Passport);

    for (const Rule& rule : day.rules) {
        switch (rule.id) {
        case RuleId::PassportRequired:
            if (!passport) v.violations.push_back("No passport presented.");
            break;

        case RuleId::PassportNotExpired:
            if (passport && passport->has_expiry && passport->expires < day.date)
                v.violations.push_back("Passport expired on " + format_date(passport->expires) + ".");
            break;

        case RuleId::CountryAdmitted: {
            const std::string& country = passport ? passport->country : entrant.country;
            if (!contains(day.admitted_countries, country))
                v.violations.push_back("Country not admitted: " +
                                       (country.empty() ? std::string("unknown") : country) + ".");
            break;
        }

        case RuleId::WorkPermitRequired:
            if (entrant.purpose == Purpose::Work) {
                const Document* permit = find_doc(entrant, DocType::WorkPermit);
                const std::string& passport_name = passport ? passport->holder : entrant.name;
                if (!permit) {
                    v.violations.push_back("Work permit missing.");
                } else if (permit->holder != passport_name) {
                    v.violations.push_back("Work permit belongs to someone else: " + permit->holder + ".");
                } else if (permit->has_expiry && permit->expires < day.date) {
                    v.violations.push_back("Work permit expired on " + format_date(permit->expires) + ".");
                }
            }
            break;

        case RuleId::EntryTicketRequired:
            if (contains(day.ticket_countries, entrant.country)) {
                const Document* ticket = find_doc(entrant, DocType::EntryTicket);
                if (!ticket)
                    v.violations.push_back("Entry ticket required for citizens of " + entrant.country + ".");
                else if (ticket->has_expiry && ticket->expires < day.date)
                    v.violations.push_back("Entry ticket expired on " + format_date(ticket->expires) + ".");
            }
            break;

        case RuleId::CityOfIssueNotBanned:
            if (passport && contains(day.banned_cities, passport->city))
                v.violations.push_back("Passport issued in " + passport->city + " is not accepted.");
            break;

        case RuleId::NameConsistent:
            if (passport) {
                for (const Document& d : entrant.docs) {
                    if (d.type != DocType::Passport && d.holder != passport->holder)
                        v.violations.push_back("Name mismatch on " + lower_first(doc_type_name(d.type)) + ": " +
                                               d.holder + ".");
                }
            }
            break;
        }
    }

    v.correct = v.violations.empty() ? Decision::Approve : Decision::Deny;
    return v;
}

Game::Game(std::vector<DayDef> days) : days_(std::move(days)) {
    restart();
}

void Game::restart() {
    phase_ = days_.empty() ? Phase::Finished : Phase::DayIntro;
    day_index_ = 0;
    entrant_index_ = 0;
    time_left_ = 0.0f;
    credits_ = 0;
    day_stats_ = Stats{};
    total_stats_ = Stats{};
    last_outcome_ = Outcome{};
}

const Entrant* Game::current() const {
    if (phase_ != Phase::Inspection && phase_ != Phase::Feedback) return nullptr;
    if (days_.empty() || day_index_ < 0 || day_index_ >= static_cast<int>(days_.size())) return nullptr;
    const auto& list = day().entrants;
    if (entrant_index_ < 0 || entrant_index_ >= static_cast<int>(list.size())) return nullptr;
    return &list[static_cast<std::size_t>(entrant_index_)];
}

float Game::shift_fraction() const {
    const float total = day().shift_seconds;
    if (total <= 0.0f) return 0.0f;
    return std::clamp(time_left_ / total, 0.0f, 1.0f);
}

void Game::begin_day() {
    if (phase_ != Phase::DayIntro) return;
    entrant_index_ = 0;
    time_left_ = day().shift_seconds;
    day_stats_ = Stats{};
    phase_ = Phase::Inspection;
}

void Game::tick(float dt) {
    if (phase_ != Phase::Inspection || dt <= 0.0f) return;
    time_left_ -= dt;
    if (time_left_ <= 0.0f) {
        time_left_ = 0.0f;
        phase_ = Phase::DayEnd;
    }
}

void Game::stamp(Decision decision) {
    if (phase_ != Phase::Inspection || decision == Decision::None) return;
    const Entrant* entrant = current();
    if (!entrant) return;

    const Verdict verdict = evaluate(day(), *entrant);

    Outcome out;
    out.given = decision;
    out.correct = verdict.correct;
    out.is_correct = decision == verdict.correct;
    out.violations = verdict.violations;
    out.credits_delta = out.is_correct ? kCorrectCredits : kWrongCredits;

    credits_ = std::max(0, credits_ + out.credits_delta);

    for (Stats* s : {&day_stats_, &total_stats_}) {
        ++s->processed;
        if (out.is_correct) ++s->correct;
        else ++s->wrong;
        s->credits_earned += out.credits_delta;
    }

    last_outcome_ = std::move(out);
    phase_ = Phase::Feedback;
}

void Game::advance() {
    if (phase_ == Phase::Feedback) {
        if (entrant_index_ + 1 < entrant_count()) {
            ++entrant_index_;
            phase_ = Phase::Inspection;
        } else {
            phase_ = Phase::DayEnd;
        }
    } else if (phase_ == Phase::DayEnd) {
        if (day_index_ + 1 < day_count()) {
            ++day_index_;
            entrant_index_ = 0;
            time_left_ = 0.0f;
            day_stats_ = Stats{};
            phase_ = Phase::DayIntro;
        } else {
            phase_ = Phase::Finished;
        }
    }
}

}  // namespace game
