// SPDX-License-Identifier: GPL-3.0-only
// Synthetic sequences in the shape the game's code uses. Not proof of in-game behaviour.
#include "../src/ui_model.h"
#include <cstdio>
#include <cstdlib>
using namespace ija;
static std::vector<std::wstring> said;
static void expect(std::vector<std::wstring> want, const char* what) {
    if (said != want) {
        std::printf("FAIL %s\n", what);
        for (auto& s : said) std::printf("  got: %ls\n", s.c_str());
        std::exit(1);
    }
    std::printf("ok   %s\n", what);
    said.clear();
}
int main() {
    UiModel m([](const std::wstring& t, bool) { said.push_back(t); });
    const std::string nav = "_root.Bar.MenuItemNav";
    m.movie_opened(1, "ui_s_MainMenu");
    for (int i = 1; i < 6; ++i)
        m.text_set(1, nav + std::to_string(i) + ".Spacer.MenuItem.Text.text", L"Item " + std::to_wstring(i), 0);
    m.label_played(1, nav + "1.Spacer", "GainFocus", 10); m.tick(20); expect({}, "waits for calls to settle");
    m.tick(80); expect({L"Item 1, 1 of 5"}, "first focus speaks only the item when the screen was just filled");
    m.label_played(1, nav + "1.Spacer", "LoseFocus", 1000); m.label_played(1, nav + "2.Spacer", "GainFocus", 1000);
    m.text_set(1, "_root.Desc.text", L"About <b>two</b>", 1010); m.tick(1100);
    expect({L"Item 2, 2 of 5, About two"}, "focus change speaks item and updated description");
    m.speech_button(true, 1200); m.speech_button(false, 1250); expect({L"Item 2, 2 of 5, About two"}, "speech button repeats in a menu");
    m.label_played(1, nav + "2.Spacer", "LoseFocus", 2000); m.label_played(1, nav + "3.Spacer", "GainFocus", 2000);
    m.label_played(1, nav + "3.Spacer", "LoseFocus", 2030); m.label_played(1, nav + "4.Spacer", "GainFocus", 2030);
    m.tick(2100); expect({L"Item 4, 4 of 5"}, "fast scrolling drops stale items");
    m.movie_opened(2, "ui_s_Options");
    m.text_set(2, "_root.video.option1.NameText.Text.text", L"Subtitles", 3000);
    m.text_set(2, "_root.video.option1.text.contents.dtText.text", L"Off", 3000);
    m.label_played(2, "_root.video.option1", "Gain_Focus", 3001);
    m.label_played(2, "_root.video.option1.text", "Gain_Focus", 3002); m.tick(3100);
    expect({L"Subtitles, Off"}, "option speaks label and value once");
    m.text_set(2, "_root.video.option1.text.contents.dtText.text", L"On", 4000); m.tick(4100);
    expect({L"On"}, "changed value speaks the value alone");
    m.movie_opened(3, "ui_c_msg_box_med");
    m.text_set(3, "_root.msgBoxAnim.navigationGroup.Pos.txt_optionLeft", L"Yes", 5000);
    m.text_set(3, "_root.msgBoxAnim.navigationGroup.Pos.txt_optionLeftButton", L"[A]", 5000);
    m.function_called(3, "_root.msgBoxAnim.PlayBuildOnGeneric", 5000);
    m.text_set(3, "_root.msgBoxAnim.mainText.message", L"Are you sure?", 5010); m.tick(5100);
    expect({L"Are you sure? Yes, [A]"}, "pop-up speaks message before answers, with the button");
    m.movie_closed(3); m.tick(6000); expect({}, "closed movie is silent");
    // Sequences below copy the shape seen in the first real session (2026-12-12).
    m.movie_opened(4, "ui_s_Options");
    m.text_set(4, "_root.video.contents.option7.NameText.Text.text", L"SHADOW QUALITY", 7000);
    m.label_played(4, "_root.video.contents.option7", "Gain_Focus", 7100);
    m.label_played(4, "_root.video.contents.option7.sliderBar.slider", "26", 7100); m.tick(7200);
    expect({L"SHADOW QUALITY, 75%"}, "slider speaks its percentage: frame 1 is full");
    m.label_played(4, "_root.video.contents.option7.sliderBar.slider", "51", 7300); m.tick(7400);
    expect({L"50%"}, "moved slider speaks the new percentage");
    const std::string w = "_root.screenWrapper.";
    m.movie_opened(5, "ui_ps_vs");
    auto cell = [&](int n, int p, const char* l, uint32_t t) {
        m.label_played(5, w + "focuses.focus_slot_" + std::to_string(n) + ".focusThin_left", "focused", t);
        m.label_played(5, w + "panels.slot_" + std::to_string(n) + ".panelInside.image", l, t);
        m.label_played(5, w + "focuses.focus_slot_" + std::to_string(n) + ".number_" + std::to_string(p), l, t); };
    auto name = [&](const char* side, const wchar_t* who, uint32_t t) {
        m.text_set(5, w + side + "Name.text", who, t); m.text_set(5, w + side + "NameShadow.text", who, t); };
    for (int i = 0; i < 6; ++i) m.text_set(5, w + "filler" + std::to_string(i), L"x" + std::to_wstring(i), 8000);
    cell(2, 1, "focused", 8000); name("left", L"BATMAN", 8002); m.tick(8100);
    expect({L"BATMAN"}, "starting fighter is spoken although the screen was just filled");
    cell(5, 1, "focused", 8500); name("left", L"SOLOMON GRUNDY", 8502); m.tick(8600);
    expect({L"SOLOMON GRUNDY"}, "fighter change");
    cell(5, 1, "selected", 9000); cell(3, 2, "focused", 9000); name("right", L"THE JOKER", 9000); m.tick(9100);
    expect({L"SOLOMON GRUNDY, selected", L"Player 2, THE JOKER"}, "choice, then the second cursor");
    const std::string skins = w + "options_L_adjusted.Options_Left.";
    m.text_set(5, skins + "Title.Text.Text", L"ALTERNATE SKINS", 9500);
    for (int i = 0; i < 2; ++i) for (const char* f : {"SubText", "LeftText"})
        m.text_set(5, skins + "LineItem_" + std::to_string(i) + "." + f + ".Text", i ? L"REGIME" : L"KILLER FROST", 9500);
    for (int i = 0; i < 4; ++i) m.label_played(5, skins + "LineItem_" + std::to_string(i), i < 2 ? "single_on" : "off", 9500);
    m.label_played(5, skins + "LineItem_0", "single_focus", 9500); m.tick(9600);
    m.label_played(5, skins + "LineItem_0", "single_unfocus", 9700);
    m.label_played(5, skins + "LineItem_1", "single_focus", 9700); m.tick(9800);
    expect({L"ALTERNATE SKINS, KILLER FROST, 1 of 2", L"REGIME, 2 of 2"}, "skin list: title once, then items");
    m.movie_opened(6, "ui_s_SplashScreen");
    m.text_set(6, "_root.pressStart.MenuItem.Text", L"PRESS SPACE", 9900); expect({L"PRESS SPACE"}, "start prompt");
    m.movie_opened(7, "ui_s_MainMenu");
    const std::string pause = "_root.MainBars.MenuBar_Main.Scroll.MenuBar.MenuItemNav";
    m.label_played(7, pause + "1.Spacer", "GainFocus", 10000);
    for (int i = 1; i < 7; ++i) m.text_set(7, pause + std::to_string(i) + ".Spacer.MenuItem.Text", L"P" + std::to_wstring(i), 10000);
    m.text_set(7, "_root.title.MenuItem.Text", L"PAUSED", 10020); m.tick(10100);
    expect({L"PAUSED, P1, 1 of 6"}, "pause menu: title, then first item");
    m.text_set(7, "_root.dialogPopup.bodyText.text", L"Exit the fight?", 11000);
    m.text_set(7, "_root.dialogPopup.option0.option.MenuItem.Text", L"YES", 11000);
    m.text_set(7, "_root.dialogPopup.option1.option.MenuItem.Text", L"NO", 11000);
    m.label_played(7, "_root.dialogPopup", "BuildOn", 11000); m.tick(11100);
    expect({L"Exit the fight? YES. NO"}, "question inside a screen");
    m.label_played(7, "_root.dialogPopup", "BuildOn", 11300); m.label_played(7, "_root.dialogPopup.option1.option", "GainFocus", 11300); m.tick(11400);
    expect({L"Exit the fight? NO, 2 of 2"}, "question with a focused answer");
    m.label_played(7, "_root.dialogPopup.option1.option", "LoseFocus", 11500); m.label_played(7, "_root.dialogPopup.option0.option", "GainFocus", 11500); m.tick(11600);
    expect({L"YES, 1 of 2"}, "moving between the answers");
    // Screens found by reverse engineering; paths and labels as in the game's scripts.
    const auto label = [&](int id, const std::string& c, const char* l, uint32_t t) { m.label_played(id, c, l, t); };
    const auto text = [&](int id, const std::string& c, const std::wstring& v, uint32_t t) { m.text_set(id, c, v, t); };
    m.movie_opened(8, "ui_s_MainMenu");
    const std::string after = "_root.RematchBars.MenuVisiblity.MenuBar.MenuItemNav";
    text(8, after + "1.Spacer.MenuItem.Text", L"RETRY", 12000); text(8, after + "2.Spacer.MenuItem.Text", L"SELECT A NEW FIGHTER", 12000);
    text(8, after + "3.Spacer.MenuItem.Text", L"MAIN MENU", 12000); text(8, after + "4.Spacer.MenuItem.Text", L"", 12000);
    label(8, after + "1.Spacer", "GainFocus", 12000); m.tick(12100);
    expect({L"RETRY, 1 of 3"}, "menu after a fight: only the focused item");
    label(8, after + "1.Spacer", "LoseFocus", 12200); label(8, after + "3.Spacer.MenuItem.PlayerPip.PipP1", "focused", 12200); m.tick(12300);
    expect({L"MAIN MENU, 3 of 3"}, "player marker stands for its menu item");

    m.movie_opened(9, "ui_s_ScenarioMode");
    const std::string mission = "InfoWindow.MissionText.", grid = "GridPages.GridPage.Cell";
    const auto fill = [&](const wchar_t* num, const wchar_t* title, uint32_t t) {
        text(9, mission + "MissionBody.MissionNum.MissionNum", num, t); text(9, mission + "MissionBody.MissionName.MissionName", title, t);
        text(9, mission + "MissionBody.MissionBody.MissionBody", L"Win.", t); text(9, mission + "MissionDetails.Line01.ChallengeText.Text", L"No damage", t);
        text(9, "InfoWindow.MissionTextPrev.MissionBody.MissionName.MissionName", L"OLD", t); };
    text(9, grid + "01.MissionNum.NumberText.txt", L"001", 13000); text(9, grid + "02.MissionNum.NumberText.txt", L"002", 13000);
    label(9, grid + "01.MissionNum.Stars", "TwoStar", 13000); label(9, grid + "02.ScreenContents", "Locked", 13000);
    label(9, mission + "MissionDetails.Line01", "Completed1", 13000);
    label(9, grid + "01.HighlightState", "BuildOn", 13000); label(9, "DotLine.Dots.Dot01", "BuildFocus", 13000); fill(L"001", L"FIRST", 13000); m.tick(13100);
    expect({L"001, 2 stars, FIRST, Win. No damage, completed"}, "mission grid: state and mission text");
    label(9, grid + "01.HighlightState", "BuildOff", 13500); label(9, grid + "02.HighlightState", "BuildOn", 13500); m.tick(13600);
    fill(L"002", L"SECOND", 13700); m.tick(13800); m.tick(14000);
    expect({L"002, locked", L"002, SECOND, Win. No damage, completed"}, "late mission text follows complete");

    m.movie_opened(10, "ui_i_Unlock");
    text(10, "UnlockScreen.Line1.line.LineItemDesc.line.text", L"Shirt", 15000); text(10, "UnlockScreen.Line2.line.LineItemHead.line.text", L"Arkham", 15000);
    text(10, "UnlockScreen.Line1.line.LineItemHead.line.text", L"Costume", 15000); text(10, "UnlockScreen.UnlockTitle.Unlocked.text", L"UNLOCKED", 15000);
    m.tick(15300); expect({}, "unlocks wait until the screen is shown");
    label(10, "UnlockScreen.Line2", "Off", 15400); label(10, "UnlockScreen", "BuildOn", 15400); m.tick(15700);
    expect({L"UNLOCKED, Costume, Shirt"}, "unlocks: visible lines only, item before condition");
    m.movie_opened(11, "ui_i_HealthHUD");
    const std::string hud = "_root.ComboNotifierLeft.Container.";
    text(11, hud + "NextCount.text", L"2", 16000); text(11, hud + "CurrentCount.text", L"2", 16100); m.tick(17300); expect({}, "unfinished counter is silent");
    text(11, hud + "NextCount.text", L"3", 18000); text(11, hud + "PercentCount.text", L"11% Damage", 18100); m.tick(18500); expect({}, "combo still running"); m.tick(19200);
    expect({L"Player 1, 3 hits, 11% Damage"}, "finished combo");
    text(11, "_root.leftMessage.messageContainer.message.text", L"Wakeup Attack", 19300); m.tick(19600);
    expect({L"Player 1, Wakeup Attack"}, "fight message");
    UiModel::Options quiet; quiet.fight_messages = quiet.combos = false; m.set_options(quiet); text(11, "_root.leftMessage.messageContainer.message.text", L"Block Escape", 19700); m.tick(20000);
    expect({}, "fight messages can be turned off"); m.set_options({});
    // A clash as logged on 2026-12-12: three bars on the left, four on the right.
    const auto clash = [&](uint32_t t) {
        const wchar_t* names[] = {L"[X]", L"[Y]", L"[A]", L"[B]"};
        for (const char* side : {"left", "right"}) for (int i = 0; i < 4; ++i)
            text(11, std::string("_root.clash.") + side + "Buttons.buttons.button" + std::to_string(i) + ".buttonSide.button.text", names[i], t);
        label(11, "_root.clash", "BuildOn", t); label(11, "_root.clash.leftButtons", "Showing", t); label(11, "_root.clash.rightButtons", "Showing", t);
        for (const char* side : {"left", "right"}) for (int i = 0; i < 4; ++i)
            label(11, std::string("_root.clash.") + side + "Buttons.buttons.button" + std::to_string(i), i == 3 && side[0] == 'l' ? "Inactive" : "Active", t + 10);
        label(11, "_root.clash.leftButtons.icon", "Attack", t + 10); label(11, "_root.clash.rightButtons.icon", "Defend", t + 10); m.tick(t + 45); };
    label(11, "_root.info.leftClash", "BuildOn", 20100); expect({L"First bar lost, clash available"}, "clash becomes available");
    clash(20200); expect({L"Clash! [X] 1, [Y] 2, [A] 3. Attacking. Opponent has 4"}, "clash: bets that can be paid");
    label(11, "_root.clash.leftButtons", "Button_Hit", 20300);
    for (uint32_t at = 20301; at < 20345; at += 4) { label(11, "_root.clash.leftButtons.icon", "Attack", at); label(11, "_root.clash.timer", "12", at); label(11, "_root.clash.leftButtons", "Button_Hit", at); m.tick(at); }
    expect({L"Bet placed"}, "own bet, with the display busy");
    label(11, "_root.clash.rightButtons", "Button_Hit", 20400); label(11, "_root.clash", "BuildOff", 20400); m.tick(20500); expect({}, "end of the betting is no bet");
    m.movie_opened(19, "ui_i_HealthHUD"); m.movie_opened(20, "ui_i_SM_Batman"); m.movie_opened(21, "ui_i_SM_Joker");
    const std::string bars = "_root.showAnim.clashAnim.meterGroup.";
    label(20, bars + "meter.seg1.fillAmount.flash", "Flash", 20510); label(21, bars + "meter.seg0.fillAmount.flash", "Flash", 20510);
    label(21, bars + "logo.showAnim.logoAnim", "Super_Activate", 20510); label(20, bars + "logo.showAnim.logoAnim", "Segment_Full", 20510);
    expect({L"Meter 2", L"Opponent super ready"}, "super meter");
    // The speech button, with frame numbers as the game computes them.
    const auto press = [&](uint32_t t, uint32_t length) { for (uint32_t k = 0; k < length; k += 16) m.speech_button(true, t + k); m.speech_button(false, t + length); };
    label(19, "_root.leftShield.bar", "1", 20511); label(19, "_root.leftShield.bar", "58", 20511);
    label(19, "_root.rightShield.bar", "101", 20511); label(19, "_root.rightHealth.bar", "21", 20511); label(19, "_root.rightHealth.underBar.bar", "5", 20511);
    for (int k = 0; k < 4; ++k) { label(20, bars + "meter.seg" + std::to_string(k) + ".fillAmount", "125", 20511); label(21, bars + "meter.seg" + std::to_string(k) + ".fillAmount", "200", 20511); }
    text(19, "_root.info.timer.timeText.text", L"90", 20511); text(19, "_root.info.timer.timeText.text", L"45", 20511);
    press(20512, 90); expect({L"You: first bar 43 percent, meter 2.5. Opponent: last bar 80 percent, meter 4. Time 45"}, "speech button in a fight");
    m.speech_button(true, 20700); m.speech_button(true, 21250); m.speech_button(true, 21300); m.speech_button(false, 21320);
    expect({L"Bet placed. Meter 2. Opponent super ready"}, "holding it repeats, once");
    label(19, "_root", "BuildOff", 21330); press(21340, 90); expect({L"Bet placed. Meter 2. Opponent super ready"}, "after the fight it repeats");
    m.movie_opened(22, "ui_ps_vs"); text(22, "_root.screenWrapper.LegendaryText_Anim.LegendText.text", L"[X] ALTERNATE SKINS  [Y] OPTIONS  [A] ACCEPT  [B] BACK", 20520);
    text(22, "_root.screenWrapper.LegendaryText_Anim.HelpText.text", L"[Start] HELP", 20520); m.tick(20580); m.tick(20800);
    expect({L"[X] ALTERNATE SKINS, [Y] OPTIONS, [Start] HELP"}, "button help without accept and back");
    UiModel::Options right; right.player = 2; m.set_options(right); clash(20900); m.set_options({});
    expect({L"Clash! [X] 1, [Y] 2, [A] 3, [B] 4. Defending. Opponent has 3"}, "clash for the right side");
    m.movie_opened(12, "ui_i_StoryWidgetsBM");
    label(12, "Sequence.ButtonSequence.backing", "Buttons_2", 21000);
    for (int i = 1; i < 4; ++i) text(12, "Sequence.ButtonSequence.Button_Group.Btn_0" + std::to_string(i) + ".Btn.text", i == 1 ? L"[A]" : i == 2 ? L"[X]" : L"[Y]", 21000);
    m.tick(21040); expect({L"[A], [X]"}, "button sequence: as many as are shown");
    const std::string seq = "Sequence.ButtonSequence", button = seq + ".Button_Group.Btn_01";
    for (uint32_t round = 0; round < 2; ++round) {
        label(12, seq, "Buttons_1", 21100 + round * 100); label(12, seq + ".backing", "BuildOn", 21100 + round * 100);
        text(12, button + ".Btn.text", L"[B]", 21100 + round * 100); m.tick(21140 + round * 100);
        expect({L"[B]"}, round ? "the same button in the next round is spoken again" : "one button of a sequence");
    }
    label(12, button, "Btn_Flash_Incorrect", 21250); label(12, seq + ".Button_Group.Btn_02", "Btn_Flash_Incorrect", 21250);
    expect({L"Missed"}, "missed sequence, once");
    m.movie_opened(23, "ui_i_StoryWidgetsGL");
    const std::string mash = "MeterVertical_1.Orientation.MeterVerticalAnim";
    label(23, mash, "BuildOn", 21300); label(23, mash + ".Buttons", "Show_4", 21300);
    const wchar_t* faces[][2] = {{L"TopBtn", L"[Y]"}, {L"BotBtn", L"[A]"}, {L"LeftBtn", L"[X]"}, {L"RightBtn", L"[B]"}};
    for (auto& f : faces) { const std::wstring w(f[0]); text(23, mash + ".Buttons." + std::string(w.begin(), w.end()) + ".Btn.text", f[1], 21300); }
    m.tick(21340); expect({L"Mash, [Y], [A], [X], [B]"}, "meter that is filled with all four buttons");
    m.movie_opened(24, "ui_i_buttonMatchGame");
    for (uint32_t t = 21400; t < 21800; t += 200) {
        text(24, "promptAnim.buttonPrompt.container.buttonContainer.button", L"[A]", t); label(24, "promptAnim", "BuildOn", t);
        m.tick(t + 40); expect({L"[A]"}, "first minigame: every button, also the same one");
        label(24, "promptAnim", "BuildOff", t + 100); m.tick(t + 150); expect({}, "nothing when it goes away");
    }
    m.movie_opened(25, "ui_i_StoryWidgetsSM");
    for (int i = 1; i < 3; ++i) {
        const std::string car = "FreeFormMsgs.FreeText_0" + std::to_string(i);
        text(25, car + ".Buttons.text", i == 1 ? L"[A]" : L"[X]", 21900 + i * 100); label(25, car, "BuildOn", 21900 + i * 100);
        m.tick(21940 + i * 100); expect({i == 1 ? L"[A]" : L"[X]"}, "button of a thrown car");
    }
    m.movie_opened(13, "ui_i_StoryWidgetsJK");
    const char* cards[] = {"Xbox_X", "Xbox_A", "Xbox_A", "Xbox_Y"};
    for (int i = 0; i < 4; ++i) {
        const std::string card = "CardRow.Card_" + std::to_string(i + 9);
        label(13, card, i < 3 ? "BuildOn" : "Off", 22000); label(13, card + ".Card_Color.Card_All", cards[i], 22000); label(13, card + ".Card_Color", "Normal", 22000);
    }
    expect({}, "cards are dealt");
    label(13, "CardRow.Card_9", "BuildReady", 22100); expect({L"X, A, A"}, "raised card: the whole row, in order");
    label(13, "CardRow.Card_9.Card_Color", "Green", 22200); expect({L"A, A"}, "right button: what is left");
    label(13, "CardRow.Card_10.Card_Color", "Red", 22300); label(13, "CardRow.Card_11.Card_Color", "Disabled", 22300); expect({L"Missed"}, "wrong button");
    label(13, "CardRow.Card_10", "BuildReady", 22400); expect({L"A, A"}, "the missed card is raised again");
    m.movie_opened(14, "ui_ps_ArenaSelect");
    const std::string option = "_root.screen.labels.P1OptionGroup.P1OptionSet_0.";
    text(14, option + "LeftOptionText.voteText", L"[LSH] INTERACTIVE OBJECTS", 23000); text(14, option + "LeftOptionOff.LeftOnOffText.voteText", L"OFF", 23000);
    m.tick(23500); label(14, option + "LeftOptionOff", "GainFocus", 24000); m.tick(24100);
    expect({L"[LSH] INTERACTIVE OBJECTS, OFF"}, "arena option");
    m.movie_opened(15, "ui_s_WBID"); text(15, "create.emailBacking.label.text", L"EMAIL", 25000); m.tick(25100);
    label(15, "create.email", "Gain_Focus", 25200); m.tick(25300); expect({L"EMAIL"}, "account field speaks its label");
    m.movie_opened(17, "ui_h_herocard");
    text(17, "herocard.UnlockDescription.text", L"Play the game", 25400); label(17, "herocard.badgeIconSelect.cell_1", "Gain_Focus", 25400); m.tick(25500);
    label(17, "herocard.badgeIconSelect.cell_1", "Lose_Focus", 25600); label(17, "herocard.badgeIconSelect.cell_2", "Gain_Focus", 25600); m.tick(25700);
    expect({L"Play the game", L"Play the game"}, "pictures with equal descriptions are both described");
    const std::string row = "herocard.charList.chars.char_2.", head = "herocard.charList.header.";
    const wchar_t* cells[][3] = {{L"rank", L"RANK", L"2"}, {L"name", L"CHARACTER", L"BATMAN"}, {L"wins", L"WINS", L"13"}, {L"loses", L"LOSSES", L"6"}, {L"winPercent", L"WIN %", L"68%"}};
    for (auto& c : cells) { const std::wstring w(c[0]); const std::string f(w.begin(), w.end()); text(17, head + f + ".text", c[1], 25720); text(17, row + f + ".text", c[2], 25720); }
    m.tick(25730); label(17, "herocard.charList.chars.cell_2", "Gain_Focus", 25740); m.tick(25850);
    expect({L"RANK 2, BATMAN, WINS 13, LOSSES 6, WIN % 68%"}, "table row with its column names");
    text(17, row + "rank.text", L"3", 25900); text(17, row + "name.text", L"SUPERMAN", 25900); m.tick(26000);
    expect({L"RANK 3, SUPERMAN, WINS 13, LOSSES 6, WIN % 68%"}, "row scrolled under the cursor");
    m.movie_opened(18, "ui_s_Options");
    const std::string difficulty = "gameplayoptions.gameplay.option_2";
    const wchar_t* levels[] = {L"VERY EASY", L"EASY", L"MEDIUM"};
    text(18, difficulty + ".NameText.Text", L"STORY DIFFICULTY", 26020);
    for (int i = 0; i < 3; ++i) text(18, difficulty + ".optionsToggle.option_" + std::to_string(i + 1) + ".DescriptionText.Spacer.Text", levels[i], 26020);
    label(18, difficulty + ".optionsToggle", "Gain_Focus", 26020); label(18, difficulty + ".optionsToggle.option_3", "Gain_Focus", 26020); label(18, difficulty, "Gain_Focus", 26020); m.tick(26090);
    expect({L"STORY DIFFICULTY, MEDIUM"}, "option with several choices: only the chosen one");
    label(18, difficulty + ".optionsToggle.option_3", "Lose_Focus", 26095); label(18, difficulty + ".optionsToggle.option_2", "Gain_Focus", 26095); m.tick(26160);
    expect({L"EASY"}, "next choice");
    m.movie_opened(16, "ui_i_movelist");
    const std::string list = "MovesListNav.MovesList_Main.LineItem", info = "MovesListNav.AddInfoBox.";
    for (int i = 0; i < 2; ++i) { text(16, list + "0" + std::to_string(i) + ".NameText.Text", i ? L"Heat Vision" : L"Uppercut", 26000);
        text(16, list + "0" + std::to_string(i) + ".DescriptionText.Text", i ? L"[D][L][X]" : L"[D][Y]", 26000); }
    label(16, list + "00.Fav_Star", "On", 26000); label(16, list + "00", "Select_Build_On", 26000); m.tick(26100);
    expect({L"Uppercut, starred, [D][Y]"}, "move list item");
    text(16, info + "MoveDataText.MoveDamageText.Text", L"Damage", 26500); text(16, info + "MoveDataText.MoveDamageData.Text", L"12.00", 26500); m.tick(26800);
    expect({}, "move details stay silent while their box is closed");
    label(16, "MovesListNav.AddInfoBox", "Build_On", 27000); m.tick(27300);
    expect({L"Damage 12"}, "move details when their box opens");

    if (speak_tokens(L"[D][L][X]") != L"Down, Left, X" || speak_tokens(L"[A] ACCEPT") != L"A ACCEPT" ||
        speak_tokens(L"[Key_NM_4] or [Key_]]") != L"Numpad 4 or Right Bracket" || speak_tokens(L"[D][,][R][+][RTRIG]") != L"Down, Right plus Right Trigger") { std::puts("FAIL tokens"); return 1; }
    if (!is_private_field("_root.msgBoxAnim.dynamic_text.messaging") || !is_private_field("_root.create.password.text") || is_private_field("_root.create.passwordBacking.label.text")) return 1;
    // Second fight: the first display stays in memory, at a higher address.
    m.movie_opened(5, "ui_i_HealthHUD"); m.movie_opened(6, "ui_i_SM_Aquaman"); m.movie_opened(7, "ui_i_SM_Joker");
    label(5, "_root.leftShield.bar", "1", 110000); label(5, "_root.leftShield.bar", "13", 110001); label(5, "_root.rightShield.bar", "34", 110001);
    press(110010, 90); expect({L"You: first bar 88 percent. Opponent: first bar 67 percent"}, "health of the current fight");
    // Move list as logged on 2026-12-12: section names are rows the cursor skips.
    m.movie_opened(23, "ui_i_movelist"); m.movie_opened(24, "ui_s_MainMenu");
    const std::string rows = "_root.MovesListNav.MovesList_Main.LineItem", box = "_root.MovesListNav.AddInfoBox.";
    const auto data = [&](const wchar_t* type, const wchar_t* damage, const wchar_t* hit, uint32_t t) {
        text(23, box + "MoveDataText.MoveTypeData.Text", L"N/A", t); text(23, box + "MoveDataText.MoveDamageData.Text", L"N/A", t); text(23, box + "FrameDataText.HitData.Text", L"N/A", t);
        text(23, box + "MoveDataText.MoveTypeData.Text", type, t); text(23, box + "MoveDataText.MoveDamageData.Text", damage, t); text(23, box + "FrameDataText.HitData.Text", hit, t); };
    text(23, box + "MoveDataText.MoveDamageText.Text", L"DAMAGE", 120511); text(23, box + "FrameDataText.HitText.Text", L"HIT ADVANTAGE", 120511);
    text(23, rows + "00.Header.Text", L"THROWS", 120511); label(23, rows + "00", "Header", 120511); text(23, rows + "01.NameText.Text", L"Forward Throw", 120511); text(23, rows + "02.NameText.Text", L"Reverse Throw", 120511);
    data(L"Throw", L"11.00", L"-4", 120511); label(23, box.substr(0, box.size() - 1), "Build_On", 120511); label(23, rows + "01", "Select_Build_On", 120511);
    text(24, nav + "1.Spacer.MenuItem.Text.text", L"THROWS", 120511); label(24, nav + "1.Spacer", "GainFocus", 120511); m.tick(120575);
    expect({L"THROWS, Forward Throw, Throw, DAMAGE 11, HIT minus 4"}, "move list opens on its first move");
    label(23, rows + "01", "Select_Build_Off", 120576); data(L"Throw", L"11.00", L"-4", 120576); label(23, rows + "02", "Select_Build_On", 120576); m.tick(120640);
    expect({L"Reverse Throw, Throw, DAMAGE 11, HIT minus 4"}, "same data as the move before"); m.tick(120900); expect({}, "move data once");
    m.movie_closed(23); m.movie_closed(24);
    // As logged on 2026-12-12 (run 9): both mission results are filled in at the start.
    m.movie_opened(30, "ui_i_ScenarioWidgets"); text(30, "_root.results.failure.text", L"MISSION UNSUCCESSFUL", 130000); m.tick(130400); expect({}, "mission start does not announce failure");
    label(30, "_root.results", "Success_BuildOn", 131000); text(30, "_root.leftMessage.messageContainer.message.text", L"Challenge Complete", 131000); label(30, "_root.leftMessage.messageContainer", "BuildOn", 131000); m.tick(131400);
    expect({L"Challenge Complete"}, "a challenge of the mission"); label(30, "_root.results.success.Star_Rating", "Stars2", 131500); m.tick(131950); expect({L"Mission successful, 2 stars"}, "mission won"); m.tick(133000); expect({}, "result once");
    m.movie_opened(31, "ui_i_ScenarioWidgets"); text(31, "_root.results.failure.text", L"MISSION UNSUCCESSFUL", 132000); label(31, "_root.results", "Failure_BuildOn", 133000); m.tick(133400); expect({L"MISSION UNSUCCESSFUL"}, "mission lost");
    m.movie_opened(32, "ui_i_HealthHUD"); text(32, "_root.rightClashResults.title.text", L"CLASH TIED", 134000); text(32, "_root.rightClashResults.desc.text", L"", 134000); label(32, "_root.rightClashResults", "BuildOn", 134000); m.tick(134400);
    expect({L"CLASH TIED"}, "a tied clash has no winner");
    m.set_position_source([] { return std::wstring(L"Opponent left, close"); });
    label(32, "_root.leftShield.bar", "1", 135000); label(32, "_root.leftShield.bar", "11", 135001); press(135010, 90);
    expect({L"Opponent left, close. You: first bar 90 percent. Opponent: first bar 100 percent"}, "position first on the speech button");
    UiModel::Options words; words.health_steps = true; m.set_options(words);
    m.movie_opened(35, "ui_i_HealthHUD"); label(35, "_root", "BuildOn", 135150); label(35, "_root.leftShield.bar", "1", 135200); label(35, "_root.leftShield.bar", "21", 135300); m.tick(135310); m.tick(136000); expect({}, "still in the first quarter");
    label(35, "_root.leftShield.bar", "30", 136100); m.tick(136110); label(35, "_root.leftShield.bar", "60", 136400); m.tick(136410); m.tick(136900); expect({}, "health waits for the combo to end");
    m.tick(137020); expect({L"You: first bar 41 percent"}, "health after a quarter");
    label(35, "_root.leftShield.bar", "90", 137100); m.tick(137110); text(35, "_root.ComboNotifierLeft.hits.text", L"2", 137110);
    const uint32_t menus = m.menus_over_fight(); m.movie_opened(36, "ui_s_MainMenu"); m.tick(139000); expect({}, "nothing left over from the fight in the pause menu");
    if (m.menus_over_fight() != menus + 1) { std::puts("FAIL the pause menu counts as a menu over the fight"); return 1; } m.movie_closed(36); m.set_options({});
    const auto scene = [&](bool wanted, const char* what) { if (m.in_scene() != wanted) { std::printf("FAIL %s\n", what); std::exit(1); } };
    m.movie_opened(40, "ui_i_HealthHUD"); m.movie_opened(41, "ui_i_SM_Batman"); m.movie_opened(42, "ui_i_Stats"); scene(true, "entrance");
    label(40, "_root", "BuildOn", 135500); label(41, "_root.showAnim", "BuildOn", 135500); scene(false, "fight");
    label(41, "_root.showAnim", "BuildOff", 135510); scene(true, "super move"); label(41, "_root.showAnim", "BuildOn", 135520); scene(false, "after the super move");
    label(40, "_root.clash", "BuildOn", 135530); scene(true, "clash"); label(40, "_root.clash", "BuildOff", 135540); label(40, "_root", "BuildOff", 135540); scene(true, "after the bets"); label(40, "_root", "BuildOn", 135550); scene(false, "after the clash");
    label(42, "_root.WinAnim", "BuildOn", 135560); scene(true, "win pose"); label(40, "_root", "BuildOff", 135570); label(42, "_root.WinAnim", "BuildOff", 135570); scene(true, "until the next fight");
    text(40, "_root.info.timer.timeText.text", L"99", 135580); text(40, "_root.info.timer.timeText.text", L"98", 137200); scene(false, "the clock runs");
    label(40, "_root.rightShield.bar", "101", 137210); scene(false, "first bar lost"); label(40, "_root.rightHealth.bar", "101", 137220); scene(true, "knockout");
    m.tick(138500); said.clear();
    m.movie_opened(33, "ui_s_SplashScreen"); m.movie_opened(34, "ui_i_HealthHUD");
    text(34, "_root.rightClashResults.title.text", L"CLASH TIED", 136000); label(34, "_root.rightClashResults", "BuildOn", 136000); m.tick(136400);
    expect({}, "the demo fight is silent");
    // As logged on 2026-12-12: the game opens this movie with a small l.
    m.movie_opened(50, "ui_ps_ladder"); text(50, "_root.StageText.StageLabel.text", L"OPPONENT 1: ZOD", 140000); text(50, "_root.LadderTitle.LadderText.text", L"MYSTERY", 140000); m.tick(140400);
    expect({L"OPPONENT 1: ZOD"}, "next opponent on a ladder");
    m.movie_opened(51, "ui_ps_LadderSelect");
    for (int i = 0; i < 3; ++i) text(51, "_root.ListSelect.LadderLines.LineItem_" + std::to_string(i) + ".LeftText.Text", i ? L"HEROES ONLY" : L"CLASSIC", 141000);
    label(51, "_root.ListSelect.LadderLines.LineItem_1", "GainFocus", 141000); m.tick(141400); expect({L"HEROES ONLY, 2 of 3"}, "place in the ladder list");
    // Sweep of 2026-12-13, shapes from the scripts and, where a log had them, from the logs.
    const std::string sw = "_root.";
    m.movie_opened(60, "ui_s_legal"); text(60, "legal.varLine1", L"Game \u00A9 2013.", 150000); text(60, "legal.varLine2", L"DC LOGO.", 150000); m.tick(150300); expect({L"Game \u00A9 2013. DC LOGO."}, "copyright lines");
    text(60, sw + "saveWarning.message.text", L"This game saves.", 155000); expect({L"This game saves."}, "save warning");
    m.movie_opened(61, "ui_s_WBID");
    text(61, sw + "mainMenu.titleText.text", L"WBID", 156000); text(61, sw + "mainMenu.bodyText.text", L"About it.", 156000); text(61, sw + "legal.nav.text", L"[A] ACCEPT  [B] DECLINE", 156000);
    text(61, sw + "create.nav.text", L"[A] EDIT FIELD  [B] CANCEL  [Start] CREATE ACCOUNT", 156000); text(61, sw + "create.titleText.text", L"CREATE", 156000); m.tick(156400); expect({}, "account pages are silent while they load");
    label(61, sw + "mainMenu", "BuildOn", 157000); m.tick(157300); expect({L"WBID, About it."}, "account page when it opens"); label(61, sw + "mainMenu", "BuildOff", 157500);
    const std::wstring first(600, L'a'), second(600, L'b');
    text(61, sw + "legal.mainText.text", first + L"\n" + second, 158000); m.tick(158600); expect({}, "terms wait for their page");
    label(61, sw + "legal", "BuildOn", 159000); m.tick(159250); expect({L"[A] ACCEPT [B] DECLINE"}, "terms: buttons first"); m.tick(159500); expect({L"Part 1 of 2. " + first}, "terms: first part");
    for (uint32_t t = 160000; t < 160500; t += 100) m.function_called(61, sw + "legal.ScrollLegalDown", t);
    expect({L"Part 2 of 2. " + second}, "terms: one push, one part");
    m.function_called(61, sw + "legal.ScrollLegalDown", 162000); expect({L"End of the document"}, "terms: end"); m.function_called(61, sw + "legal.ScrollLegalUp", 163000); said.clear();
    press(164000, 90); expect({L"Part 1 of 2. " + first, second}, "terms: speech button reads on");
    label(61, sw + "legal", "BuildOff", 165000); label(61, sw + "create", "BuildOn", 165100); m.tick(165400); expect({L"CREATE", L"[Start] CREATE ACCOUNT"}, "create page with its own button"); m.movie_closed(61);
    m.movie_opened(62, "ui_c_msg_box_med"); text(62, sw + "msgBoxAnim.mainText.message", L"Connection lost.", 166000); label(62, sw + "msgBoxAnim.FrameTop.Pos", "TitleOn", 166000); text(62, sw + "msgBoxAnim.FrameTop.Pos.title.text", L"ERROR", 166000);
    m.function_called(62, sw + "msgBoxAnim.PlayBuildOnGeneric", 166010); m.tick(166100); expect({L"ERROR. Connection lost."}, "pop-up title first");
    text(62, sw + "msgBoxAnim.mainText.message", L"Connection lost. 9", 167000); m.tick(167400); expect({}, "counting down in a pop-up is silent"); m.movie_closed(62);
    // Tutorial and S.T.A.R. Labs displays
    m.movie_opened(63, "ui_i_ScenarioWidgets"); const std::string range = sw + "rangeCounter.rangeCounterAnim";
    text(63, range + ".counter.score.text", L"0", 170000); text(63, range + ".counter.total.text", L"3", 170000); m.tick(170300); expect({}, "counter before it is shown");
    label(63, range, "BuildOn", 171000); m.tick(171300); expect({L"0 of 3"}, "counter appears"); text(63, range + ".counter.score.text", L"1", 172000); label(63, range + ".counter", "Update", 172000); m.tick(172300); expect({L"1 of 3"}, "counter goes up");
    label(63, range, "BuildOff", 172500); text(63, range + ".counter.score.text", L"2", 172600); m.tick(172900); expect({}, "counter gone");
    label(63, sw + "moveHelper", "Success", 173000); expect({L"Correct"}, "tutorial move done");
    const std::string clock = sw + "Timer.TimerAnim"; text(63, clock + ".TimeGroup.Time.text", L"32", 174000); label(63, clock, "BuildOn", 174000); m.tick(174300); expect({L"Time 32"}, "mission clock appears");
    for (int i = 31; i >= 0; --i) text(63, clock + ".TimeGroup.Time.text", std::to_wstring(i), 175000 + (31 - i) * 1000);
    expect({L"30 seconds", L"10 seconds", L"5 seconds"}, "mission clock runs out");
    const std::string dots = sw + "LifeDots_1"; label(63, dots + ".Lives", "3_Dots", 210000); for (int i = 0; i < 3; ++i) label(63, dots + ".Lives.Dot_" + std::to_string(i), "BuildOn", 210000);
    text(63, dots + ".Lives.Text.txt", L"LIVES", 210000); m.tick(210300); expect({}, "lives before they are shown"); label(63, dots, "BuildOn", 211000); m.tick(211300); expect({L"LIVES, 3 lives left"}, "lives");
    label(63, dots + ".Lives.Dot_2", "LoseDot", 212000); label(63, dots + ".Lives.Dot_1", "LoseDot", 212010); m.tick(212300); expect({L"LIVES, 1 life left"}, "lives lost"); label(63, dots + ".Lives.Dot_0", "LoseDot", 213000); m.tick(213300); expect({L"LIVES, no lives left"}, "last life");
    text(63, sw + "WiggleKeys.Stick.Text_Key_L.KeyText", L"[Key_A]", 214000); text(63, sw + "WiggleKeys.Stick.Text_Key_R.KeyText", L"[Key_D]", 214000); label(63, sw + "WiggleKeys.Stick", "BuildOn", 214000); expect({L"Press in turn: [Key_A], [Key_D]"}, "keys to break free");
    label(63, sw + "WiggleStick.Stick", "BuildOn", 214500); expect({L"Move the stick left and right"}, "stick to break free");
    const std::string zone = sw + "ButtonZones.Zone_01"; text(63, zone + ".Button.DimButton.Btn.text", L"[X]", 215000); m.tick(215300); expect({}, "zone before it is shown");
    label(63, zone, "BuildOn", 216000); m.tick(216300); expect({L"[X]"}, "zone button"); label(63, zone + ".Button", "Activate", 217000); expect({L"[X]"}, "zone flashes");
    const std::string bar = sw + "MeterVertical_2.Orientation.MeterVerticalAnim.Buttons"; label(63, sw + "MeterVertical_1.Orientation.MeterVerticalAnim.Buttons", "Off", 218000); label(63, bar, "Show_1", 218000);
    for (const char* b : {"TopBtn", "BotBtn", "LeftBtn", "RightBtn"}) text(63, bar + "." + b + ".Btn.text", b[0] == 'T' ? L"[Y]" : L"[A]", 218000); 
    m.tick(218100); expect({L"[Y]"}, "meter with one button");
    text(63, sw + "textContainer2D.TextAnim.Text.Text.text", L"Press [A] to Continue", 219000); m.tick(219300); expect({}, "flat text before it is shown"); label(63, sw + "textContainer2D.TextAnim", "BuildOn", 220000); m.tick(220300); expect({L"Press [A] to Continue"}, "flat text"); m.movie_closed(63);
    m.movie_opened(64, "ui_i_practiceHUD"); const std::string hit = sw + "damageText.damageText.damageText"; const auto strike = [&](int n, const wchar_t* kind, const wchar_t* part, uint32_t t) {
        text(64, hit + std::to_string(n) + ".percent.text", part, t); text(64, hit + std::to_string(n) + ".description.text", kind, t); label(64, hit + std::to_string(n), "Trigger", t); };
    strike(0, L"HIGH", L"2.00%", 221000); strike(1, L"MID", L"6.32%", 221400); m.tick(221600); expect({}, "hits wait for the end of the combo"); m.tick(222500); expect({L"HIGH 2%, MID 6.32%"}, "height and damage of hits in practice"); m.movie_closed(64);
    // Online
    m.movie_opened(65, "ui_o_onlinePopups"); text(65, sw + "slotSelectionAnim.slotSelectionDesc.Text", L"Number of players", 223000); text(65, sw + "slotSelectionAnim.slotSelection.NumberText.Text", L"4", 223000); m.tick(223300); expect({}, "player count before it is shown");
    label(65, sw + "slotSelectionAnim", "BuildOn", 224000); m.tick(224300); expect({L"Number of players, 4"}, "player count"); text(65, sw + "slotSelectionAnim.slotSelection.NumberText.Text", L"5", 225000); m.tick(225100); expect({L"5"}, "player count changed");
    m.movie_opened(66, "ui_o_mainmenu"); const std::string news = sw + "bkgdWindow.ticker.tickerText.text"; text(66, news, L"News one", 226000); m.tick(226300); text(66, news, L"News two", 227000); m.tick(227300); text(66, news, L"News one", 228000); m.tick(228300); expect({L"News one", L"News two"}, "every news message once");
    m.movie_opened(67, "ui_o_koth"); text(67, sw + "screenWrapper.survivor.survivalText_1.txt_challengeTitle.text", L"Win a clash", 229000); m.tick(229300); label(67, sw + "screenWrapper.survivor.check_1", "on", 230000); expect({L"Win a clash", L"Win a clash, completed"}, "survivor line");
    m.movie_opened(68, "ui_ps_ArenaSelect"); text(68, sw + "screen.labels.P1VotePrompt.Option.voteText", L"PRESS [A] TO VOTE", 231000); label(68, sw + "screen.labels", "BuildOn", 231000); m.tick(231300); expect({}, "no vote offline"); label(68, sw + "screen.labels.P1VotePrompt", "BuildOn", 232000); m.tick(232300); expect({L"PRESS [A] TO VOTE"}, "vote online");
    std::puts("all passed");
}
