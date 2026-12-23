// Live human-speed test of the real bangedorrunt.c home-row config:
// real speculative_hold + tap_flow modules, chordal + permissive hold.
// Key events are injected at human typing speeds (staccato and rollover),
// HID reports are captured and decoded into the text a host would type.

#include "keyboard_report_util.hpp"
#include "keycode.h"
#include "test_common.hpp"
#include "test_fixture.hpp"
#include "test_keymap_key.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

using testing::_;
using testing::AnyNumber;
using testing::Invoke;

#define HRM_A LALT_T(KC_A)
#define HRM_S LSFT_T(KC_S)
#define HRM_D LCMD_T(KC_D)
#define HRM_F LCTL_T(KC_F)
#define HRM_J RCTL_T(KC_J)
#define HRM_K RCMD_T(KC_K)
#define HRM_L RSFT_T(KC_L)
#define HRM_SCLN RALT_T(KC_SCLN)
#define NAV_W MT(MOD_MEH, KC_W)
#define NUM_V LT(1, KC_V)

class HrmLive : public TestFixture {
   protected:
    TestDriver                 driver;
    std::vector<report_keyboard_t> captured;
    std::vector<uint32_t>      captured_t;
    std::map<char, KeymapKey>  keys;

    void SetUp() override {
        EXPECT_CALL(driver, send_keyboard_mock(_))
            .Times(AnyNumber())
            .WillRepeatedly(Invoke([this](report_keyboard_t& r) {
                captured.push_back(r);
                captured_t.push_back(timer_read32());
            }));
        EXPECT_CALL(driver, send_nkro_mock(_)).Times(AnyNumber());
        EXPECT_CALL(driver, send_mouse_mock(_)).Times(AnyNumber());
        EXPECT_CALL(driver, send_extra_mock(_)).Times(AnyNumber());

        // 4x10 test matrix; cols 0-4 left hand, 5-9 right hand (see chordal layout)
        keys.emplace('q', KeymapKey(0, 0, 0, KC_Q));
        keys.emplace('w', KeymapKey(0, 1, 0, NAV_W));
        keys.emplace('e', KeymapKey(0, 2, 0, KC_E));
        keys.emplace('r', KeymapKey(0, 3, 0, KC_R));
        keys.emplace('t', KeymapKey(0, 4, 0, KC_T));
        keys.emplace('y', KeymapKey(0, 5, 0, KC_Y));
        keys.emplace('u', KeymapKey(0, 6, 0, KC_U));
        keys.emplace('i', KeymapKey(0, 7, 0, KC_I));
        keys.emplace('o', KeymapKey(0, 8, 0, KC_O));
        keys.emplace('p', KeymapKey(0, 9, 0, KC_P));
        keys.emplace('a', KeymapKey(0, 0, 1, HRM_A));
        keys.emplace('s', KeymapKey(0, 1, 1, HRM_S));
        keys.emplace('d', KeymapKey(0, 2, 1, HRM_D));
        keys.emplace('f', KeymapKey(0, 3, 1, HRM_F));
        keys.emplace('g', KeymapKey(0, 4, 1, KC_G));
        keys.emplace('h', KeymapKey(0, 5, 1, KC_H));
        keys.emplace('j', KeymapKey(0, 6, 1, HRM_J));
        keys.emplace('k', KeymapKey(0, 7, 1, HRM_K));
        keys.emplace('l', KeymapKey(0, 8, 1, HRM_L));
        keys.emplace(';', KeymapKey(0, 9, 1, HRM_SCLN));
        keys.emplace('z', KeymapKey(0, 0, 2, KC_Z));
        keys.emplace('x', KeymapKey(0, 1, 2, KC_X));
        keys.emplace('c', KeymapKey(0, 2, 2, KC_C));
        keys.emplace('v', KeymapKey(0, 3, 2, NUM_V));
        keys.emplace('b', KeymapKey(0, 4, 2, KC_B));
        keys.emplace('n', KeymapKey(0, 5, 2, KC_N));
        keys.emplace('m', KeymapKey(0, 6, 2, KC_M));
        keys.emplace(',', KeymapKey(0, 7, 2, KC_COMM));
        keys.emplace('.', KeymapKey(0, 8, 2, KC_DOT));
        keys.emplace('/', KeymapKey(0, 9, 2, KC_SLSH));
        keys.emplace(' ', KeymapKey(0, 4, 3, KC_SPC));

        for (auto& kv : keys) add_key(kv.second);
        add_key(KeymapKey(1, 5, 2, KC_1));
        add_key(KeymapKey(1, 6, 2, KC_2));
        add_key(KeymapKey(1, 7, 2, KC_3));
        add_key(KeymapKey(1, 5, 1, KC_4));
        add_key(KeymapKey(1, 6, 1, KC_5));
        add_key(KeymapKey(1, 7, 1, KC_6));
        add_key(KeymapKey(1, 5, 0, KC_7));
        add_key(KeymapKey(1, 6, 0, KC_8));
        add_key(KeymapKey(1, 7, 0, KC_9));
        add_key(KeymapKey(1, 8, 0, KC_0));
        // real NUM layer defines KC_NO elsewhere; map the rest so lookups never fail
        for (auto& kv : keys) {
            if (!find_key(1, kv.second.position)) {
                add_key(KeymapKey(1, kv.second.position.col, kv.second.position.row, KC_NO));
            }
        }
        prime();
    }

