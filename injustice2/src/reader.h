// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "paged_document.h"
#include "power.h"
#include "speech_options.h"

// Turns what Injustice 2 does to its Scaleform movies (texts set, frame labels
// played) into announcements. No Windows or game code, so it can be tested alone.
//
// Nearly every screen works the same way: a clip plays "GainFocus" and the texts
// inside it are the item. The reader follows that rule; screens.cpp lists what
// does not.
namespace ija {

// Whether a field of a move list row belongs to what the row is now.
bool move_field_shown(const std::map<std::string, std::string>& labels, const std::string& path);


class Reader {
public:
    using Say = std::function<void(const std::wstring& text, bool interrupt)>;
    using Options = SpeechOptions;
    explicit Reader(Say say) : sink_(std::move(say)) {}
    void set_options(const Options& options) { options_ = options; }
    const Options& options() const { return options_; }
    // known: it is certain which fighter is the player's; online: the other one is moved by somebody else.
    void set_sides(bool known, bool online) { side_known_ = known; online_ = online; }

    void movie_opened(uintptr_t movie, const std::string& name);
    void movie_closed(uintptr_t movie);
    // `name` is the movie's name, for movies that were open before the first event.
    void text_set(uintptr_t movie, const std::string& name, const std::string& path, const std::wstring& text, uint32_t now);
    void label_played(uintptr_t movie, const std::string& name, const std::string& clip, const std::string& label, uint32_t now);
    // Any other ActionScript function; most only move things.
    void function_called(uintptr_t movie, const std::string& name, const std::string& path, const std::string& argument, uint32_t now);
    void visible_set(uintptr_t movie, const std::string& name, const std::string& clip, bool visible);
    // What the game replaced a button token by: "!1Confirm" by "A" or "vk0D_INT".
    void token_learned(const std::wstring& token, const std::wstring& shown) { tokens_[token] = shown; }
    void tick(uint32_t now);

    // A short press reads the state of the fight, or repeats the last speech elsewhere; holding it always repeats.
    void speech_button(bool down, uint32_t now);
    // Everything readable on the screen that had the focus last.
    void read_screen();
    // Tutorials only: goes through the instruction piece by piece, or reads all of it. False: no tutorial is open.
    enum class LessonMove { Previous, Next, All };
    bool lesson_command(LessonMove move);
    void cancel_speech_button() { button_used_ = true; }
    void set_position_source(std::function<std::wstring()> source) { position_ = std::move(source); }
    // Health from the game's memory: part of the fight's starting health, below 0 when unknown.
    void set_health(float player1, float player2) {
        health_[0] = player1; health_[1] = player2;
        for (int side = 0; side < 2; ++side) if (health_[side] > 0.5f) bar_empty_[side] = false;  // the second bar is in place
    }

    bool is_fighting() const { return fighting_ && !demo_; }
    bool demo() const { return demo_; }  // the fights behind the title screen
    uint32_t menus_over_fight() const { return menus_over_fight_; }
    bool in_scene() const { return clash_open_; }
    void set_button_hints(bool wanted) { button_hints_ = wanted; }
    void set_timer_calls(bool wanted) { timer_calls_ = wanted; }
    void set_single_hits(bool wanted) { single_hits_ = wanted; }
    // A hit landed on `victim` (0 left, 1 right); `damage` is the part of one life bar it took, as the game's contact function gets it.
    void contact(int victim, float damage, bool blocked, uint32_t now);
    void set_typing(bool typing) { typing_ = typing; }  // the game's own box for a name is open

private:
    struct Text { std::wstring value; uint32_t order = 0; };
    struct Due { uint32_t since = 0, last = 0; };
    struct Combo { std::wstring hits, damage; uint32_t last = 0; bool open = false; };
    struct Movie {
        std::string name;
        std::map<std::string, Text> texts;
        std::map<std::string, std::string> labels;   // last frame label of each clip, in small letters
        std::set<std::string> invisible;
        std::vector<std::string> focus;              // clips that have the focus: a page tab and a row, for example
        std::map<size_t, Due> due;                   // text groups waiting to be spoken
        std::map<std::string, std::wstring> spoken;  // group fields: what was last spoken
        std::wstring title;                          // last title spoken
        Combo combo[2];
        std::pair<float, float> scroll = {0, 0};     // the part of a long list that is on the screen, in percent
        std::wstring hint;                           // button hint under a price, said once
        std::set<std::wstring> hints;                // what buttons do and other hints, each said once
        std::map<std::string, std::wstring> settings;  // practice options as last known, see other_settings
        int first_side = 0;                          // fighter select: the side this player chose on first
        uint32_t opened = 0;                         // a page loaded earlier was opened, see page_of
        uint32_t power_since = 0;                    // an opponent's power that came on, not said yet
        bool last_bar[2] = {};                       // health display: the first of two life bars is gone
        int side = 0;                                // super meter and power display: whose it is
        PowerDisplay power;
        bool timer_matters = false;                  // a boss battle or a short limit: the timer calls are made
        uint32_t objectives_opened = 0;              // when Y opened the objectives of a multiverse
        int timer_start = -1, timer_last = -1;       // fight HUD: the round timer's first and last value
        std::set<int> timer_said;                    // the calls of this round said already
    };
    struct Pending { bool active = false, value = false; uintptr_t movie = 0; uint32_t since = 0, last = 0; std::vector<std::string> clips; std::string path; };

