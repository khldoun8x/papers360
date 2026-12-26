// Papers360 prototype content: two shifts, six entrants each.
// The setting and characters here are original placeholders - replace freely.
#include "game/content.h"

#include <utility>

namespace game {

namespace {

Document make_passport(const char* country, const char* city, const char* holder,
                       Date issued, Date expires) {
    Document d;
    d.type = DocType::Passport;
    d.country = country;
    d.city = city;
    d.holder = holder;
    d.issued = issued;
    d.expires = expires;
    d.has_expiry = true;
    return d;
}

Document make_permit(const char* holder, Date expires, const char* field) {
    Document d;
    d.type = DocType::WorkPermit;
    d.holder = holder;
    d.expires = expires;
    d.has_expiry = true;
    d.note = field;
    return d;
}

Document make_ticket(const char* holder, Date expires, const char* ticket_class) {
    Document d;
    d.type = DocType::EntryTicket;
    d.holder = holder;
    d.expires = expires;
    d.has_expiry = true;
    d.note = ticket_class;
    return d;
}

Entrant entrant(const char* name, const char* country, Purpose purpose,
                const char* dialogue, std::vector<Document> docs) {
    Entrant e;
    e.name = name;
    e.country = country;
    e.purpose = purpose;
    e.dialogue = dialogue;
    e.docs = std::move(docs);
    return e;
}

Rule rule(RuleId id, const char* text) {
    Rule r;
    r.id = id;
    r.text = text;
    return r;
}

const char* const kPassportRequired = "Every entrant must present a passport.";
const char* const kPassportNotExpired = "A passport that expired before today must be refused.";
const char* const kCountryAdmitted = "Only citizens of Vespera and Marek may enter.";
const char* const kWorkPermitRequired =
    "Workers must present a valid work permit in the name on their passport.";

DayDef make_day_one() {
    DayDef day;
    day.day_number = 1;
    day.date = Date{1982, 3, 15};
    day.shift_seconds = 150.0f;
    day.admitted_countries = {"Vespera", "Marek"};
    day.rules = {
        rule(RuleId::PassportRequired, kPassportRequired),
        rule(RuleId::PassportNotExpired, kPassportNotExpired),
        rule(RuleId::CountryAdmitted, kCountryAdmitted),
        rule(RuleId::WorkPermitRequired, kWorkPermitRequired),
    };
    day.entrants = {
        entrant("Anna Kovalenko", "Marek", Purpose::Visit,
                "Just visiting my sister in Lira.",
                {make_passport("Marek", "Lira", "Anna Kovalenko",
                               Date{1979, 4, 2}, Date{1984, 4, 2})}),
        entrant("Tomasz Wilk", "Marek", Purpose::Work,
                "I have a job at the Lira factory.",
                {make_passport("Marek", "Lira", "Tomasz Wilk",
                               Date{1980, 6, 15}, Date{1985, 1, 10}),
                 make_permit("Tomasz Wilk", Date{1983, 1, 1}, "Factory work")}),
        entrant("Elena Voss", "Ostmark", Purpose::Visit,
                "I am here for the harvest festival.",
                {make_passport("Ostmark", "Grenz", "Elena Voss",
                               Date{1981, 3, 3}, Date{1986, 6, 30})}),
        entrant("Marek Novak", "Vespera", Purpose::Work,
                "The factory hired me last week.",
                {make_passport("Vespera", "Kesta", "Marek Novak",
                               Date{1980, 10, 10}, Date{1984, 11, 20})}),
        entrant("Ivana Petrov", "Marek", Purpose::Visit,
                "A short holiday, nothing more.",
                {make_passport("Marek", "Lira", "Ivana Petrov",
                               Date{1974, 1, 5}, Date{1982, 2, 1})}),
        entrant("Jonas Reiter", "Vespera", Purpose::Visit,
                "I want to see the museums.",
                {make_passport("Vespera", "Kesta", "Jonas Reiter",
                               Date{1980, 9, 9}, Date{1985, 9, 9})}),
    };
    return day;
}

DayDef make_day_two() {
    DayDef day;
    day.day_number = 2;
    day.date = Date{1982, 3, 16};
    day.shift_seconds = 150.0f;
    day.admitted_countries = {"Vespera", "Marek"};
    day.ticket_countries = {"Marek"};
    day.banned_cities = {"Port Alma"};
    day.rules = {
        rule(RuleId::PassportRequired, kPassportRequired),
        rule(RuleId::PassportNotExpired, kPassportNotExpired),
        rule(RuleId::CountryAdmitted, kCountryAdmitted),
        rule(RuleId::WorkPermitRequired, kWorkPermitRequired),
        rule(RuleId::EntryTicketRequired,
             "Citizens of Marek must also present a valid entry ticket."),
        rule(RuleId::CityOfIssueNotBanned,
             "Passports issued in Port Alma are not accepted."),
        rule(RuleId::NameConsistent,
             "The name on every document must match the passport."),
    };
    day.entrants = {
        entrant("Anna Kovalenko", "Marek", Purpose::Visit,
                "Back again. My sister is waiting.",
                {make_passport("Marek", "Lira", "Anna Kovalenko",
                               Date{1979, 4, 2}, Date{1984, 4, 2}),
                 make_ticket("Anna Kovalenko", Date{1982, 3, 20}, "One-way")}),
        entrant("Tomasz Wilk", "Marek", Purpose::Work,
                "The factory wants me back.",
                {make_passport("Marek", "Lira", "Tomasz Wilk",
                               Date{1980, 6, 15}, Date{1985, 1, 10}),
                 make_permit("Tomasz Wilk", Date{1983, 1, 1}, "Factory work")}),
        entrant("Jonas Reiter", "Vespera", Purpose::Visit,
                "Just the museums again.",
                {make_passport("Vespera", "Port Alma", "Jonas Reiter",
                               Date{1980, 9, 9}, Date{1985, 9, 9})}),
        entrant("Klara Brandt", "Vespera", Purpose::Visit,
                "I am visiting my brother.",
                {make_passport("Vespera", "Lira", "Klara Brandt",
                               Date{1981, 7, 7}, Date{1984, 8, 8})}),
        entrant("Marek Novak", "Marek", Purpose::Work,
                "I have a permit and my ticket.",
                {make_passport("Marek", "Lira", "Marek Novak",
                               Date{1980, 2, 11}, Date{1984, 11, 20}),
                 make_permit("Marek Novak", Date{1983, 5, 1}, "Dock work"),
                 make_ticket("M. Novak", Date{1982, 3, 18}, "One-way")}),
        entrant("Dario Costa", "Marek", Purpose::Visit,
                "Here to sell ceramics.",
                {make_passport("Marek", "Lira", "Dario Costa",
                               Date{1981, 2, 2}, Date{1986, 2, 2}),
                 make_ticket("Dario Costa", Date{1982, 3, 18}, "One-way")}),
    };
    return day;
}

}  // namespace

std::vector<DayDef> make_days() {
    return {make_day_one(), make_day_two()};
}

}  // namespace game