    // space tap (resets tap-flow prev/last_input) + long idle, then forget reports
    void prime() {
        keys.at(' ').press();
        run_one_scan_loop();
        idle_for(2);
        keys.at(' ').release();
        idle_for(300);
        captured.clear();
        captured_t.clear();
    }

    // longest continuous span (ms) a keycode spends in reports since last clear;
    // past the host's initial repeat delay the host starts repeating it.
    unsigned max_hold_ms(uint8_t kc) const {
        unsigned best = 0;
        bool     present = false;
        uint32_t start = 0;
        for (size_t i = 0; i < captured.size(); ++i) {
            bool now = false;
            for (uint8_t k : captured[i].keys) {
                if (k == kc) now = true;
            }
            if (now && !present) {
                start = captured_t[i];
                present = true;
            } else if (!now && present) {
                best = std::max(best, (unsigned)(captured_t[i] - start));
                present = false;
            }
        }
        if (present && !captured_t.empty()) best = std::max(best, (unsigned)(captured_t.back() - start));
        return best;
    }

    void press(char c) {
        keys.at(c).press();
        run_one_scan_loop();
    }
    void release(char c) {
        keys.at(c).release();
        run_one_scan_loop();
    }
    void idle(unsigned ms) { idle_for(ms); }

    static char decode_key(uint8_t kc, bool shift) {
        if (KC_A <= kc && kc <= KC_Z) {
            char c = 'a' + (kc - KC_A);
            return shift ? (c - 'a' + 'A') : c;
        }
        switch (kc) {
            case KC_SPC: return ' ';
            case KC_COMM: return shift ? '<' : ',';
            case KC_DOT: return shift ? '>' : '.';
            case KC_SLSH: return shift ? '?' : '/';
            case KC_SCLN: return shift ? ':' : ';';
            case KC_1: return shift ? '!' : '1';
            case KC_2: return shift ? '@' : '2';
            case KC_3: return shift ? '#' : '3';
            case KC_4: return shift ? '$' : '4';
            case KC_5: return shift ? '%' : '5';
            case KC_6: return shift ? '^' : '6';
            case KC_7: return shift ? '&' : '7';
            case KC_8: return shift ? '*' : '8';
            case KC_9: return shift ? '(' : '9';
            case KC_0: return shift ? ')' : '0';
            default: return '?';
        }
    }

