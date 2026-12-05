// A player's new rule while they build it, step by step:
//   1 what happens: hide, show (on the levels chosen), always show (every level);
//   2 what kind of item: white and superior bases, magic, rare, unique (Ancient Coupons with them), set, other
//     (runes, gems, potions, ...);
//   3 which ones: bases (and their tiers, Mythicals with / without / only, white or superior, the superior or magic
//     bonuses they can roll), or the unique and set items themselves;
//   4 the filter levels (not for always show);
//   5 the look when it shows: border, background, name colour, light beam, drop sound, chat line.
// ToRules writes the loot filter rules (one, or two when uniques and coupons are picked together: a rule's conditions
// all have to hold, and the two are told apart differently); FromRule reads one back to change it; FromItem starts
// from an item the player pointed at.
//
// Standard C++ (tested on Linux with the mod's data).
#pragma once

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "changes.h"
#include "gamedata.h"
#include "json.h"

namespace esrfe::ui {

// Style: only its look and name, neither shows nor hides (a filter rule being edited that does neither).
enum class DraftAction { None, Hide, Show, AlwaysShow, Style };
enum class ItemKind { None, Base, Magic, Rare, Unique, Set, Other };

struct Rgb {
    int r = 0, g = 0, b = 0;
    friend auto operator==(const Rgb&, const Rgb&) -> bool = default;
};

// Colours offered as swatches (border, background, beam); any other colour comes from the colour picker.
struct NamedColor {
    const char* english;
    Rgb rgb;
};
auto Swatches() -> const std::vector<NamedColor>&;

// The game's own name colours (ÿc codes), the only ones a name can have.
struct NameColor {
    const char* english;
    char code;  // after "ÿc"
    Rgb rgb;    // as drawn, for the preview
};
auto NameColors() -> const std::vector<NameColor>&;

struct Look {
    std::optional<Rgb> border;
    std::optional<Rgb> background;
    int nameColor = -1;  // NameColors index, -1: the game's colour for the item
    bool beam = false;
    Rgb beamColor{255, 200, 0};
    std::string sound;   // a file of the filter's sounds folder, "" for none
    bool chat = false;
    std::string chatText = "{name}";  // {name}: the item's name
    int chatColor = 4;   // NameColors index
    std::string icon;    // a minimap icon: a .sprite of the filter's icons folder (without .sprite), "" for none
    int iconSize = 27;   // its size on the minimap, in pixels (the loot filter takes 4-256)
    // A shared style of the filter this look uses ("" none), written as useStyle, and that style's keys. The look's
    // fields are the whole look (the style's parts and the rule's own); only what differs from the style is written.
    std::string style;
    document::Value styleKeys;
    [[nodiscard]] auto Any() const -> bool {
        return border || background || nameColor >= 0 || beam || !sound.empty() || chat || !icon.empty();
    }
    friend auto operator==(const Look&, const Look&) -> bool = default;
};

// The five act towns (levels.txt ids). A player's hide rule always leaves them alone ("excludeAreas"), as the
// filters' do: in town every item is shown.
inline const std::vector<std::int64_t>& TownAreas() {
    static const std::vector<std::int64_t> towns{1, 40, 75, 103, 109};
    return towns;
}

struct StatPick {
    int stat = -1;
    int param = 0;
    int atLeast = 0;
};

struct RuleDraft {
    DraftAction action = DraftAction::None;
    ItemKind kind = ItemKind::None;
    std::vector<std::string> bases;      // Base, Magic, Rare, Other: base codes
    std::vector<std::string> types;      // ... or item types (itemTypes: "weap", "armo"), in place of bases
    bool every = false;                  // ... or every item of the kind (Magic, Rare, Unique, Set: the quality alone)
    std::set<gamedata::Tier> tiers;      // empty: every tier
    enum class Mythicals { Include, Leave, Only } mythical = Mythicals::Include;
    std::set<int> baseQualities;         // Base: 2 white, 3 superior; empty: both
    std::vector<int> uniques;            // Unique: uniqueitems rows
    std::vector<std::string> coupons;    // Unique: Ancient Coupon codes
    std::vector<int> setItems;           // Set: setitems rows
    enum class Ethereal { Either, Only, Not } ethereal = Ethereal::Either;  // weapons and armor ("isEthereal")
    std::vector<StatPick> stats;         // superior-only bases, or magic items
    std::vector<std::int64_t> levels;    // empty: every level (always show: always)
    Look look;
    // Editing a rule of the filter (EditFromRule): the rule as it was, and what the steps made of it before any
    // change. A part the player leaves alone keeps the rule's own text, even what the steps cannot show.
    bool replacing = false;
    document::Value original;
    document::Value baseline;
};

auto KindChoices() -> const std::vector<std::pair<ItemKind, const char*>>&;

// An Ancient Coupon: a misc item named "(<base>, <unique>)\nAncient Coupon", counted as unique, tiered by its base.
struct Coupon {
    std::string code;
    std::string base;    // the base's code, "" when its name is not a base's
    gamedata::Tier tier = gamedata::Tier::None;
};
auto Coupons(const gamedata::GameData& game) -> const std::vector<Coupon>&;
auto IsCoupon(const gamedata::GameData& game, const std::string& code) -> bool;

// The bases a kind lists (the items step): weapons and armor for white and superior, everything that comes magic or
// rare for those, runes / gems / potions / keys and the like for other.
auto KindAllows(ItemKind kind, const gamedata::GameData& game, const gamedata::Base& base) -> bool;

// An ESR rune's colour, the colour its name is shown in ('0' white, '1' red, '9' yellow, '8' orange, '2' green,
// '4' gold, ';' purple, 'N' turquoise): 0 for a classic rune (El to Zod, no colour) or anything not a rune.
auto RuneColor(const gamedata::GameData& game, const std::string& code) -> char;
// "White", "Red", ... for a RuneColor; "Elemental" for the turquoise runes, ESR's Elemental Runes (English: the UI
// translates it where it is shown).
auto RuneColorName(char color) -> std::string;

// The tier a unique or set item has through its base (None for rings, amulets, charms, jewels).
auto TierOfUnique(const gamedata::GameData& game, const std::string& baseCode) -> gamedata::Tier;

// A stat the chosen items can roll, for the bonuses.
struct StatOption {
    int stat = -1;
    int param = 0;
    int min = 0;  // what "at least" can be (above 0)
    int max = 0;
    std::string label;  // "+4 to Teleport" (at the highest roll), plain text
};

struct DraftOffer {
    std::set<gamedata::Tier> tierChoices;  // the tiers among the chosen bases
    bool tiers = false;      // something to choose (two tiers, or a Mythical among them)
    bool mythicals = false;
    bool qualities = false;  // white and superior: which of the two
    bool ethereal = false;   // weapons or armor among the items: ethereal or not can be chosen
    bool statsPossible = false;
    std::string statsWhy;    // English, when not
    std::vector<StatOption> stats;
};

auto ChosenBases(const RuleDraft& draft, const gamedata::GameData& game) -> std::vector<std::string>;
auto Offer(const RuleDraft& draft, const gamedata::GameData& game) -> DraftOffer;
// Drops choices the items no longer allow, and what the kind does not use.
void Tidy(RuleDraft& draft, const gamedata::GameData& game);

// Hide and plain show rules go "top"; a shown rule with a look goes "end" with keepShown (its colours last, never
// hidden). The title is "<summary> | <action>"; the session puts the U### id in front.
auto ToRules(const RuleDraft& draft, const gamedata::GameData& game, const std::string& summary) -> std::vector<edit::OwnRule>;
// styles: the filter's shared styles, to show a rule's useStyle as part of its look (else only its own keys).
auto FromRule(const document::Value& rule, const gamedata::GameData& game, RuleDraft& out,
              const std::vector<document::Style>* styles = nullptr) -> bool;

// The look in a rule's or a style's keys (labelBorder, labelBackground, namePrefix, droplight, sound, icon,
// chatMessage), and back.
auto LookFrom(const document::Value& keys) -> Look;
auto LookValue(const Look& look) -> document::Value;  // every part as the rule's own (no useStyle)
// The parts a shared style is made of (border, background, light, sound, icon), as a style's keys.
auto StyleValue(const Look& look) -> document::Value;
// Uses a shared style: its parts replace the look's (border, background, light, sound and icon; name colour and chat
// line only when the style has them); the rest of the look stays.
void TakeStyle(Look& look, const std::string& name, const document::Value& keys);
// Whether the look still uses its style: it has every part the style sets. A part turned off (a style's sound set
// to none) cannot be written on top of a style, so the rule then gets the whole look as its own, without useStyle.
auto StyleKept(const Look& look) -> bool;
// Whether a rule changes how items look (its own look keys, or a shared style).
auto HasStyle(const document::Value& rule) -> bool;

// Any rule of the filter, for the steps: false when the steps cannot tell which items it is for. The copy it makes
// (EditedRule) keeps every part of the rule the player did not change, word for word.
auto EditFromRule(const document::Value& rule, const gamedata::GameData& game, RuleDraft& out,
                  const std::vector<document::Style>* styles = nullptr) -> bool;
// The copy: the rule's text where the player changed nothing, the steps' where they did. Its place is "" (after the
// rule it replaces, set by the caller), never kept shown by a companion.
auto EditedRule(const RuleDraft& draft, const gamedata::GameData& game, const std::string& summary) -> edit::OwnRule;
// The parts of the rule the steps cannot show (kept as written unless changed): its keys.
auto KeptParts(const RuleDraft& draft) -> std::vector<std::string>;

struct ItemStat {
    int stat = -1;
    int param = 0;
    int value = 0;
};
// The item the player points at: its kind, the item itself (base, unique, set item, coupon) and for superior and
// magic items the bonuses it has, ticked at its values.
auto FromItem(const std::string& code, int quality, int uniqueOrSetId, const std::vector<ItemStat>& stats,
              const gamedata::GameData& game) -> RuleDraft;

// The player can finish: an action, a kind, and at least one item.
auto Complete(const RuleDraft& draft) -> bool;
auto PickCount(const RuleDraft& draft) -> std::size_t;

}  // namespace esrfe::ui
