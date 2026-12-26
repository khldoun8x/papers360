// Papers360 - "Border Shift" prototype.
// Pure game logic: no rendering, no platform dependencies. Shared by the PC build and the Xbox 360 build.
#pragma once

#include <string>
#include <vector>

namespace game {

struct Date {
    int year = 1900;
    int month = 1;
    int day = 1;
};

bool operator<(const Date& a, const Date& b);
bool operator==(const Date& a, const Date& b);
std::string format_date(const Date& d);  // YYYY-MM-DD

enum class DocType { Passport, WorkPermit, EntryTicket, IdCard };
const char* doc_type_name(DocType type);

struct Document {
    DocType type = DocType::Passport;
    std::string country;   // issuing country (passport, id card)
    std::string city;      // city of issue (passport)
    std::string holder;    // full name as printed on the document
    Date issued{};
    Date expires{};
    bool has_expiry = false;
    std::string note;      // work permit: field of work; entry ticket: class
};

enum class Purpose { Visit, Work, Transit };
const char* purpose_name(Purpose purpose);

struct Entrant {
    std::string name;
    std::string country;          // citizenship claimed by the entrant
    Purpose purpose = Purpose::Visit;
    std::string dialogue;         // one line spoken at the booth
    std::vector<Document> docs;   // every document the entrant hands over
};

enum class RuleId {
    PassportRequired,
    PassportNotExpired,
    CountryAdmitted,
    WorkPermitRequired,
    EntryTicketRequired,
    CityOfIssueNotBanned,
    NameConsistent,
};

struct Rule {
    RuleId id = RuleId::PassportRequired;
    std::string text;   // shown in the rulebook
};

struct DayDef {
    int day_number = 1;
    Date date{};
    float shift_seconds = 150.0f;              // real seconds of the shift clock
    std::vector<std::string> admitted_countries;
    std::vector<std::string> ticket_countries; // citizens who need an entry ticket
    std::vector<std::string> banned_cities;    // cities whose passports are not accepted
    std::vector<Rule> rules;
    std::vector<Entrant> entrants;
};

enum class Phase { DayIntro, Inspection, Feedback, DayEnd, Finished };
enum class Decision { None, Approve, Deny };

const char* decision_name(Decision decision);

struct Verdict {
    Decision correct = Decision::Approve;
    std::vector<std::string> violations;   // empty => the entrant must be approved
};

struct Outcome {
    Decision given = Decision::None;
    Decision correct = Decision::Approve;
    bool is_correct = false;
    int credits_delta = 0;
    std::vector<std::string> violations;
};

struct Stats {
    int processed = 0;
    int correct = 0;
    int wrong = 0;
    int credits_earned = 0;   // raw sum of credits deltas
};

constexpr int kCorrectCredits = 10;
constexpr int kWrongCredits = -5;

// Applies the day's rulebook to one entrant, in rulebook order.
Verdict evaluate(const DayDef& day, const Entrant& entrant);

class Game {
public:
    explicit Game(std::vector<DayDef> days);

    void restart();

    Phase phase() const { return phase_; }
    int day_index() const { return day_index_; }
    int day_count() const { return static_cast<int>(days_.size()); }
    const DayDef& day() const { return days_[static_cast<std::size_t>(day_index_)]; }

    // Current entrant while inspecting or reading the feedback; nullptr otherwise.
    const Entrant* current() const;
    int entrant_index() const { return entrant_index_; }
    int entrant_count() const { return static_cast<int>(day().entrants.size()); }

    float time_left() const { return time_left_; }
    float shift_fraction() const;   // remaining time, 0..1

    int credits() const { return credits_; }
    const Stats& day_stats() const { return day_stats_; }
    const Stats& total_stats() const { return total_stats_; }
    const Outcome& last_outcome() const { return last_outcome_; }

    void begin_day();               // DayIntro     -> Inspection
    void tick(float dt);            // advances the shift clock while inspecting
    void stamp(Decision decision);  // Inspection   -> Feedback
    void advance();                 // Feedback     -> next entrant | DayEnd
                                    // DayEnd       -> next DayIntro | Finished

private:
    std::vector<DayDef> days_;
    Phase phase_ = Phase::DayIntro;
    int day_index_ = 0;
    int entrant_index_ = 0;
    float time_left_ = 0.0f;
    int credits_ = 0;
    Stats day_stats_{};
    Stats total_stats_{};
    Outcome last_outcome_{};
};

}  // namespace game