    // text a host types from report edges in captured[from..]
    std::string typed_from(size_t from) const {
        std::string                                               out;
        std::set<uint8_t>                                         prev;
        for (size_t i = from; i < captured.size(); ++i) {
            const auto&                                            r = captured[i];
            bool                                                   shift = (r.mods & (MOD_BIT(KC_LSFT) | MOD_BIT(KC_RSFT))) != 0;
            std::set<uint8_t>                                      cur;
            for (uint8_t kc : r.keys) {
                if (kc != KC_NO) cur.insert(kc);
            }
            for (uint8_t kc : cur) {
                if (!prev.count(kc)) out.push_back(decode_key(kc, shift));
            }
            prev = cur;
        }
        return out;
    }
    std::string typed() const { return typed_from(0); }

    bool any_report_with_mods(uint8_t mask, size_t from = 0) const {
        for (size_t i = from; i < captured.size(); ++i) {
            if ((captured[i].mods & mask) == mask) return true;
        }
        return false;
    }
    bool any_report_with_key_and_mods(uint8_t kc, uint8_t mask, size_t from = 0) const {
        for (size_t i = from; i < captured.size(); ++i) {
            if ((captured[i].mods & mask) != mask) continue;
            for (uint8_t k : captured[i].keys) {
                if (k == kc) return true;
            }
        }
        return false;
    }

    // type a string at wpm (interval = 12000/wpm ms); mode 0 = staccato
    // (release before next press), mode 1 = rollover (release 25% of an
    // interval after the next press). seed != 0 adds +/-25% jitter.
    void type_text(const std::string& s, int wpm, int mode, uint32_t seed = 0) {
        struct Ev {
            int  t;
            bool press;
            char c;
            int  seq;
        };
        std::vector<Ev> evs;
        uint32_t        rng = seed ? seed : 1;
        auto            jitter = [&]() {
            if (!seed) return 100;
            rng = rng * 1664525u + 1013904223u;
            return 75 + (int)((rng >> 16) % 51);
        };
        int t = 0;
        for (size_t i = 0; i < s.size(); ++i) {
            int interval = 12000 / wpm * jitter() / 100;
            // human finger down-time is ~110ms regardless of speed; rollover
            // overlap emerges naturally when interval < down-time.
            int down = (mode == 0) ? std::min(110, std::max(15, interval * 60 / 100)) : 110 * jitter() / 100;
            evs.push_back({t, true, s[i], (int)evs.size()});
            evs.push_back({t + down, false, s[i], (int)evs.size()});
            t += interval;
        }
        std::stable_sort(evs.begin(), evs.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
        int cur = 0;
        for (auto& e : evs) {
            if (e.t > cur) idle_for(e.t - cur);
            cur = e.t;
            if (e.press) {
                keys.at(e.c).press();
            } else {
                keys.at(e.c).release();
            }
            run_one_scan_loop();
        }
        idle_for(80);
    }

    // realistic deep rollover: presses 30ms apart, releases in press order
    void type_deep_roll(const std::string& s) {
        for (size_t i = 0; i < s.size(); ++i) {
            press(s[i]);
            if (i + 1 < s.size()) idle_for(30);
        }
        idle_for(90);
        for (size_t i = 0; i < s.size(); ++i) {
            release(s[i]);
            if (i + 1 < s.size()) idle_for(30);
        }
        idle_for(80);
    }
};

TEST_F(HrmLive, isolated_taps_slow) {
    const std::string hs = "asdfjkl;wv";
    for (char c : hs) {
        SCOPED_TRACE(std::string("tap ") + c);
        prime();
        press(c);
        idle(100);
        release(c);
        idle(50);
        EXPECT_EQ(typed(), std::string(1, c));
    }
}

TEST_F(HrmLive, speculative_ctrl_shift_immediate) {
    struct Case {
        char    c;
        uint8_t mod;
    };
    const Case cases[] = {
        {'f', MOD_BIT(KC_LCTL)}, {'j', MOD_BIT(KC_RCTL)},
        {'s', MOD_BIT(KC_LSFT)}, {'l', MOD_BIT(KC_RSFT)}, {'a', MOD_BIT(KC_LALT)},
        {'d', MOD_BIT(KC_LCMD)}, {'k', MOD_BIT(KC_RCMD)}, {'w', MOD_BIT(KC_LCTL)},
        {';', MOD_BIT(KC_RALT)},
    };
    for (auto& tc : cases) {
        SCOPED_TRACE(std::string("speculative ") + tc.c);
        prime();
        size_t mark = captured.size();
        press(tc.c);
        bool   immediate = any_report_with_mods(tc.mod, mark);
        bool   expected_instant = (tc.c == 'f' || tc.c == 'j' || tc.c == 's' || tc.c == 'l');
        EXPECT_EQ(immediate, expected_instant) << "key " << tc.c;
        release(tc.c);
        idle(50);
    }
}

TEST_F(HrmLive, hold_timeout_applies_mod) {
    struct Case {
        char    c;
        uint8_t mod;
    };
    const Case cases[] = {
        {'a', MOD_BIT(KC_LALT)}, {'s', MOD_BIT(KC_LSFT)}, {'d', MOD_BIT(KC_LCMD)},
        {'f', MOD_BIT(KC_LCTL)}, {'j', MOD_BIT(KC_RCTL)}, {'k', MOD_BIT(KC_RCMD)},
        {'l', MOD_BIT(KC_RSFT)}, {';', MOD_BIT(KC_RALT)},
        {'w', MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT) | MOD_BIT(KC_LALT)},
    };
    for (auto& tc : cases) {
        SCOPED_TRACE(std::string("hold ") + tc.c);
        prime();
        press(tc.c);
        idle(300);
        EXPECT_TRUE(any_report_with_mods(tc.mod)) << "mod for " << tc.c;
        release(tc.c);
        idle(50);
    }
    prime();
    press('v');
    idle(300);
    expect_layer_state(1);
    release('v');
    idle(50);
}