    Movie& movie(uintptr_t id, const std::string& name);
    // Clips around `within` are taken as visible: the cursor is in there.
    bool is_shown(const Movie& movie, const std::string& path, const std::string& within = {}) const;
    std::string item_of(const Movie& movie, const std::string& clip) const;
    std::vector<std::wstring> gear_card(const Movie& m, const std::string& card) const;
    bool is_gear_card(const Movie& m, const std::string& card) const;
    void say_cards(Movie& m, uint32_t now);
    std::wstring opponent_found(Movie& m) const;
    bool gear_slot_empty(const Movie& m, const std::string& item) const;
    void say_loadout(Movie& m);
    std::string button_line(const Movie& m) const;  // where the page has it, empty without one; button_line.cpp
    std::wstring button_hints(Movie& m);
    std::wstring panel_gear(const Movie& m, const std::string& panel) const;  // in the loadout panel of fighter select and pause
    // stats.cpp
    enum class StatsPart { WithLevel, Stats, Changed };  // Changed: only figures other than those last said
    std::wstring panel_text(const Movie& m, const std::string& path) const;
    std::wstring fighter_stats(Movie& m, const std::string& panel, StatsPart part);
    void level_label(Movie& m, const std::string& clip, const std::string& label, uint32_t now);
    void sale_label(Movie& m, const std::string& cell, const std::string& label, bool changed);
    void tick_level(Movie& m, uint32_t now);
    void tick_compare(Movie& m, uint32_t now);
    void add_details(uintptr_t id, Movie& m, std::vector<std::wstring>& parts, size_t place, uint32_t now);
    std::vector<std::wstring>* collect_ = nullptr;  // while set, say() puts its lines here instead of speaking them
    std::wstring gear_slot(const Movie& m, const std::string& item) const;
    std::vector<std::wstring> texts_under(const Movie& movie, const std::string& clip) const;
    std::vector<std::wstring> states_of(const Movie& movie, const std::string& clip) const;
    // Texts that belong to the item but stand elsewhere on the screen. `before`: spoken ahead of its own texts.
    std::vector<std::wstring> companions_of(const Movie& movie, const std::string& item, bool before) const;
    std::vector<std::wstring> leaderboard_row(const Movie& movie, const std::string& row) const;
    std::wstring position_of(const Movie& movie, const std::string& item) const;
    void focus_changed(uintptr_t id, Movie& movie, const std::string& clip, bool gained, uint32_t now);
    void announce(Movie& movie, uint32_t now, bool interrupt = true);
    void mark_groups(Movie& movie, const std::string& path, bool whole_clip, uint32_t now);
    void tick_groups(uintptr_t id, Movie& movie, uint32_t now);
    void fight_text(Movie& movie, const std::string& path, const std::wstring& value, uint32_t now);
    void round_timer(Movie& movie, const std::string& path, const std::wstring& value);
    void fight_label(Movie& movie, const std::string& clip, const std::string& label, uint32_t now);
    void power_label(Movie& movie, const std::string& clip, const std::string& label, uint32_t now);
    void tick_fight(Movie& movie, uint32_t now);
    void say_combo(Combo& combo, int side);
    std::wstring clash_buttons(const Movie& movie, int* bars = nullptr) const;
    std::wstring fight_status() const;
    int meter_bars(int player) const;
    std::wstring field(const Movie& movie, const char* fragment) const;
    void say(const std::wstring& text, bool interrupt);
    std::wstring spoken_tokens(const std::wstring& raw) const;
    // lessons.cpp
    void lesson_label(Movie& movie, const std::string& clip, const std::string& label, bool changed, uint32_t now);
    void lesson_text(Movie& movie, const std::string& path, const std::wstring& value, uint32_t now);
    void tick_lesson(Movie& movie, uint32_t now);
    std::vector<std::wstring> lesson_steps(const Movie& movie) const;
    std::vector<std::wstring> lesson_parts() const;
    std::wstring lesson_now() const;
    bool lesson_uses_select() const;
    bool in_lesson() const;
    // practice.cpp
    void practice_label(Movie& movie, const std::string& clip, const std::string& label, uint32_t now);
    std::wstring other_settings(Movie& m, const std::string& changed);
    void practice_hit(const Movie& movie, const std::string& path, const std::wstring& value, uint32_t now);
    void practice_text(const Movie& movie, const std::string& path, uint32_t now);
    void tick_practice(const Movie& movie, uint32_t now);
    std::wstring frame_data(const Movie& movie) const;
    // move_list.cpp
    std::vector<std::wstring> move_context(Movie& movie, const std::string& item);
    void tick_moves(const Movie& movie, uint32_t now);
    std::vector<std::wstring> tagged_moves() const;
    // document.cpp
    void document_text(const Movie& movie, const std::string& path, const std::wstring& raw, uint32_t now);
    void document_label(const Movie& movie, const std::string& clip, const std::string& label, bool changed, uint32_t now);
    bool document_scrolled(const Movie& movie, const std::string& method, uint32_t now);
    void tick_document(const Movie& movie, uint32_t now);
    bool read_document();
    void repeat();
    int me() const { return options_.player - 1; }

