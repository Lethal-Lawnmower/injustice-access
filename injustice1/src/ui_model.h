// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "paged_document.h"
#include "speech_options.h"
#include "text.h"

// Turns the game's Scaleform traffic (texts set, frame labels played) into
// announcements. Has no Windows or game dependencies, so it can be tested alone.
namespace ija {

class UiModel {
public:
    using Say = std::function<void(const std::wstring& text, bool interrupt)>;
    using Options = SpeechOptions;
    explicit UiModel(Say say) : sink_(std::move(say)) {}
    void set_options(const Options& options) { options_ = options; }

    void movie_opened(uintptr_t movie, const std::string& name);
    void movie_closed(uintptr_t movie);
    void text_set(uintptr_t movie, const std::string& path, const std::wstring& text, uint32_t now);
    void label_played(uintptr_t movie, const std::string& clip, const std::string& label, uint32_t now);
    void function_called(uintptr_t movie, const std::string& path, uint32_t now);
    // Speaks what has settled. Call regularly.
    void tick(uint32_t now);
    std::string movie_name(uintptr_t movie) const;
    // The speech button. A short press reads health, meter and time in a fight
    // and repeats the last speech elsewhere; holding it always repeats.
    void speech_button(bool down, uint32_t now);
    // Where the fighters stand, in words; asked for when the speech button is used.
    void set_position_source(std::function<std::wstring()> source) { position_ = std::move(source); }
    // A fight is running, not paused or over.
    bool is_fighting() const { return fighting_; }
    // The button was part of something else; its release says nothing.
    void cancel_speech_button() { button_used_ = true; }
    // Counts menus that opened over a fight, such as the pause menu.
    uint32_t menus_over_fight() const { return menus_over_fight_; }
    // The fighters are not under control: entrance, super move, clash, knockout, win pose.
    bool in_scene() const;
    // The fight the game plays by itself when nobody presses start.
    bool demo() const { return demo_; }
    std::string bar_frames() const;  // raw frame numbers, for the log

private:
    struct Text { std::wstring value; uint32_t changed = 0; uint32_t order = 0; };
    struct Due { uint32_t since = 0, last = 0; };
    // The betting screen of a clash. Both flags wait a moment, because the game
    // ends the betting with the same labels as a bet.
    struct Clash { bool open = false, ask = false, own_bet = false, other_bet = false, own_hit = false, other_hit = false; uint32_t last = 0; };
    struct Combo { std::wstring hits, damage; uint32_t last = 0; };
    // widgets.cpp. "due" is when something changed, 0 for nothing to say.
    struct Widgets {
        int seconds = -1;        // last value of the mission clock
        int lives[2] = {-1, -1};  // last spoken
        uint32_t timer_due = 0, lives_due = 0, result_due = 0, hits_due = 0, terms_due = 0;
        std::vector<std::wstring> hits;  // practice mode: "MID 5%"
        PagedDocument terms;
    };
    struct Movie {
        std::string name;
        Widgets widgets;
        std::map<std::string, Text> texts;
        std::map<std::string, std::string> labels;   // last frame label per clip
        std::map<std::string, std::wstring> spoken;  // group fields: what was last spoken
        std::set<std::wstring> rows_heard;           // scrolling statistics already spoken
        std::string panel;                           // side panel that has the cursor
        std::wstring context;                        // category to name before the next item
        std::wstring choice;                         // last spoken choice of a multiple-choice option
        std::map<size_t, Due> due;                   // text groups waiting to be spoken
        bool missed = false;                         // story button sequence: this round's failure was spoken
        Clash clash;
        std::map<std::string, int> frames;           // health and meter bars: last frame number
        std::vector<std::wstring> sections;          // move list: section names in order of appearance
        std::wstring section;                        // move list: where the cursor is
        std::wstring heading;                        // last title spoken with an item
        std::map<std::string, Combo> combos;         // per side of the fight display
        std::string focus;       // clip that has focus, empty when none
        int player = 0;          // grid screens: which player's cursor moved last
        bool chosen = false;     // grid screens: the last event was a choice
    };
    struct Pending {
        enum class Kind { None, Focus, Grid, Value, Popup } kind = Kind::None;
        uintptr_t movie = 0;
        uint32_t since = 0;      // first event
        uint32_t last = 0;       // latest related event
        std::string path;        // Value: the field that changed. Popup: its part of the movie
    };