TEST_F(HrmLive, mod_chords_settled_and_fast) {
    struct Case {
        char        modkey;
        char        letter;
        uint8_t     mod;
        const char* letter_kc_name;
        uint8_t     letter_kc;
    };
    const Case cases[] = {
        {'a', 'o', MOD_BIT(KC_LALT), "KC_O", KC_O},   {'s', 'o', MOD_BIT(KC_LSFT), "KC_O", KC_O},
        {'d', 'o', MOD_BIT(KC_LCMD), "KC_O", KC_O},   {'f', 'o', MOD_BIT(KC_LCTL), "KC_O", KC_O},
        {'j', 'e', MOD_BIT(KC_RCTL), "KC_E", KC_E},   {'k', 'e', MOD_BIT(KC_RCMD), "KC_E", KC_E},
        {'l', 'e', MOD_BIT(KC_RSFT), "KC_E", KC_E},   {';', 'e', MOD_BIT(KC_RALT), "KC_E", KC_E},
        {'w', 'o', MOD_BIT(KC_LCTL) | MOD_BIT(KC_LSFT) | MOD_BIT(KC_LALT), "KC_O", KC_O},
    };
    for (bool settled : {true, false}) {
        for (auto& tc : cases) {
            SCOPED_TRACE(std::string(settled ? "settled chord " : "fast chord ") + tc.modkey + "+" + tc.letter);
            prime();
            press(tc.modkey);
            idle(settled ? 300 : 30);
            press(tc.letter);
            idle(30);
            release(tc.letter);
            idle(5);
            release(tc.modkey);
            idle(30);
            EXPECT_TRUE(any_report_with_key_and_mods(tc.letter_kc, tc.mod)) << tc.letter_kc_name;
        }
    }
    // layer tap: hold V, tap N -> NUM layer 1
    prime();
    press('v');
    idle(300);
    press('n');
    idle(30);
    release('n');
    release('v');
    idle(30);
    EXPECT_EQ(typed(), "1");
}

TEST_F(HrmLive, same_hand_fast_chord_is_tap_by_design) {
    prime();
    press('s');
    idle(30);
    press('g');
    idle(30);
    release('g');
    release('s');
    idle(30);
    EXPECT_EQ(typed(), "sg");
}