    Say sink_;
    Options options_;
    std::map<uintptr_t, Movie> movies_;
    std::map<std::wstring, std::wstring> tokens_;
    Pending pending_;
    uintptr_t last_focus_movie_ = 0;
    int last_cursor_side_ = 0;
    bool side_known_ = false, online_ = false;
    static constexpr int kLessonSteps = 5;
    struct { uint32_t steps_due = 0; std::wstring steps_said, result_text; int result = -1;
             uint32_t hint_due = 0; bool hinted = false; int place = -1; size_t places = 0; std::wstring first; } lesson_;
    struct { uint32_t due = 0; std::string panel; std::wstring before[4]; } level_;  // a new level after a fight
    struct { uint32_t due = 0; std::string side; } compare_;  // new gear opened after a fight: "gearBaseLeft"
    PagedDocument document_;
    uint32_t document_due_ = 0;
    struct { uint32_t recorder_due = 0, frames_due = 0; bool recording = false; } practice_;
    bool moves_due_ = false, typing_ = false;
    std::vector<std::string> last_clips_;  // what was last said to have the cursor
    std::wstring move_heading_;
    uint32_t box_closed_ = 0;
    uint32_t order_ = 0, item_spoken_ = 0, item_hint_ = 0;  // item_hint_: the item_spoken_ whose button was said
    bool button_hints_ = true;
    struct LastContact { int victim = -1; bool blocked = false; uint32_t time = 0; } last_contact_;  // the attack level in practice comes in the same tick
    bool boss_event_ = false;  // the multiverse event last shown is a boss battle
    bool timer_calls_ = true;  // round timer: half time, 10, 5, 3, 2, 1
    bool single_hits_ = false;  // the damage of a hit that is not part of a combo
    struct LoneHit { uint32_t since = 0, last = 0; int hits = 0; float damage = 0; };
    LoneHit lone_hit_[2];  // by victim
    std::vector<std::wstring> item_parts_;  // what was last said of the item under the cursor
    std::wstring challenges_said_;
    std::vector<std::wstring> history_;  // the last interrupting speech and what followed it
    std::function<std::wstring()> position_;
    float health_[2] = {-1, -1};
    bool bar_empty_[2] = {};  // the first bar is gone and the second has not been filled in yet
    int quarter_[2] = {4, 4};
    uint32_t quarter_since_[2] = {};
    bool demo_ = false, fighting_ = false, clash_open_ = false;
    struct { uintptr_t movie = 0; uint32_t since = 0; int row = 0; } history_edge_;  // the line that scrolled in
    uint32_t clash_due_ = 0;
    std::string clash_stage_;
    int bars_spoken_ = -1;
    uint32_t bars_due_ = 0;
    uint32_t menus_over_fight_ = 0;
    bool button_down_ = false, button_used_ = false;
    uint32_t button_since_ = 0;
};

bool is_focus_label(const std::string& label);
bool is_unfocus_label(const std::string& label);

}