    bool grid_label(uintptr_t id, Movie& movie, const std::string& clip, const std::string& label, uint32_t now);
    void announce_grid(Movie& movie);
    void announce_focus(Movie& movie, uint32_t since, uint32_t now);
    std::wstring new_section(Movie& movie) const;
    void announce_popup(Movie& movie, const std::string& part);
    std::vector<std::wstring> texts_under(const Movie& movie, const std::string& clip) const;

    void group_text_changed(Movie& movie, const std::string& path, uint32_t now);
    void group_label_played(Movie& movie, const std::string& clip, const std::string& label, bool changed, uint32_t now);
    std::vector<std::wstring> take_group(Movie& movie, size_t index, bool new_item = false);
    void tick_groups(uintptr_t id, Movie& movie, uint32_t now);
    void sequence_label(Movie& movie, const std::string& clip, const std::string& label);
    void widget_text(Movie& movie, const std::string& path, const std::wstring& value);
    void widget_label(Movie& movie, const std::string& clip, const std::string& label, uint32_t now);
    void tick_widgets(Movie& movie, uint32_t now);
    void tick_lives(Movie& movie);
    void terms_text(Movie& movie, const std::string& path, const std::wstring& raw, uint32_t now);
    bool terms_scrolled(Movie& movie, const std::string& method, uint32_t now);
    bool read_terms();
    bool card_label(Movie& movie, const std::string& clip, const std::string& label);
    static std::vector<std::wstring> card_row(const Movie& movie, int first);
    void combo_text(Movie& movie, const std::string& path, const std::wstring& value, uint32_t now);
    void meter_label(uintptr_t id, const std::string& clip, const std::string& label);
    void bar_frame(uintptr_t id, Movie& movie, const std::string& clip, int frame);
    void repeat();
    void menu_over_fight();
    void scene_label(uintptr_t id, const Movie& movie, const std::string& clip, const std::string& label, uint32_t now);
    bool scene_ = false;             // the game hid its fight display, or a clash or the win pose began
    uint32_t scene_since_ = 0;
    struct Bars { int first = 100, last = 100; };  // percent left
    Bars bars(const Movie& fight, int player) const;
    std::wstring fight_status() const;
    void say_(const std::wstring& text, bool interrupt);
    void clash_label(Movie& movie, const std::string& clip, const std::string& label, uint32_t now);
    void tick_clash(Movie& movie, uint32_t now);
    void tick_combos(Movie& movie, uint32_t now);

    Say sink_;
    std::vector<std::wstring> history_;  // the last interrupting speech and what followed it
    bool item_is_last_ = false;          // history_ starts with a focused item
    bool fighting_ = false;              // the fight display moved after the last menu focus
    bool title_ = false, demo_ = false;  // the title screen came last; this fight followed it
    std::function<std::wstring()> position_;
    bool button_down_ = false, button_used_ = false;
    uint32_t button_since_ = 0;
    Options options_;
    void tick_health(uint32_t now);
    uint32_t menus_over_fight_ = 0;
    struct Health { int quarter = 8; bool waiting = false; uint32_t since = 0; } health_[2];  // player 1, player 2
    uintptr_t fight_ = 0;            // fight display of the current fight; the game never closes the old ones
    std::vector<uintptr_t> meters_;  // super meter movies of the current fight: player 1, player 2
    uint32_t item_spoken_ = 0;   // when a focused item was last spoken
    uint32_t group_spoken_ = 0;  // when a text group was last spoken, 0 for never
    std::map<uintptr_t, Movie> movies_;
    Pending pending_;
    uintptr_t last_focus_movie_ = 0;
    uintptr_t entered_from_ = 0;  // the movie that had focus before this one
    int last_player_ = 0;
    bool after_choice_ = false;
    uint32_t order_ = 0;
};

// Frame labels with which the game's movies mark an item as focused / unfocused.
bool is_focus_label(const std::string& label);
bool is_unfocus_label(const std::string& label);
// Account fields whose contents must not be logged or spoken.
bool is_private_field(const std::string& path);
// Replaces button tokens by their names: "[D][L][X]" becomes "Down, Left, X".
std::wstring speak_tokens(const std::wstring& text);

}