TEST_F(HrmLive, tap_flow_speed_bump) {
    // hold intent within tap-flow term after space -> forced tap (by design)
    keys.at(' ').press();
    run_one_scan_loop();
    idle_for(2);
    keys.at(' ').release();
    idle_for(30);
    captured.clear();
    press('l');
    idle(30);
    press('e');
    idle(30);
    release('e');
    release('l');
    idle(30);
    EXPECT_EQ(typed(), "le");
}

TEST_F(HrmLive, quick_tap_repeat_j_only) {
    prime();
    press('j');
    idle(30);
    release('j');
    idle(40);
    size_t mark = captured.size();
    press('j');
    idle(100);
    release('j');
    idle(30);
    EXPECT_EQ(typed(), "jj");
    // speculative RCTL flash at press is cancelled before KC_J registers
    EXPECT_FALSE(any_report_with_key_and_mods(KC_J, MOD_BIT(KC_RCTL), mark));

    prime();
    press('a');
    idle(30);
    release('a');
    idle(40);
    mark = captured.size();
    press('a');
    idle(100);
    EXPECT_FALSE(any_report_with_key_and_mods(KC_A, 0, mark) && typed_from(mark).find('a') != std::string::npos);
    idle(250);
    EXPECT_TRUE(any_report_with_mods(MOD_BIT(KC_LALT), mark));
    release('a');
    idle(30);
    EXPECT_EQ(typed(), "a");
}

TEST_F(HrmLive, all_hrm_pairs_rollover_and_staccato) {
    const std::string hs = "asdfjkl;wv";
    for (char x : hs) {
        for (char y : hs) {
            std::string pair = {x, y};
            SCOPED_TRACE("pair " + pair);
            for (int mode : {0, 1}) {
                if (mode == 1 && x == y) continue;  // same key cannot roll over itself
                SCOPED_TRACE(std::string("mode ") + (mode ? "rollover" : "staccato"));
                prime();
                type_text(pair, 120, mode);
                EXPECT_EQ(typed(), pair);
            }
        }
    }
}

TEST_F(HrmLive, triples_deep_roll) {
    for (const char* s : {"asd", "sad", "dfg", "jkl", "the", "and", "ask", "was", "has"}) {
        SCOPED_TRACE(std::string("deep roll ") + s);
        prime();
        type_deep_roll(s);
        EXPECT_EQ(typed(), s);
    }
}

TEST_F(HrmLive, regression_fast_as_after_space) {
    // original bug: space, 'a' 40ms later (tap-flow converts A), rollover 's'
    keys.at(' ').press();
    run_one_scan_loop();
    idle_for(2);
    keys.at(' ').release();
    idle_for(40);
    captured.clear();
    captured_t.clear();
    press('a');
    idle(30);
    press('s');
    idle(30);
    release('a');
    idle(30);
    release('s');
    idle(50);
    EXPECT_EQ(typed(), "as");
    // speculative shift may pair with A transiently, but the held-tap cap
    // must keep A in reports well under the host repeat delay
    EXPECT_LT(max_hold_ms(KC_A), 200u);
}

TEST_F(HrmLive, regression_fast_has_and_was_rollover) {
    for (const char* s : {"has", "was"}) {
        SCOPED_TRACE(s);
        prime();
        type_text(s, 160, 1);
        EXPECT_EQ(typed(), s);
        EXPECT_LT(max_hold_ms(KC_A), 200u);
    }
}

TEST_F(HrmLive, regression_bas_lifo_space) {
    // realistic fast roll: b(0-30) a(70-290) s(130-210) space(230-320), a LIFO-last
    prime();
    press('b');
    idle(30);
    release('b');
    idle(40);
    press('a');  // tap-flow converts (idle < 100ms since b)
    idle(60);
    press('s');
    idle(80);
    release('s');
    idle(20);
    press(' ');
    idle(60);
    release('a');
    idle(30);
    release(' ');
    idle(50);
    EXPECT_EQ(typed(), "bas ");
    EXPECT_LT(max_hold_ms(KC_A), 200u) << "A sat in reports -> host auto-repeat";
}

TEST_F(HrmLive, regression_bas_a_release_queued) {
    // b(0-80) a(100-300) s(210-360) space(320-370): a release queues behind pending s
    prime();
    press('b');
    idle(80);
    release('b');
    idle(20);
    press('a');  // converted
    idle(110);
    press('s');  // idle > 65ms: not converted, pending in core
    idle(90);
    release('a');
    idle(20);
    press(' ');
    idle(40);
    release('s');
    idle(10);
    release(' ');
    idle(50);
    EXPECT_EQ(typed(), "bas ");
    EXPECT_LT(max_hold_ms(KC_A), 200u) << "A sat in reports -> host auto-repeat";
}

TEST_F(HrmLive, opposite_linger_still_taps) {
    prime();
    press('c');
    idle(30);
    release('c');
    idle(30);
    press('a');  // converted
    idle(60);
    press('n');
    idle(80);
    release('n');
    idle(120);
    release('a');  // lingers past n's release (opposite hand)
    idle(50);
    EXPECT_EQ(typed(), "can");
}

TEST_F(HrmLive, held_settled_tap_releases_early) {
    // converted tap held down: letter leaves reports ~100ms after emission
    keys.at(' ').press();
    run_one_scan_loop();
    idle_for(2);
    keys.at(' ').release();
    idle_for(30);
    captured.clear();
    captured_t.clear();
    press('a');
    idle(300);
    release('a');
    idle(50);
    EXPECT_EQ(typed(), "a");
    EXPECT_LT(max_hold_ms(KC_A), 200u);
    EXPECT_FALSE(any_report_with_mods(MOD_BIT(KC_LALT)));

    // chordal-settled tap held down after settle: same cap applies
    prime();
    press('a');
    idle(30);
    press('s');
    idle(60);
    release('s');
    idle(200);
    release('a');
    idle(50);
    EXPECT_EQ(typed(), "as");
    EXPECT_LT(max_hold_ms(KC_A), 200u);
}

TEST_F(HrmLive, double_letters_staccato) {
    prime();
    type_text("aabbssddffjjkkll", 120, 0);
    EXPECT_EQ(typed(), "aabbssddffjjkkll");
}

TEST_F(HrmLive, pangrams_at_human_speeds) {
    const char* texts[] = {
        "thequickbrownfoxjumpsoverthelazydog",
        "the quick brown fox jumps over the lazy dog",
        "packmyboxwithfivedozenliquorjugs",
        "howvexinglyquickdaftzebrasjump",
    };
    for (int wpm : {60, 90, 120, 160, 200, 250}) {
        for (int mode : {0, 1}) {
            for (auto* s : texts) {
                SCOPED_TRACE(std::string("wpm=") + std::to_string(wpm) + " mode=" + std::to_string(mode) + " text=" + s);
                prime();
                type_text(s, wpm, mode);
                EXPECT_EQ(typed(), s);
            }
        }
    }
}

TEST_F(HrmLive, alphabet_and_jitter) {
    for (int wpm : {40, 90, 200}) {
        for (int mode : {0, 1}) {
            SCOPED_TRACE("alphabet wpm=" + std::to_string(wpm));
            prime();
            type_text("abcdefghijklmnopqrstuvwxyz", wpm, mode);
            EXPECT_EQ(typed(), "abcdefghijklmnopqrstuvwxyz");
        }
    }
    for (uint32_t seed = 1; seed <= 5; ++seed) {
        SCOPED_TRACE("jitter seed=" + std::to_string(seed));
        prime();
        type_text("the quick brown fox jumps over the lazy dog", 120, 1, seed);
        EXPECT_EQ(typed(), "the quick brown fox jumps over the lazy dog");
        prime();
        type_text("packmyboxwithfivedozenliquorjugs", 160, 1, seed * 7);
        EXPECT_EQ(typed(), "packmyboxwithfivedozenliquorjugs");
    }
}
