// SPDX-License-Identifier: GPL-3.0-only
// Feeds the reader the events its static analysis expects and checks the speech.
// The sequences are deduced from the game's files, not recorded from the running game.
#include <cstdio>

#include "wallet.h"
#include "reader.h"
#include "screens.h"

using namespace ija;

static int failed = 0;
static std::vector<std::wstring> said;

static std::string narrow(const std::wstring& s) { return {s.begin(), s.end()}; }
static void expect(const char* test, std::vector<std::wstring> wanted) {
    const bool ok = said == wanted;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", test);
    if (!ok) {
        ++failed;
        for (const auto& s : said) std::printf("       said   %s\n", narrow(s).c_str());
        for (const auto& s : wanted) std::printf("       wanted %s\n", narrow(s).c_str());
    }
    said.clear();
}

struct Game {
    Reader reader{[](const std::wstring& text, bool interrupt) { said.push_back((interrupt ? L"! " : L"") + text); }};
    uint32_t now = 1000;
    uintptr_t id = 0;
    std::string name;
    void open(uintptr_t movie, const char* movie_name) { id = movie; name = movie_name; reader.movie_opened(movie, name); }
    void use(uintptr_t movie, const char* movie_name) { id = movie; name = movie_name; }
    void text(const std::string& path, const wchar_t* value) { reader.text_set(id, name, "_root." + path, value, now); }
    void label(const std::string& clip, const char* value) { reader.label_played(id, name, clip.empty() ? "_root" : "_root." + clip, value, now); }
    void call(const std::string& path, const char* argument = "") { reader.function_called(id, name, "_root." + path, argument, now); }
    void wait(uint32_t ms) { for (uint32_t t = 0; t < ms; t += 15) { now += 15; reader.tick(now); } }
};

int main() {
    const std::string menu = "mainMenuShift.mainMenu.", line = menu + "menuLines.lineItem";
    {
        Game g;
        g.open(1, "Asset/ui_s_MainMenu.gfx");
        g.text(menu + "menuLines.parentText.parentText.Text", L"MAIN MENU");
        const wchar_t* items[] = {L"STORY", L"MULTIVERSE", L"FIGHT"};
        for (int i = 0; i < 3; ++i) {
            g.text(line + std::to_string(i) + ".menuItem.descText.Text", items[i]);
            g.text(menu + "menuShadow.menuLines.lineItem" + std::to_string(i) + ".menuItem.descText.Text", items[i]);
        }
        g.label(menu + "menuLines", "Lines3");
        g.label(menu + "menuLines.parentText", "BuildOn");
        g.label(line + "0.menuItem", "GainFocus");
        g.label(line + "0.menuItem.leftFocus.posAlign", "GainFocus");
        g.label("bottomLeftMsg", "BuildOn");
        g.text("bottomLeftMsg.message.text", L"Play the story.");
        g.wait(600);
        expect("menu opens", {L"! MAIN MENU, STORY, Play the story. 1 of 3"});
        g.label(line + "0.menuItem", "LoseFocus");
        g.label(line + "1.menuItem", "GainFocus");
        g.label(line + "1.menuItem.newIndicator", "On");
        g.text("bottomLeftMsg.message.text", L"Fight for gear.");
        g.wait(600);
        expect("next item, new", {L"! MULTIVERSE, new, Fight for gear. 2 of 3"});
        g.label(line + "1.menuItem", "LoseFocus");
        g.label(line + "2.menuItem", "GainFocus");
        g.label(line + "2.menuItem.lockedState", "Locked");
        g.wait(30);
        g.label(line + "2.menuItem", "LoseFocus");
        g.label(line + "0.menuItem", "GainFocus");
        g.wait(300);
        expect("fast movement says only the last item", {L"! STORY, 1 of 3"});
        g.reader.speech_button(true, g.now); g.wait(100); g.reader.speech_button(false, g.now);
        expect("speech button repeats", {L"! STORY, 1 of 3"});
        g.text("localPlayer.gamertag.gamertagText.text", L"somebody");
        g.wait(600);
        expect("account name is silent", {});
    }
    {
        Game g;
        g.open(1, "ui_c_MsgBox");
        g.reader.token_learned(L"Confirm", L"A");
        g.reader.token_learned(L"Cancel", L"vk1B_INT");
        const std::string nav = "msgBoxAnim.navigationGroup.Pos.option";
        g.text("msgBoxAnim.mainText.title", L"Quit");
        g.text("msgBoxAnim.mainText.messaging", L"Are you sure?");
        g.text(nav + "LeftButton", L"[Confirm]");
        g.text(nav + "Left", L"Yes");
        g.call("ShowOptionLeft");
        g.text(nav + "RightButton", L"[Cancel]");
        g.text(nav + "Right", L"No");
        g.call("ShowOptionRight");
        g.text(nav + "Center", L"old text");
        g.call("HideOptionCenter");
        g.call("PlayBuildOnGeneric");
        g.wait(400);
        expect("message box with its buttons", {L"! Quit, Are you sure? Yes: A, No: Escape"});
        g.call("PlayBuildOffGeneric");
        g.wait(400);
        g.call("PlayBuildOnGeneric");
        g.wait(400);
        expect("same box again", {L"! Quit, Are you sure? Yes: A, No: Escape"});
    }
    {
        Game g;
        g.open(1, "ui_s_Options");
        const std::string grid = "BaseOptionsScreen.Elements.GridSelectInterface.", cell = grid + "Cell_";
        g.label("BaseOptionsScreen.Elements.GridSelectInterface", "Cells5");
        for (int i = 0; i < 5; ++i) g.text(cell + std::to_string(i) + ".FocusElement.ToggleInterface.ToggleElement.ToggleText.Text", i == 2 ? L"Subtitles" : L"Other");
        g.text(cell + "2.FocusElement.ToggleInterface.ToggleElement.Value.ValueText", L"Off");
        g.label(cell + "2.FocusElement", "Gain_Focus");
        g.wait(300);
        expect("option with value", {L"! Subtitles, Off, 3 of 5"});
        g.text(cell + "2.FocusElement.ToggleInterface.ToggleElement.Value.ValueText", L"On");
        g.wait(300);
        expect("only the new value", {L"! On"});
    }
    {
        Game g;
        g.open(1, "ui_ps_CharGrid");
        const std::string cells = "playerSelectPos.playerSelectGrid.cells.Cell_";
        for (const char* clip : {"playerSelectPos.playerSelectGrid", "playerSelectPos.playerSelectGrid.P1module", "playerSelectPos.playerSelectGrid.P2module",
                                 "playerSelectPos.playerSelectGrid.P1module.charNameVis", "playerSelectPos.playerSelectGrid.P2module.charNameVis"}) g.label(clip, "BuildOn");
        g.label(cells + "4.Cell.highlightP1", "GainFocus");
        g.text("playerSelectPos.playerSelectGrid.P1module.charNameVis.nameText.Text", L"BATMAN");
        g.wait(300);
        expect("fighter select", {L"! Player 1, BATMAN"});
        g.label(cells + "4.Cell.highlightP1", "LoseFocus");
        g.label(cells + "5.Cell.highlightP1", "GainFocus");
        g.text("playerSelectPos.playerSelectGrid.P1module.charNameVis.nameText.Text", L"THE FLASH");
        g.wait(300);
        expect("next fighter", {L"! THE FLASH"});
        g.text("playerSelectPos.playerSelectGrid.P2module.charNameVis.nameText.Text", L"BANE");
        g.wait(300);
        expect("other player's fighter", {L"! Player 2, BANE"});
        const std::string gear = "playerSelectPos.playerSelectGrid.P1module.CAPSelect.Cell_";
        g.text(gear + "0.gearName.Text", L"DEFAULT");
        g.text(gear + "1.gearName.Text", L"LOADOUT 1");
        g.label(gear + "0.backing", "Unselected");
        g.label(gear + "1.backing", "Selected");
        g.wait(300);
        expect("loadout", {L"! LOADOUT 1, 2 of 2"});
        g.open(2, "ui_ps_ArenaSelect");
        g.label("", "BuildOn");
        g.label("grid.p1ArenaName", "BuildOn");
        g.call("grid.cell3.SetHighlightState", "GainFocus");
        g.text("grid.p1ArenaName.arenaName.Text", L"GOTHAM CITY");
        g.wait(300);
        expect("arena", {L"! Player 1, GOTHAM CITY"});
    }
    {
        Game g;
        g.open(1, "ui_s_TowersProgression");
        g.label("", "BuildOn");
        g.label("baseScreen.infoVis", "BuildOn");
        g.label("baseScreen.infoVis.info", "BuildOn");
        g.text("baseScreen.infoVis.info.iconBox.oppNum.Text.Text", L"1");
        g.text("baseScreen.infoVis.info.iconBox.oppName.Text", L"CYBORG");
        for (int i = 0; i < 2; ++i) g.label("baseScreen.ladderCells.Cell_" + std::to_string(i), "BuildOn");
        for (int i = 0; i < 2; ++i) g.text("baseScreen.ladderCells.Cell_" + std::to_string(i) + ".playerCell.name.Text", i ? L"ROBIN" : L"CYBORG");
        g.label("baseScreen.ladderCells.Cell_0.playerCell", "SelectedTop");
        g.wait(300);
        g.label("baseScreen.ladderCells.Cell_0.playerCell", "SelectedToTop");
        g.label("baseScreen.ladderCells.Cell_1.playerCell", "BottomToSelected");
        g.wait(300);
        expect("tower cells", {L"! CYBORG, 1 of 2", L"! ROBIN, 2 of 2"});
    }
    {
        Game g;
        g.open(1, "ui_i_HUD_SuperMeter");
        g.label("", "Left");
        g.open(2, "ui_i_HUD_SuperMeter");
        g.label("", "Right");
        g.open(3, "ui_i_HUD_Health");
        g.text("HUDBase.top.timerVis.timer.text", L"90");
        g.text("HUDBase.top.timerVis.timer.text", L"89");
        g.wait(30);
        g.use(1, "ui_i_HUD_SuperMeter");
        for (int i = 0; i < 4; ++i) g.label("vis.meterFill.overlay0" + std::to_string(i), i < 2 ? "Fill" : "Off");
        g.use(2, "ui_i_HUD_SuperMeter");
        for (int i = 0; i < 4; ++i) g.label("vis.meterFill.overlay0" + std::to_string(i), i < 1 ? "Fill" : "Off");
        g.wait(400);
        expect("meter", {L"2 bars"});
        g.reader.set_health(0.75f, 0.5f);
        g.reader.set_position_source([] { return std::wstring(L"Opponent right, close"); });
        g.reader.speech_button(true, g.now); g.wait(60); g.reader.speech_button(false, g.now);
        expect("speech button in a fight", {L"! Opponent right, close. You 75 percent, Opponent 50 percent, Meter 2 bars, Opponent 1, Time 89"});
        g.use(3, "ui_i_HUD_Health");
        g.label("HUDBase.top.leftPlayer.flawlessIndicator", "RedOn");
        g.reader.set_health(0, 0.5f); said.clear();
        g.reader.speech_button(true, g.now); g.wait(60); g.reader.speech_button(false, g.now);
        expect("between the two life bars", {L"! Opponent right, close. Your first bar is empty, Opponent 50 percent, Meter 2 bars, Opponent 1, Time 89"});
        g.reader.set_health(1, 0.5f); g.reader.set_health(0, 0.5f);
        g.reader.speech_button(true, g.now); g.wait(60); g.reader.speech_button(false, g.now);
        expect("the second life bar is empty", {L"! Opponent right, close. You 0 percent of the last bar, Opponent 50 percent, Meter 2 bars, Opponent 1, Time 89"});
        g.reader.set_health(0.75f, 0.5f); g.wait(30);
        g.open(4, "ui_i_HUD_General");
        g.text("rightComboCounter.hitAmount.rightText.Text", L"2");
        g.text("rightComboCounter.damageAmount.rightText.Text", L"8.50%");
        g.label("rightComboCounter", "Start");  // on the side of the one who is hit
        g.wait(300);
        g.text("rightComboCounter.hitAmount.rightText.Text", L"5");
        g.text("rightComboCounter.damageAmount.rightText.Text", L"21.30%");
        g.wait(1200);
        g.label("rightComboCounter", "Finish");
        g.text("rightComboCounter.hitAmount.rightText.Text", L"5");  // the game writes it once more
        g.wait(4000);
        expect("own combo, once", {L"5 hits, 21.30% damage"});
        g.text("rightComboCounter.hitAmount.rightText.Text", L"2 HITS"); g.text("rightComboCounter.damageAmount.rightText.Text", L"168.72");
        g.label("rightComboCounter", "Start"); g.wait(7500);
        expect("super: silent while its scene pauses between hits", {});
        g.text("rightComboCounter.hitAmount.rightText.Text", L"18 HITS"); g.text("rightComboCounter.damageAmount.rightText.Text", L"548.34"); g.wait(400);
        g.label("rightComboCounter", "Finish"); g.wait(100);
        expect("super: the whole combo", {L"18 HITS, 548.34 damage"});
        g.text("leftComboCounter.hitAmount.leftText.Text", L"3 HITS");
        g.label("leftComboCounter", "Start");
        g.label("leftComboCounter", "Finish");
        expect("combo of the opponent", {L"Opponent 3 HITS"});
        g.text("rightNotification.notification.rightTitleText.text", L"FIRST HIT");
        g.label("rightNotification", "BuildOn");
        g.wait(400);
        expect("opponent's message", {L"Opponent: FIRST HIT"});
        // as logged 2026-12-13: buttons written at the start, roles and BuildOnN during the scene, then Start; no "Wager"
        for (int i = 1; i <= 4; ++i) g.text("clashVis.buttonsLeft.button" + std::to_string(i) + ".button.buttonText", i == 1 ? L"[!1X]" : i == 2 ? L"[!1Y]" : i == 3 ? L"[!1A]" : L"[!1B]");
        g.label("clashVis.buttonsLeft", "BuildOn2");
        g.label("clashVis.iconLeft.iconState", "Defender");
        g.label("clashVis", "Start");
        g.wait(300);
        expect("clash", {L"! Clash, you defend, 2 bars. Bet: X, Y"});
        g.text("clashVis.revealLeft.countText", L"2");
        g.text("clashVis.revealRight.countText", L"1");
        g.label("clashVis", "Reveal");
        g.wait(300);
        expect("clash bets", {L"! You bet 2, opponent 1"});
        g.use(3, "ui_i_HUD_Health");
        g.text("HUDBase.interactableLeft.buildOnButton.button.text", L"[RSH]");
        g.label("HUDBase.interactableLeft.transitionIconFlip.transitionIconVis", "On");
        g.wait(100);
        expect("interactive object", {L"Interact, Right Shoulder"});
    }
    {
        Game g;
        g.open(1, "ui_i_HUD_General");
        g.open(2, "ui_i_HUD_Health");
        g.use(1, "ui_i_HUD_General");
        g.label("attractLogo", "BuildOn");
        g.text("rightNotification.notification.rightTitleText.text", L"FIRST HIT");
        g.use(2, "ui_i_HUD_Health");
        g.text("HUDBase.top.timerVis.timer.text", L"240");
        g.text("HUDBase.top.timerVis.timer.text", L"239");
        g.open(3, "ui_i_EndRound");
        g.text("matchRewardsBase.rewardsVisLeft.rewardInfo.gearName.Text", L"MATCH REWARDS");
        g.wait(2000);
        expect("recorded: the fight behind the title screen is silent", {});
        if (g.reader.is_fighting()) { ++failed; std::printf("FAIL demo counts as a fight\n"); }
        g.label("matchRewardsBase.rewardsVisLeft.rewardInfo", "1Rewards");
        g.label("matchRewardsBase.rewardsVisLeft.rewardInfo.rewardItem0.rewardState", "Icon");
        g.label("matchRewardsBase.rewardsVisLeft.rewardInfo.rewardItem1.rewardState", "Icon");
        g.text("matchRewardsBase.rewardsVisLeft.rewardInfo.rewardItem0.rewardState.rewardName.Text", L"Credits");  // the movie opens the line itself
        g.text("matchRewardsBase.rewardsVisLeft.rewardInfo.rewardItem1.rewardState.rewardName.Text", L"left over");
        g.label("matchRewardsBase.rewardsVisLeft", "BuildOn");
        g.wait(400);
        expect("rewards when they appear", {L"MATCH REWARDS, Credits"});
    }
    {
        Game g;
        g.open(1, "ui_ps_SkinSelect");
        g.text("skinSelect_P1.panelHeader.headerText.Text", L"Default");
        g.label("skinSelect_P1", "BuildOn");
        for (int i = 0; i < 3; ++i) g.label("skinSelect_P1.Cell_" + std::to_string(i) + ".skin", i ? "LoseFocus" : "GainFocus");
        g.wait(300);
        expect("shader picker opens", {L"! Player 1, Default"});
        g.label("skinSelect_P1.Cell_0.skin", "LoseFocus");
        g.label("skinSelect_P1.Cell_1.skin", "GainFocus");
        g.text("skinSelect_P1.panelHeader.headerText.Text", L"Crimson");
        g.wait(300);
        expect("shader under the cursor", {L"! Crimson"});
        g.open(2, "ui_s_ThankYou");
        g.label("", "BuildOn");
        g.text("textVis.text", L"Thank you");
        g.label("textVis", "On");
        g.wait(400);
        expect("root label shows the movie", {L"Thank you"});
    }
    {
        Game g;
        g.open(1, "ui_o_ChatLobbyPlayers");
        const std::string list = "BaseElementInterface.Elements.PlayerListInterfaceElement.PlayerListContainerElement.PlayerListGridSelectElement.Cell_";
        const std::string account = ".FocusElement.PlayerModuleElement.gamertag.gamertagText.text";
        for (const char* clip : {"BaseElementInterface", "BaseElementInterface.Elements.PlayerListInterfaceElement"}) g.label(clip, "BuildOn");
        g.text(list + "0" + account, L"First");
        g.text(list + "1" + account, L"Second");
        g.text(list + "1.info.winLossTitle.text", L"WINS/LOSSES");
        g.text(list + "1.info.winLossValue.text", L"3/4");
        g.label(list + "1.status.iconColor.icon.afkState", "On");
        g.wait(600);
        said.clear();
        g.label(list + "0", "SnapToLoseFocus");
        g.label(list + "1", "GainFocus");
        g.wait(300);
        expect("lobby row", {L"! Second, WINS/LOSSES, 3/4, away"});
        g.text(list + "1" + account, L"Third");
        g.text(list + "1.info.winLossValue.text", L"9/0");
        g.wait(300);
        expect("lobby list scrolls under the cursor", {L"! Third, WINS/LOSSES, 9/0, away"});
    }
    {
        const std::string gimmick = "gimmickVis.clashVis.gimmick.";
        Game g;
        const auto fight = [&](const char* own, const char* other) {
            g.open(1, "ui_i_HUD_Health");
            g.open(2, own);
            g.open(3, other);
            g.label("", "Right");
            g.use(2, own);
            g.label(gimmick + "meter", "TriggerFillReady");
            g.use(1, "ui_i_HUD_Health");
            g.call("HUDBase.SetHealth", "1");
            g.wait(100);
            expect("power display before the fight", {});
        };
        fight("ui_i_GM_Superman", "ui_i_GM_Cheetah");
        g.use(2, "ui_i_GM_Superman");
        g.label(gimmick + "icon", "ReadyToActive");
        expect("power on", {L"Power on"});
        g.label(gimmick + "meter", "TriggerBeginFill");
        g.label(gimmick + "icon", "ActiveToFilling");
        expect("power over", {L"Power over"});
        g.label(gimmick + "icon", "FillingToReady");
        g.label(gimmick + "meter", "TriggerFillReady");
        expect("power ready once", {L"Power ready"});
        g.use(3, "ui_i_GM_Cheetah");
        g.label(gimmick + "iconShake.iconGuts", "ReadyToActive");
        g.label(gimmick + "meter", "TriggerBeginFill");
        g.label(gimmick + "iconShake.iconGuts", "ActiveToFilling");
        g.label(gimmick + "meter", "TriggerFillReady");
        expect("opponent's power: on and over only", {L"Opponent: Power on", L"Opponent: Power over"});
        fight("ui_i_GM_Superman", "ui_i_GM_RedHood");
        g.use(3, "ui_i_GM_RedHood");
        g.label(gimmick + "icon", "ReadyToActive"); g.wait(400); g.label(gimmick + "icon", "ActiveToReady"); g.wait(1200);
        expect("Red Hood's power as a quick move is silent", {});
        g.label(gimmick + "icon", "ReadyToActive"); g.wait(1200); g.label(gimmick + "icon", "ActiveToReady"); g.wait(100);
        expect("Red Hood's power held", {L"Opponent: Power on", L"Opponent: Power over"});
        fight("ui_i_GM_BlackCanary", "ui_i_GM_WonderWoman");
        g.use(2, "ui_i_GM_BlackCanary");
        g.label(gimmick + "visualiserMaster", "UnavailableToLow");
        g.label(gimmick + "visualiserMaster", "LowToMed");
        g.label(gimmick + "visualiserMaster", "Use");
        expect("power in steps", {L"Power low", L"Power medium"});
        g.use(3, "ui_i_GM_WonderWoman");
        g.label(gimmick + "iconVis.icon1", "Ready");
        g.label(gimmick + "iconVis.icon1", "Hestia");
        g.label(gimmick + "iconVis.icon1", "HestiaOut");
        expect("blessing", {L"Opponent: Hestia on", L"Opponent: Hestia over"});
        for (const char* label : {"Demeter", "DemeterOut"}) for (const char* icon : {"iconVis.icon1", "iconVis.icon2"}) g.label(gimmick + icon, label);
        expect("one blessing on two icons", {L"Opponent: Demeter on", L"Opponent: Demeter over"});
        fight("ui_i_GM_Batman", "ui_i_GM_Deadshot");
        g.use(2, "ui_i_GM_Batman");
        const std::string bat = "gimmickVis.clashVis.batGimmick.batMeter";
        g.label(bat + "1.fillState", "BecomeAvailable");
        g.label(bat + "2.fillState", "Empty");
        g.label(bat + "3.fillState", "Empty");
        g.label(bat + "2.fillState", "BecomeAvailable");
        expect("charges", {L"Charge ready", L"2 of 3 charges"});
        g.use(3, "ui_i_GM_Deadshot");
        g.label(gimmick + "iconVis", "TriggerActiveFire");
        g.label(gimmick + "iconVis", "TriggerBeginFill");
        expect("ammunition", {L"Opponent: Fire on", L"Opponent: Power over"});
    }
    {
        Game g;
        g.open(1, "ui_s_Towers");
        const std::string group = "baseScreen.groupSelect.", lines = group + "menuNav.menuVis.menuLines";
        for (const std::string& clip : {std::string("baseScreen.groupSelect"), group + "menuNav.menuVis"}) g.label(clip, "BuildOn");
        g.label(lines, "Lines2");
        const wchar_t* names[] = {L"Battle Simulator", L"Metropolis"};
        for (int i = 0; i < 2; ++i) {
            const std::string n = std::to_string(i);
            g.label(lines + ".lineItem" + n, "BuildOn");
            g.text(lines + ".lineItem" + n + ".menuItem.centerJust.text", names[i]);
            g.label(group + "timerModule.timer" + n, "BuildOn");
            g.text(group + "timerModule.timer" + n + ".timerColor.TextItem.Text", i ? L"2:10:00" : L"");
            g.label(group + "timerModule.timer" + n + ".threatMeter", i ? "level3" : "level1");
        }
        g.wait(2000);
        said.clear();
        g.label(lines + ".lineItem1.menuItem", "GainFocus");
        g.wait(300);
        expect("multiverse group with its timer", {L"! Metropolis, 2:10:00, threat level 3, 2 of 2"});
        const std::string details = "baseScreen.towerSelect.eventDetailsLocation.eventDetails";
        g.label("baseScreen.towerSelect", "BuildOn");
        g.label(details, "Req2");
        g.text(details + ".eventLine2.event.Text", L"left over");
        g.text(details + ".eventLine0.event.Text", L"Win a match");
        g.text(details + ".eventLine1.event.Text", L"Level 5");
        g.text(details + ".eventLine0.rewardCount.Text", L"100");
        g.label(details + ".eventLine0", "Complete");
        g.label(details + ".eventLine1", "Incomplete");
        g.wait(2000);
        expect("event: line by line, no left-overs", {L"Win a match, complete, 100, Level 5, not complete"});
    }
    {
        Game g;
        g.open(1, "ui_s_TowersProgression");
        g.label("", "BuildOn");
        for (const char* clip : {"baseScreen", "baseScreen.infoVis", "baseScreen.ladderCells.Cell_1"}) g.label(clip, "BuildOn");
        g.label("baseScreen.ladderCells.Cell_1.playerCell.iconDefeated", "On");
        g.label("baseScreen.ladderCells.Cell_1.playerCell", "TopToSelected");
        const std::string mod = "baseScreen.infoVis.info.infoBox.modifiers.modifier_";
        g.label("baseScreen.infoVis.info.infoBox.modifiers", "Mod2");
        g.text("baseScreen.infoVis.info.iconBox.oppName.Text", L"Bane");
        for (const char* n : {"0", "1"}) g.label(mod + n, "On");
        g.text(mod + "0.modName.Text", L"Meteors"); g.text(mod + "1.modName.Text", L"Ice");
        g.text(mod + "0.modDesc.Text", L"Rocks fall."); g.text(mod + "1.modDesc.Text", L"It is cold.");
        g.wait(2000);
        expect("tower opponent", {L"! Bane, defeated, Meteors, Rocks fall. Ice, It is cold."});
    }
    {   // as logged in the first Multiverse session, 2026-12-12
        Game g;
        g.open(1, "ui_s_Towers");
        const std::string lines = "baseScreen.towerSelect.menuNav.menuVis.menuLines.lineItem", details = "baseScreen.towerSelect.eventDetailsLocation.eventDetails";
        g.label("", "BuildOn");
        g.label("baseScreen.towerSelect", "BuildOn");
        g.text(details + ".eventHeader.header.Text", L"REQUIREMENTS");
        for (int i = 3; i < 10; ++i) g.label(lines + std::to_string(i) + ".menuItem", "Hide");
        const auto event = [&](int from, int to, const wchar_t* title, const wchar_t* need, const char* frame) {
            if (from != to) g.label(lines + std::to_string(from) + ".menuItem", "LoseFocus");
            g.label(lines + std::to_string(to) + ".menuItem", "GainFocus");
            g.label("baseScreen.eventsAll.event" + std::to_string(to), "GainFocus");
            g.text("baseScreen.eventsAll.event" + std::to_string(to) + ".eventColor.eventLength.rungTop.eventNum.Text", L"3");
            g.text(details + ".eventDesc.eventTitle.Text", title);
            g.text(details + ".eventLine0.event.Text", need);
            g.label(details, frame);
            g.wait(2000);
        };
        g.text(details + ".eventLine1.event.Text", L"LEVEL 5");
        g.label(details + ".rewardBox.chestReward0", "Rewards3Size");
        g.text(details + ".rewardBox.chestReward0.chestText.Text", L"BRONZE");
        g.text(details + ".rewardBox.chestReward0.scoreText.Text", L"140,000 pts");
        g.label(details + ".rewardBox.chestReward0.chestType.checkMark", "On");
        event(0, 0, L"FIRST", L"ONCE", "3");
        event(0, 1, L"SECOND", L"FIRST MUST BE COMPLETED", "2");
        expect("tower events: name first, rows by frame number", {L"! FIRST, REQUIREMENTS, ONCE, LEVEL 5, BRONZE, 140,000 pts, complete, 1 of 3", L"! SECOND, REQUIREMENTS, FIRST MUST BE COMPLETED, BRONZE, 140,000 pts, complete, 2 of 3"});
    }
    {   // as logged when the first mother box was opened, 2026-12-12
        Game g;
        g.open(1, "ui_s_LootChestUnlock");
        g.label("", "BuildOn");
        g.label("chestSelect", "BuildOn");
        g.text("chestSelect.charHeader.Text", L"MOTHER BOX");
        g.text("chestSelect.charHeader2.Text", L"GUILD MOTHER BOX");
        g.text("chestSelect.priceVis.price.descText", L"PRICE:");
        for (const char* n : {"1", "2", "6"}) {
            const std::string cell = std::string("chestSelect.cell") + n + ".details";
            g.text(cell + ".title.titleText", *n == '2' ? L"GOLD" : L"SILVER");
            g.text(cell + ".count.countText", *n == '1' ? L"4" : L"0");
            g.label(cell, *n == '1' ? "Unlocked" : "Locked");
        }
        g.label("chestSelect.priceVis.price.currencyIcon", "Guild");
        g.text("chestSelect.priceVis.price.priceColor.priceText", L"0 / 2,500");
        g.label("chestSelect.priceVis", "BuildOn");
        g.label("chestSelect.cell6", "GainFocus");
        g.wait(2000);
        expect("guild mother box with its price", {L"! SILVER GUILD MOTHER BOX, 0, PRICE: 2,500 GUILD CREDITS, you have 0, 3 of 3"});
        g.label("chestSelect.priceVis", "BuildOff");
        g.label("chestSelect.cell6", "LoseFocus");
        g.label("chestSelect.cell1", "GainFocus");
        g.wait(2000);
        expect("boxes left to open", {L"! SILVER MOTHER BOX, 4, open these before you can buy more, 1 of 3"});
        const std::string cell = "lootDrops.lootDropCells.cell0", card = cell + ".cellVis.items.gearModule";
        g.text(card + ".xStatTitle.titleText.Text", L"AUGMENT");
        g.text(card + ".statsLine.strStat.titleText.Text", L"STRENGTH");
        g.text(card + ".statsLine.defStat.titleText.Text", L"DEFENSE");
        g.text(card + ".gearName.Text", L"Puttees");
        g.text(card + ".characterText.Text", L"CHEETAH LEGS");
        g.text(card + ".level.Text", L"2");
        g.text(card + ".sellPrice.Text", L"SELL PRICE: 44");
        g.text(card + ".rarityState.rarityText.Text", L"COMMON");
        g.text(card + ".statsLine.strStat.statState.statText.Text", L"13 (+13)");
        g.text(card + ".statsLine.defStat.statState.statText.Text", L"0");
        g.label(card + ".xStatTitle", "Disabled");
        g.label(cell + ".cellVis", "On");
        g.label(cell + ".cellVis.items", "ShowGear");
        g.label("wallet", "BuildOn");
        g.text("wallet.walletPos.entryCoins.addition.Text", L"+1,898");
        g.label("wallet.walletPos.entryCoins", "BuildOnAdd");
        g.label(cell, "GainFocus");
        g.wait(2000);
        const wchar_t* line = L"! Puttees, CHEETAH LEGS, level 2, COMMON, STRENGTH 13 (+13), SELL PRICE: 44";
        expect("gear from a mother box", {std::wstring(line) + L", +1,898 CREDITS"});
        g.label(card, "Expand");
        g.wait(1000);
        g.label("wallet", "BuildOff");
        g.label(card, "Collapse");
        g.label("wallet", "BuildOn");
        g.wait(2000);
        expect("its details opened and closed", {line, line});
        g.text("buttons.navText.Text", L"[Y] EQUIP CURRENT GEAR PIECE   [A] SHOW DETAILS   [B] BACK");
        g.label("buttons", "BuildOn");
        g.wait(1000);
        expect("what the buttons do with gear from a box", {L"Y EQUIP CURRENT GEAR PIECE, A SHOW DETAILS"});
        g.label(cell, "LoseFocus"); g.label(cell, "GainFocus");
        g.wait(1000);
        expect("equipping is said with every piece that allows it", {std::wstring(line) + L", Y EQUIP CURRENT GEAR PIECE"});
        g.text("buttons.navText.Text", L"   [A] SHOW DETAILS   [B] BACK");
        g.label(cell, "LoseFocus"); g.label(cell, "GainFocus");
        g.wait(1000);
        expect("and not with the others", {line});
        g.label("buttons", "BuildOff"); g.label(cell, "LoseFocus");
        g.text("buttons.navText.Text", L"");
        g.label("chestSelect.cell1", "LoseFocus"); g.label("chestSelect.cell1", "GainFocus");
        g.wait(1000);
        expect("boxes left to open: the reminder came once", {L"! SILVER MOTHER BOX, 4, 1 of 3"});
        g.text("buttons.navText.Text", L"[Y] BUY MOTHER BOX");
        g.label("buttons", "BuildOn");
        g.label("chestSelect.cell1", "LoseFocus"); g.label("chestSelect.cell2", "GainFocus");
        g.wait(1000);
        expect("a box to buy", {L"! GOLD MOTHER BOX, 0, Y BUY MOTHER BOX, 2 of 3"});
    }
    {
        Game g;
        g.open(1, "ui_s_GearCharacterSelect");
        g.text("charSelectVis.characters.Cell_0.name.Text", L"AQUAMAN");
        g.label("charSelectVis.characters.Cell_0", "GainFocus");
        g.wait(2000);
        expect("gear fighters stay silent while closed", {});
    }
    {   // as logged after the second tutorial tower, 2026-12-12
        Game g;
        g.open(1, "ui_s_EventResults");
        g.label("", "BuildOn");
        g.text("panelPos.circleGraphics.header.Text", L"TOTAL POINTS");
        g.text("panelPos.circleGraphics.points.Text", L"0");
        const auto row = [&](const std::string& line, const wchar_t* name, const wchar_t* figure) {
            g.label(line, "On");
            const std::string inner = line.find("goal") == std::string::npos ? line + ".lineItemAnim" : line;
            g.text(inner + ".statText.Text", name);
            g.text(inner + ".LevelText.Text", figure);
        };
        row("panelPos.panel1.lineItem6", L"FINISHES", L"0 x 25,000 pts");
        row("panelPos.panel1.lineItem7", L"PERFECT MATCH", L"0 x 25,000 pts");
        row("panelPos.panel3.goalLineItem0", L"GOAL 140,000 pts", L"BRONZE MOTHER BOX");
        row("panelPos.panel3.goalLineItem1", L"GOAL 150,000 pts", L"SILVER MOTHER BOX");
        g.wait(1000);
        for (int i = 1; i < 30; ++i) { g.text("panelPos.circleGraphics.points.Text", std::to_wstring(i * 5000).c_str()); g.wait(100); }
        g.label("panelPos.panel3.goalLineItem0", "Activate");
        g.label("panelPos.panel3", "Award1");
        g.wait(2000);
        expect("results: equal figures kept, only the total", {L"FINISHES: 0 x 25,000 pts, PERFECT MATCH: 0 x 25,000 pts, GOAL 140,000 pts: BRONZE MOTHER BOX, GOAL 150,000 pts: SILVER MOTHER BOX",
            L"Goals reached: BRONZE MOTHER BOX", L"TOTAL POINTS 145000"});
    }
    {
        Game g;
        g.open(1, "ui_i_EndRound");
        g.label("", "BuildOn");
        const std::string vis = "gearBaseLeft.gearVis0", card = vis + ".gearVis.gearCard.module";
        g.text(vis + ".gearVis.gearAcquired.newGearText.Text", L"NEW GEAR ACQUIRED");
        g.text(card + ".statsLine.strStat.titleText.Text", L"STRENGTH");
        g.text(card + ".gearName.Text", L"Mask");
        g.text(card + ".characterText.Text", L"BATMAN HEAD");
        g.text(card + ".level.Text", L"6");
        g.text(card + ".statsLine.strStat.statState.statText.Text", L"78 (+78)");
        g.label(vis + ".gearVis", "BuildOn");
        g.wait(1000);
        g.label(vis, "GainFocus");
        g.wait(2000);
        expect("gear after a fight", {L"NEW GEAR ACQUIRED", L"! Mask, BATMAN HEAD, level 6, STRENGTH 78 (+78)"});
        g.reader.token_learned(L"Y", L"vk57_INT");
        g.reader.token_learned(L"Y", L"Y");
        g.text("continueLeft.message.messageText", L"[Y] EQUIP");
        g.label("continueLeft", "BuildOn");
        g.wait(2000);
        expect("a pad again after the keyboard", {L"Y EQUIP"});
    }
    {
        Game g;
        g.open(1, "ui_i_movelist");
        const std::string base = "MoveListBaseLayer.Elements.", cells = base + "GridSelectInterface.Cell_", tabs = base + "PageNavLayer.NavigationInterfaceLayer.Cell_";
        for (const char* clip : {"", "MoveListBaseLayer", "MoveListBaseLayer.Elements"}) g.label(clip, "BuildOn");
        for (int i = 0; i < 2; ++i) { g.label(tabs + std::to_string(i), "Show"); g.text(tabs + std::to_string(i) + ".FocusElement.FocusText0.Text", i ? L"COMBO ATTACKS" : L"BASIC ATTACKS"); }
        g.reader.function_called(1, "ui_i_movelist", "_root." + base + "bar.Meter.SnapScrollBar", "(0 , 41.9355 )", g.now);
        g.label(base + "bar", "On");
        for (int i = 0; i < 13; ++i) { g.label(cells + std::to_string(i), "Show"); g.text(cells + std::to_string(i) + ".FocusElement.FocusText0.Text", (L"Move " + std::to_wstring(i + 1)).c_str()); }
        g.label(cells + "0", "GainFocus");
        g.label(tabs + "0", "GainFocus");
        g.wait(2000);
        expect("move list: kind first, whole length", {L"! BASIC ATTACKS, 1 of 2, Move 1, 1 of 31"});
    }
    {
        Game g;
        g.open(1, "ui_s_CAPCustomization");
        const std::string grid = "BaseScreen.customizeMain.Sections.grid.Cell_";
        for (const char* clip : {"", "BaseScreen", "BaseScreen.customizeMain", "BaseScreen.customizeMain.Sections"}) g.label(clip, "BuildOn");
        g.text("calloutVis.callouts.callout_4.calloutText.Text", L"Utility Belt");
        g.text(grid + "4.FocusElement.gearName.Text", L"Gotham Defender's Belt");
        g.text(grid + "7.FocusElement.gearName.Text", L"The Gotham Knight");
        for (const char* cell : {"4", "7"}) { g.label(grid + cell + ".FocusElement", "BuildOn"); g.label(grid + cell, "GainFocus"); g.wait(1000); g.label(grid + cell, "LoseFocus"); }
        expect("gear: the part of the body first", {L"! Utility Belt, Gotham Defender's Belt, 1 of 2", L"! Shader, The Gotham Knight, 2 of 2"});
    }
    {
        Game g;  // reported from Windows, 2026-12-13: the place was said, but not what is in it
        g.open(1, "ui_s_CAPCustomization");
        const std::string grid = "BaseScreen.customizeMain.Sections.grid.Cell_", loadout = "BaseScreen.loadoutModule.loadout";
        for (const char* clip : {"BaseScreen", "BaseScreen.customizeMain.Sections", "BaseScreen.loadoutModule"}) g.label(clip, "BuildOn");
        for (int i = 1; i < 4; ++i) g.text(loadout + std::to_string(i) + ".loadoutText.Text", (L"Loadout " + std::to_wstring(i)).c_str());
        const auto gear = [&](int cell, const wchar_t* name) { g.text(grid + std::to_string(cell) + ".FocusElement.gearName.Text", name); };
        gear(0, L"Cowl"); gear(1, L""); gear(5, L"Ability"); gear(6, L"Depth Charge"); gear(7, L"The Gotham Knight"); gear(8, L"Augments unlocks at LVL 30");
        for (const char* cell : {"5", "6"}) g.text(grid + cell + ".FocusElement.moveDesc.Text", L"");
        g.label(loadout + "1", "GainFocus");
        g.wait(1000);
        expect("loadout: what is in it", {L"! Loadout 1, Equipped: Cowl, Depth Charge, The Gotham Knight, 1 of 3"});
        g.label(loadout + "1", "LoseFocus");
        g.text("calloutVis.callouts.callout_1.calloutText.Text", L"Torso");
        for (const char* cell : {"1", "5", "6"}) { g.label(grid + cell, "GainFocus"); g.wait(500); g.label(grid + cell, "LoseFocus"); }
        expect("gear places with nothing in them", {L"! Torso, empty", L"! Ability, empty, 2 of 5", L"! Depth Charge, 3 of 5"});
    }
    // Tutorials: written from the program and the movies, not from a log.
    {
        Game g;
        g.reader.token_learned(L"Towards", L"TowardsLeft");
        g.reader.token_learned(L"Away", L"TowardsRight");
        g.open(1, "ui_i_Tutorial");
        const auto lesson = [&] {
            g.text("topMessage.title.text", L"ATTACK STRING");
            g.text("topMessage.mainText.textScaler.text", L"Press [FP] then [Towards][BP].");
            g.label("topMessage", "BuildOn");
        };
        lesson();
        g.wait(600);
        expect("lesson: instruction", {L"! ATTACK STRING, Press X then Toward, Y."});
        g.label("topMessage.counter", "BuildOn");
        for (const wchar_t* count : {L"1/3", L"2/3"}) { g.text("topMessage.counter.counterText.text", count); g.label("topMessage.successFlare", "Trigger"); g.wait(600); }
        expect("lesson: every success", {L"Correct", L"1/3", L"Correct", L"2/3"});
        g.label("topMessage", "BuildOff");
        g.wait(2000);
        lesson();
        g.wait(600);
        expect("lesson: the same instruction again, whole", {L"! ATTACK STRING, Press X then Toward, Y.", L"2/3"});
        g.reader.speech_button(true, g.now); g.wait(600); g.reader.speech_button(false, g.now);
        expect("lesson: holding the button says what to do now", {L"! ATTACK STRING, Press X then Toward, Y. 2/3"});
        g.text("topMessage.SlideOutMoreInfo.msg.text", L"Hold away to block.");
        g.label("topMessage.SlideOutMoreInfo", "BuildOn");
        g.wait(600);
        expect("lesson: extra hint", {L"Hold away to block."});
        for (int i = 0; i < 3; ++i) { const std::string q = "questTracker.questCount.quest" + std::to_string(i); g.text(q + ".summary.color.Text", i == 0 ? L"[Away] Step" : i == 1 ? L"Dash" : L"Jump"); g.label(q + ".summary", "Incomplete"); g.label(q, "BuildOn"); }
        g.label("questTracker.questCount", "Quests3");
        g.label("questTracker", "BuildOn");
        g.wait(600);
        expect("lesson: tasks", {L"Away Step, not complete, Dash, not complete, Jump, not complete"});
        g.label("questTracker.questCount.quest1.summary", "Complete");
        g.wait(600);
        expect("lesson: a task is done", {L"Dash, complete, 1 of 3"});
        // The list before had five tasks; the game leaves their texts in place and only plays "Quests3".
        for (int i = 3; i < 5; ++i) { const std::string q = "questTracker.questCount.quest" + std::to_string(i); g.text(q + ".summary.color.Text", L"Old task"); g.label(q + ".summary", "Complete"); }
        g.wait(600);
        said.clear();
        g.label("questTracker.questCount.quest2.summary", "Complete");
        g.wait(600);
        expect("lesson: tasks of the list before are not counted", {L"Jump, complete, 2 of 3"});
    }
    {
        // Order and times from a log of 2026-12-13; reported by a tester on 2026-12-14.
        Game g;
        using Move = ija::Reader::LessonMove;
        g.reader.set_button_hints(true);
        if (g.reader.lesson_command(Move::All)) said.push_back(L"outside a tutorial");
        g.open(1, "ui_i_Tutorial");
        g.open(2, "ui_s_TutorialWindows");
        g.use(1, "ui_i_Tutorial");
        const auto message = [&](const wchar_t* text) {
            g.text("mainMessage.promptText.text", L""); g.text("mainMessage.mainText.text", text); g.label("mainMessage", "BuildOn");
            g.wait(1170);
            g.text("mainMessage.promptText.text", L"[A] OK");
            g.wait(1000);
        };
        message(L"Blocking is your most basic defensive technique.");
        expect("lesson: the button does not cut the text off, and the stick is explained once",
               {L"! Blocking is your most basic defensive technique.", L"A OK", L"Right stick up and down go through the text, right stick click reads all of it"});
        message(L"Most attacks are Mid Attacks.");
        expect("lesson: the next text", {L"! Most attacks are Mid Attacks.", L"A OK"});
        g.reader.speech_button(true, g.now); g.wait(600); g.reader.speech_button(false, g.now);
        expect("lesson: Select repeats while the game does not need it", {L"! Most attacks are Mid Attacks. A OK"});
        g.label("mainMessage", "BuildOff");
        g.reader.lesson_command(Move::All);
        expect("lesson: between two texts", {L"! Nothing to read"});
        g.text("topMessage.counter.counterText.text", L"0 / 3"); g.label("topMessage.counter", "BuildOn");
        g.text("topMessage.title.text", L"Block 3 Mid Attacks"); g.text("topMessage.mainText.textScaler.text", L"[Away] Or [Down]");
        g.label("topMessage", "BuildOn");
        g.label("lowMsg.lowMsgVis", "BuildOn"); g.text("lowMsg.lowMsgVis.nav.Text", L"[Select] View Demo");
        g.wait(600);
        said.clear();
        g.reader.speech_button(true, g.now); g.wait(600); g.reader.speech_button(false, g.now);
        g.reader.speech_button(true, g.now); g.wait(100); g.reader.speech_button(false, g.now);
        expect("lesson: Select is the game's while it shows the demonstration", {});
        for (const Move move : {Move::Next, Move::Next, Move::Next, Move::Next, Move::Previous}) g.reader.lesson_command(move);
        expect("lesson: piece by piece", {L"! Block 3 Mid Attacks, Away Or Down, 1 of 3", L"! 0 / 3, 2 of 3", L"! Select View Demo, 3 of 3", L"! Select View Demo, 3 of 3", L"! 0 / 3, 2 of 3"});
        g.text("topMessage.counter.counterText.text", L"1 / 3"); g.wait(600); said.clear();
        g.reader.lesson_command(Move::Next); g.reader.lesson_command(Move::All); g.reader.read_screen();
        expect("lesson: keeps its place when the count changes; all of it", {L"! Select View Demo, 3 of 3", L"! Block 3 Mid Attacks, Away Or Down. 1 / 3. Select View Demo", L"! Block 3 Mid Attacks, Away Or Down. 1 / 3. Select View Demo"});
    }
    {
        Game g;
        g.open(1, "ui_s_Guilds");
        g.label("", "BuildOn"); g.label("baseScreen", "BuildOn"); g.label("baseScreen.joinGuildPage", "BuildOn");
        const std::string card = "baseScreen.joinGuildPage.navElements.recommendedGuilds.guildCard";
        for (int i = 0; i < 2; ++i) {
            const std::string c = card + std::to_string(i) + ".FocusElement.";
            g.text(c + "members.labelText", L"MEMBERS:"); g.text(c + "points.labelText", L"LVL REQ:"); g.text(c + "trophies.labelText", L"TROPHIES:");
            g.text(c + "guildName.Text", i ? L"Second" : L"First"); g.text(c + "motto.Text", i ? L"Hope" : L"");
            g.text(c + "points.numText", L"15"); g.text(c + "members.numText", L"49"); g.text(c + "trophies.numText", L"72");
        }
        g.wait(600);
        said.clear();
        g.label(card + "0", "GainFocus");
        g.wait(600);
        expect("guild card: each figure with its heading", {L"! First, LVL REQ: 15, MEMBERS: 49, TROPHIES: 72, 1 of 2"});
    }
    {
        Game g;
        g.open(1, "ui_s_TutorialWindows");
        const std::string row = "Screen.Grid.gridPos.Meter_";
        g.label("Screen.Grid.gridPos", "Three");
        g.text(row + "0.Button.Text", L"[FP]");
        g.text(row + "1.Button.Text", L"[FP]");
        g.text(row + "2.Button.Text", L"[Down],[Towards],[FP]");
        g.label("Screen", "BuildOn");
        g.wait(600);
        expect("combo: the steps", {L"3 steps: 1, X. 2, X. 3, Down, Toward, X"});
        const auto result = [&](int i, const char* label, const wchar_t* text) { g.label(row + std::to_string(i) + ".TextStateVis", label); g.text(row + std::to_string(i) + ".TextStateVis.hitText.Text", text); g.wait(150); };
        result(0, "Success", L"HIT");
        result(1, "Success", L"HIT");
        result(2, "Failure", L"TIMED OUT");
        expect("combo: which step failed", {L"! 1 HIT", L"! 2 HIT", L"! 3 TIMED OUT: Down, Toward, X"});
        for (int i = 0; i < 3; ++i) g.text(row + std::to_string(i) + ".TextStateVis.hitText.Text", L"");
        result(0, "Success", L"HIT");
        g.reader.speech_button(true, g.now); g.wait(600); g.reader.speech_button(false, g.now);
        expect("combo: next try, and the steps again", {L"! 1 HIT", L"! Step 1, X. Step 2, X. Step 3, Down, Toward, X"});
    }
    {
        Game g;
        g.open(1, "ui_s_TutorialHub");
        const std::string item = "Screen.subCategories.subScreen.details.lessonItem";
        for (const char* clip : {"", "Screen", "Screen.subCategories", "Screen.subCategories.subScreen"}) g.label(clip, "BuildOn");
        for (int i = 0; i < 2; ++i) {
            const std::string own = item + std::to_string(i);
            g.text(own + ".focusElement.lessonName.Text", i ? L"SPECIAL CANCEL TRIAL" : L"BLOCKING");
            g.label(own + ".focusElement.Icon", i ? "Trial" : "Lesson");
            g.label(own + ".focusElement.Icon.checkMark", i ? "Off" : "On");
            g.label(own, "Show");
        }
        g.label(item + "0", "GainFocus"); g.wait(600); g.label(item + "0", "LoseFocus"); g.label(item + "1", "GainFocus"); g.wait(600);
        expect("tutorial list: done or not", {L"! BLOCKING, complete, 1 of 2", L"! SPECIAL CANCEL TRIAL, trial, not complete, 2 of 2"});
    }
    {
        Game g;
        g.open(1, "ui_s_Brightness");
        const std::string row = "BaseBrightnessInterface.brightness.Cell_";
        for (const char* clip : {"", "BaseBrightnessInterface", "BaseBrightnessInterface.brightness"}) g.label(clip, "BuildOn");
        g.text(row + "0.sliderAnim.MeterLabel.Text", L"GAMMA"); g.text(row + "0.sliderAnim.sliderHead.value.text", L"50");
        g.text(row + "4.sliderAnim.MeterLabel.Text", L"DEFAULT"); g.text(row + "4.sliderAnim.sliderHead.value.text", L"0");
        g.wait(600); said.clear();
        g.label(row + "0", "GainFocus"); g.wait(600); g.label(row + "0", "LoseFocus"); g.label(row + "4", "GainFocus"); g.wait(600);
        expect("display settings: the button has no value", {L"! GAMMA, 50, 1 of 2", L"! DEFAULT, 2 of 2"});
    }
    {
        Game g;
        g.open(1, "ui_s_StoryQTE");
        g.text("baseScreen.leftPlayerNameTransitions.leftPlayerName.Text", L"GREEN ARROW");
        g.text("baseScreen.rightPlayerNameTransitions.rightPlayerName.Text", L"BLACK CANARY");
        g.text("baseScreen.messageVis.messageText.Text", L"CHOOSE");
        g.label("baseScreen.messageVis", "On");
        g.label("", "BuildOn");
        g.wait(600);
        g.label("baseScreen.stick.fill", "LeftGrow");
        g.wait(100);
        expect("story: choice between two fighters", {L"! Left: GREEN ARROW, Right: BLACK CANARY, CHOOSE", L"! GREEN ARROW"});
        g.label("baseScreen.leftPlayerNameTransitions", "BlinkOut");
        g.label("baseScreen.rightPlayerNameTransitions", "FadeOut");
        g.wait(100);
        expect("story: the choice was taken", {L"! GREEN ARROW, chosen"});
    }
    {
        Game g;
        g.open(1, "ui_s_LegalDocumentViewer");
        const std::string window = "LegalDocViewer.TextWindow.";
        std::wstring first, second;
        for (int i = 0; i < 60; ++i) first += L"First words. ";
        for (int i = 0; i < 60; ++i) second += L"Second words. ";
        first.pop_back(); second.pop_back();
        g.text("LegalDocViewer.Header.TitleTextElement.statsTitle.Text", L"LICENSE");
        g.text(window + "AgreementText.Text", (first + L"\r\n\r\n" + second + L"\n\nLast words.").c_str());
        g.text(window + "GridSelectInterface.Cell_0.ButtonText.Text", L"ACCEPT");
        g.label("LegalDocViewer", "BuildOn");
        g.label(window + "GridSelectInterface.Cell_0", "GainFocus");
        g.wait(1000);
        expect("licence: opens with its first part", {L"! ACCEPT", L"LICENSE", L"Part 1 of 3. " + first});
        for (int i = 0; i < 10; ++i) { g.call(window + "AgreementText.scrollWindowTextDown"); g.wait(16); }
        expect("licence: one push, one part", {L"! Part 2 of 3. " + second});
        g.wait(500);
        g.call(window + "AgreementText.scrollWindowTextDown"); g.wait(400);
        g.call(window + "AgreementText.scrollWindowTextDown"); g.wait(400);
        g.call(window + "AgreementText.scrollWindowTextUp"); g.wait(400);
        expect("licence: to the end and back", {L"! Part 3 of 3. Last words.", L"! End of the document", L"! Part 2 of 3. " + second});
        g.reader.read_screen();
        expect("licence: read on", {L"! Part 2 of 3. " + second, L"Last words."});
        size_t letters = 0;
        std::wstring word(50000, L'a');
        for (const auto& part : document_parts(word)) letters += part.size();
        if (letters != word.size()) { ++failed; std::puts("FAIL licence: nothing is lost"); }
    }
    {
        Game g;
        g.open(1, "ui_s_LegalDocumentViewer");
        g.label("LegalDocViewer.TextWindow", "image");
        g.label("LegalDocViewer", "BuildOn");
        g.wait(1000);
        expect("licence: as a picture", {L"This document is shown as a picture, so it cannot be read here."});
    }
    {
        Game g;
        g.open(1, "ui_s_Options");
        const std::string cell = "BaseOptionsScreen.Elements.GridSelectInterface.Cell_4", audio = cell + ".FocusElement.AudioToggleInterface.";
        g.label(cell + ".FocusElement", "AudioOn");
        g.text(audio + "ToggleElement.ToggleText", L"AUDIO PRESET");
        g.text(audio + "ToggleElement.Value.ValueText", L"TV SPEAKERS");
        g.text(audio + "Audio.AudioText.Text", L"For a TV.");
        g.label("BaseOptionsScreen", "BuildOn");
        g.label(cell, "GainFocus");
        g.wait(600);
        said.clear();
        g.text(audio + "ToggleElement.Value.ValueText", L"FULL RANGE");
        g.text(audio + "Audio.AudioText.Text", L"For large speakers.");
        g.wait(600);
        expect("audio preset: value and what it is for", {L"! FULL RANGE, For large speakers."});
    }
    {
        Game g;
        g.open(1, "ui_i_movelist");
        const std::string base = "MoveListBaseLayer.Elements.", cells = base + "GridSelectInterface.Cell_", data = base + "FrameDataLayer.";
        const auto row = [&](int i, const char* kind, std::vector<const wchar_t*> texts) {
            const std::string own = cells + std::to_string(i);
            const int first = std::string(kind) == "Normal" ? 0 : std::string(kind) == "Centered" ? 2 : 3;
            for (size_t f = 0; f < texts.size(); ++f) g.text(own + ".FocusElement.FocusText" + std::to_string(first + f) + ".Text", texts[f]);
            g.label(own + ".FocusElement", kind);
        };
        const auto properties = [&](const wchar_t* type, const wchar_t* start) { g.text(data + "Cell_0.Text1.Text", type); g.text(data + "Cell_1.Text1.Text", start); };
        g.label(base + "GridSelectInterface.TaggedTextVis", "Off");
        g.text(data + "Cell_0.Text0.Text", L"MOVE TYPE"); g.text(data + "Cell_1.Text0.Text", L"START-UP");
        g.text(base + "CharText.Text", L"MOVE LIST: BATMAN");
        row(0, "Centered", {L"SPECIAL MOVES"});
        row(1, "Normal", {L"Straight Grapple", L"[Down][Towards][FP]"});
        row(2, "Bullet", {L"Meter Burn", L"[RTRIG]"});
        row(3, "Centered", {L"AIR ATTACKS"});
        row(4, "Normal", {L"Jump Strike", L"[Up][+][FP]"});
        for (const char* clip : {"", "MoveListBaseLayer", "MoveListBaseLayer.Elements"}) g.label(clip, "BuildOn");
        g.label(cells + "1", "GainFocus"); properties(L"Mid", L"22"); g.wait(1000);
        expect("move list: heading, move, properties", {L"! SPECIAL MOVES, Straight Grapple, Down, Toward, X, 2 of 5", L"MOVE LIST: BATMAN", L"MOVE TYPE Mid, START-UP 22"});
        g.label(cells + "1", "LoseFocus"); g.label(cells + "2", "GainFocus"); g.wait(1000);
        g.label(cells + "2", "LoseFocus"); g.label(cells + "4", "GainFocus"); properties(L"High", L"7"); g.wait(1000);
        expect("move list: variant, next heading", {L"! Straight Grapple, Meter Burn, Right Trigger, 3 of 5", L"MOVE TYPE Mid, START-UP 22", L"! AIR ATTACKS, Jump Strike, Up plus X, 5 of 5", L"MOVE TYPE High, START-UP 7"});
        row(4, "Bullet", {L"Cancel", L"[FK]"});  // scrolled: the cursor stays in its row
        g.wait(1000);
        expect("move list: scrolled, no text of the move before", {L"! Cancel, A, 5 of 5", L"MOVE TYPE High, START-UP 7"});
        g.text(base + "GridSelectInterface.TaggedTextVis.MoveHeader_2.Text", L"Tagged 1/10"); g.label(base + "GridSelectInterface.TaggedTextVis", "On"); g.label(cells + "4.FocusElement.favStar", "BuildOn"); g.wait(1000);
        g.label(base + "GridSelectInterface.TaggedTextVis", "Off"); g.wait(500);
        expect("move list: tagging", {L"Tagged 1/10", L"No tagged moves"});
    }
    {
        Game g;
        g.open(1, "ui_i_movelist");
        const std::string list = "QuickMoveListBaseLayer.Elements.QuickMovesLeftLayer.";
        g.text(list + "Header.Text", L"MOVE HIGHLIGHTS");
        for (int i = 0; i < 2; ++i) { const std::string own = list + "Cell_" + std::to_string(i) + ".FocusElement"; g.label(own, "Normal"); g.text(own + ".FocusText0.Text", i ? L"Batarang" : L"Grapple"); g.text(own + ".FocusText1.Text", i ? L"[BP]" : L"[FP]"); }
        g.label("QuickMoveListBaseLayer", "BuildOn");
        g.wait(600);
        expect("pause: move highlights", {L"MOVE HIGHLIGHTS, Grapple, X, Batarang, Y"});
        g.open(2, "ui_i_UniversalUnlock");
        for (int i = 0; i < 2; ++i) { g.text("unlockPopUpKrypt.unlockHeader.text", L"BRONZE MOTHER BOX"); g.label("unlockPopUpKrypt", "SmallGeneric_BuildOn"); g.wait(3000); }
        expect("the same reward twice", {L"! BRONZE MOTHER BOX", L"! BRONZE MOTHER BOX"});
        g.open(3, "ui_c_LoadScreen");
        g.text("textOnlyTip.tipVis.tipText.Text", L"Block low.");
        g.label("textOnlyTip", "On");
        g.label("", "SnapOnImage");
        g.wait(600);
        expect("loading screen: tip", {L"Block low."});
    }
    {
        Game g;
        g.open(1, "ui_s_Inventory");
        g.label("", "BuildOn"); g.label("inventoryPopup", "BuildOn");
        const std::string cells = "inventoryPopup.gearGridSize.gearGrid.cell";
        const char* kinds[] = {"Legendary", "Rarity4"};
        for (int i = 0; i < 2; ++i) {
            const std::string cell = cells + std::to_string(i);
            g.text(cell + ".focus.details.gearName.Text", i ? L"Cowl" : L"Belt");
            g.label(cell + ".focus.details.rarity", kinds[i]);
        }
        for (int i = 0; i < 2; ++i) {
            if (i) g.label(cells + "0.focus", "LoseFocus");
            g.label(cells + std::to_string(i) + ".focus", "GainFocus"); g.wait(1500);
        }
        expect("epic and legendary gear", {L"! Belt, epic", L"! Cowl, legendary"});  // no position: the grid scrolls
    }
    {
        Game g;
        g.open(1, "ui_i_PracticeOptions");
        for (const char* page : {"aiOptions", "practiceOptions", "recordOptions"}) g.text(std::string(page) + ".Title.Text", page[0] == 'a' ? L"AI OPTIONS" : page[0] == 'p' ? L"PRACTICE OPTIONS" : L"RECORD OPTIONS");
        g.text("recordOptions.HelpText", L"Record the AI.");
        for (int i = 0; i < 2; ++i) g.text("practiceOptions.option" + std::to_string(i) + ".ToggleElement.Title", i ? L"FRAME DATA" : L"DAMAGE INFO");
        g.label("", "BuildOnPractice");
        g.label("practiceOptions.option0", "GainFocus"); g.wait(600);
        g.label("practiceOptions.option0", "LoseFocus"); g.label("practiceOptions.option1", "GainFocus"); g.wait(600);
        g.reader.set_button_hints(true);
        expect("practice: only the page that is open", {L"! PRACTICE OPTIONS, DAMAGE INFO, 1 of 2", L"! FRAME DATA, 2 of 2"});
        g.open(4, "ui_i_PracticeOptions");
        const wchar_t* titles[] = {L"BLOCK MODE:", L"BLOCK ESCAPE:"};
        g.text("aiOptions.navText.text", L"[A] ACCEPT  [B] CANCEL  [Y] DEFAULT");
        g.text("practiceOptions.navText.text", L"[A] ACCEPT  [B] CANCEL  [Y] DEFAULT");
        for (int i = 0; i < 2; ++i) {
            g.text("aiOptions.option" + std::to_string(i) + ".ToggleElement.Title", titles[i]);
            g.text("aiOptions.option" + std::to_string(i) + ".ToggleValue.Value.Text", L"OFF");
        }
        g.label("aiOptions.option1", "GainFocus"); g.label("", "BuildOnAI"); g.wait(600);
        expect("AI options: what the buttons do", {L"! BLOCK ESCAPE: OFF, A ACCEPT, B CANCEL, Y DEFAULT, 2 of 2"});
        g.text("aiOptions.option0.ToggleValue.Value.Text", L"ALWAYS"); g.text("aiOptions.option1.ToggleValue.Value.Text", L"ON"); g.wait(600);
        expect("AI options: one changes another", {L"! ON, BLOCK MODE: ALWAYS"});
        g.text("aiOptions.option1.ToggleValue.Value.Text", L"OFF"); g.wait(600);
        expect("AI options: nothing else changed", {L"! OFF"});
        g.open(2, "ui_i_Recorder");
        g.text("recorder.navText.text", L"[!Select] Stop");
        g.label("recorder.meterState", "Record"); g.label("", "BuildOn"); g.wait(600);
        g.label("", "BuildOff"); g.wait(600);
        expect("practice: recording", {L"! Recording, Select Stop", L"! Stopped"});
        g.open(3, "ui_i_PracticeHUD");
        const std::string data = "BaseScreen.Elements.frameDataLeft";
        g.label("BaseScreen", "BuildOn"); g.label(data, "On");
        const auto figures = [&](const wchar_t* start, const wchar_t* block) { g.text(data + ".frameData.Cell_1.Text1.Text", start); g.text(data + ".frameData.Cell_4.Text1.Text", block); };
        g.text(data + ".frameData.Cell_1.Text0.Text", L"START-UP"); g.text(data + ".frameData.Cell_4.Text0.Text", L"BLOCK ADV");
        for (int i = 0; i < 40; ++i) { figures(L"8", L"-4"); g.wait(16); }
        expect("practice: frame data once", {L"START-UP 8, BLOCK ADV minus 4"});
    }
    {
        Game g;
        g.open(1, "ui_i_pauseMenu");
        g.open(2, "ui_s_MainMenu");
        for (int i = 0; i < 2; ++i) g.text(line + std::to_string(i) + ".menuItem.descText.Text", i ? L"QUIT" : L"STORY");
        g.label(line + "1.menuItem", "GainFocus"); g.wait(600);
        g.open(3, "ui_c_MsgBox");
        g.text("msgBoxAnim.mainText.messaging", L"Quit?"); g.text("msgBoxAnim.navigationGroup.Pos.optionLeft", L"NO");
        g.label("msgBoxAnim", "genericBuildOn"); g.wait(1000);
        g.label("msgBoxAnim", "genericBuildOff"); g.wait(1500);
        expect("box closed: back on the line", {L"! QUIT, 2 of 2", L"! Quit? NO", L"QUIT, 2 of 2"});
    }
    {
        Game g;
        g.open(1, "ui_s_Guilds");
        const std::string cell = "baseScreen.createGuild.grid.Cell_";
        for (int i = 0; i < 2; ++i) {
            const std::string own = cell + std::to_string(i) + ".FocusElement";
            g.label(own, "InputOn");
            g.text(own + ".inputField.titleText", i ? L"GUILD TAG" : L"GUILD NAME");
            g.text(own + ".inputField.fieldText", L"");
        }
        g.label("", "On");
        g.label("baseScreen.createGuild", "BuildOn");
        g.label(cell + "0", "GainFocus");
        g.wait(600);
        g.text(cell + "0.FocusElement.inputField.fieldText", L"Night Owls");
        g.wait(600);
        g.label(cell + "0", "LoseFocus"); g.label(cell + "1", "GainFocus"); g.wait(600);
        expect("guild: boxes to fill in", {L"! GUILD NAME, empty, 1 of 2", L"! Night Owls", L"! GUILD TAG, empty, 2 of 2"});
        if (is_typed("_root." + cell + "0.FocusElement.inputField.titleText") || !is_typed("chat.FocusElement.inputBox.inputText") || !is_guild_entry("_root." + cell + "0.FocusElement.inputField.fieldText")) { ++failed; std::puts("FAIL guild: what is private"); }
    }
    {   // reported by a tester, 2026-12-14; the look of the time is assumed
        Game g;
        g.open(1, "ui_s_Guilds");
        const std::string box = "baseScreen.guildPage.mainPage.challenges.challenges.challengeBox";
        for (const char* clip : {"", "baseScreen", "baseScreen.guildPage", "baseScreen.guildPage.mainPage"}) g.label(clip, "BuildOn");
        const auto seconds = [&](int left) { for (int i = 0; i < 2; ++i) g.text(box + std::to_string(i) + ".challengeTimeRemaining", (L"5:00:" + std::to_wstring(left)).c_str()); };
        for (int i = 0; i < 2; ++i) { g.text(box + std::to_string(i) + ".challengeTitle", i ? L"Second" : L"First"); g.text(box + std::to_string(i) + ".numberAchieved", L"1/9"); }
        seconds(40);
        g.wait(1000);
        expect("guild challenges: with the time left", {L"First, 1/9, 5:00:40, Second, 1/9, 5:00:40"});
        for (int left = 39; left > 30; --left) { seconds(left); g.wait(1000); }
        expect("guild challenges: the time does not count aloud", {});
        g.text(box + "1.numberAchieved", L"2/9");
        g.wait(1000);
        expect("guild challenges: progress", {L"2/9"});
        g.reader.read_screen();
        expect("guild challenges: F3 has the time", {L"! First, 1/9, Second, 2/9, 5:00:31, 5:00:31"});
    }
    {   // reported by a tester, 2026-12-16: Multiverse timers counted down aloud. The look of the time is assumed; no log has one.
        Game g;
        g.open(1, "ui_s_Towers");
        const std::string title = "baseScreen.portalDetails.titleModule.";
        for (const char* clip : {"", "baseScreen", "baseScreen.portalDetails"}) g.label(clip, "BuildOn");
        g.text(title + "titleText.Text", L"BRAINIAC'S ARMY");
        g.text(title + "timerText.Text", L"2H 10M 40S");
        g.wait(1000);
        expect("multiverse: event with its time", {L"BRAINIAC'S ARMY, 2H 10M 40S"});
        for (int left = 39; left > 30; --left) { g.text(title + "timerText.Text", (L"2H 10M " + std::to_wstring(left) + L"S").c_str()); g.wait(1000); }
        expect("multiverse: the time does not count aloud", {});
        g.text(title + "titleText.Text", L"STORM WARNING");
        g.text(title + "timerText.Text", L"5H 0M 0S");
        g.wait(1000);
        expect("multiverse: another event says its time", {L"STORM WARNING, 5H 0M 0S"});
    }
    {   // reported by a tester, 2026-12-16: Y in the list of towers opens the objectives. Texts and labels as logged; the Y press itself is not logged.
        Game g;
        g.open(1, "ui_s_Towers");
        const std::string goals = "baseScreen.portalDetails.titleModule.portalAlign.goalVisPos.goalVis.";
        for (const char* clip : {"", "baseScreen", "baseScreen.portalDetails", "baseScreen.portalDetails.titleModule.portalAlign.goalVisPos"}) g.label(clip, "BuildOn");
        g.text(goals + "goalText.Text", L"OBJECTIVES");
        g.text(goals + "goalPercent.goalPercentText.Text", L"2/3");
        const wchar_t* names[] = {L"COMPLETE FIRST EVENT", L"COMPLETE SECOND EVENT", L"COMPLETE THIRD EVENT"};
        for (int i = 0; i < 5; ++i) {
            const std::string row = goals + "goal" + std::to_string(i);
            g.text(row + ".goalText.towerRewardHeader.Text", L"REWARD:");
            if (i < 3) g.text(row + ".goalText.towerGoalText.Text", names[i]);
            if (i < 3) g.text(row + ".icon.goalCompletion.goalCounter.Text", i == 2 ? L"0/1" : L"1/1");
            if (i == 4) g.text(row + ".goalText.towerReward.Text", L"ACCESS TO THE MULTIVERSE!");
            g.label(row, "On");
            g.label(row + ".goalText", i < 2 ? "Complete" : i == 2 ? "Incomplete" : i == 3 ? "Header" : "Reward");
        }
        g.label(goals + "goal5", "Off");
        g.wait(1000);
        expect("objectives: closed, only the count", {L"OBJECTIVES, 2/3"});
        g.label(goals.substr(0, goals.size() - 1), "Expand");
        g.wait(1000);
        expect("objectives: Y opens them and cuts off what was said", {L"! OBJECTIVES, 2/3, COMPLETE FIRST EVENT, complete, 1/1, COMPLETE SECOND EVENT, complete, 1/1, COMPLETE THIRD EVENT, not complete, 0/1, REWARD: ACCESS TO THE MULTIVERSE!"});
        g.label(goals.substr(0, goals.size() - 1), "Collapse");
        g.reader.read_screen();
        expect("objectives: closed again, F3 leaves the rows out", {L"! OBJECTIVES, 2/3"});
    }
    {   // online as player 2; as logged 2026-12-13
        Game g;
        Reader::Options second;
        second.player = 2;
        g.reader.set_options(second);
        g.reader.set_sides(true, true);
        g.open(1, "ui_ps_CharGrid");
        const std::string grid = "playerSelectPos.playerSelectGrid.";
        for (const char* clip : {"", "playerSelectPos", "playerSelectPos.playerSelectGrid"}) g.label(clip, "BuildOn");
        const auto names = [&](int side, const wchar_t* name) { g.text(grid + "P" + std::to_string(side) + "module.charNameVis.nameText.Text", name); };
        names(2, L"SUPERMAN");
        g.wait(300);
        for (const wchar_t* name : {L"JOKER", L"RED HOOD", L"BLACK CANARY"}) { names(1, name); g.wait(300); }
        g.wait(1500);
        names(2, L"BATMAN");
        g.wait(1500);
        expect("online fighter select: own cursor at once, the other one when it rests", {L"! You, SUPERMAN", L"Opponent, BLACK CANARY", L"! You, BATMAN"});
    }
    {
        Game g;
        g.open(1, "ui_o_Connecting");
        g.text("looking.module.playerLevel.centerText.text", L"17");
        g.text("looking.detailHeader2.Text", L"WIN ODDS");
        g.text("looking.detailData2.Text", L"20%");
        g.text("looking.detailHeader3.Text", L"PING");
        g.text("looking.detailData3.pingTextWrapper.Text", L"89ms");
        g.label("looking.linkType", "Wifi");
        g.text("looking.matchTextBig.text", L"MATCH FOUND");
        g.label("looking", "BuildTo_MatchFound");
        g.wait(1000);
        g.text("looking.matchTextBig.text", L"OPPONENT ACCEPTED");
        g.wait(1000);
        expect("match found: the opponent once", {L"MATCH FOUND, opponent level 17, WIN ODDS 20%, PING 89ms, Wi-Fi", L"OPPONENT ACCEPTED"});
    }
    {   // 38 fighters, 17 rows: the cursor stays on the last row while the names move
        Game g;
        g.open(1, "ui_s_GearCharacterSelect");
        g.text("charSelectVis.itemHeader.Text", L"GEAR");
        const auto row = [&](int i, const wchar_t* name, const wchar_t* gear) {
            const std::string info = "charSelectVis.char" + std::to_string(i) + ".charHighlight.info.";
            g.text(info + "CharText", name);
            g.text(info + "ItemCountText", gear);
        };
        for (int i = 0; i < 17; ++i) row(i, (L"FIGHTER " + std::to_wstring(i)).c_str(), L"0");
        g.label("charSelectVis", "BuildOn");
        g.reader.function_called(1, "ui_s_GearCharacterSelect", "charSelectVis.scrollBar.meter.TweenScrollBar", "(0 , 44.7368 )", g.now);
        g.label("charSelectVis.char16", "GainFocus");
        g.wait(2000);
        g.reader.function_called(1, "ui_s_GearCharacterSelect", "charSelectVis.scrollBar.meter.TweenScrollBar", "(2.63158 , 47.3684 )", g.now);
        row(16, L"ENCHANTRESS", L"3");
        g.wait(2000);
        expect("a long list that scrolls", {L"! FIGHTER 16, GEAR 0, 17 of 38", L"! ENCHANTRESS, GEAR 3, 18 of 38"});
    }
    {
        Game g;
        g.open(1, "ui_s_CAPCustomization");
        const std::string dyes = "BaseScreen.customizeMain.Dyes.";
        for (const char* clip : {"", "BaseScreen", "BaseScreen.customizeMain", "BaseScreen.customizeMain.Dyes"}) g.label(clip, "BuildOn");
        g.label(dyes + "DyeGrid.Pos.Cell_14.FocusElement", "Empty");
        g.label(dyes + "DyeGrid.Pos.Cell_14", "GainFocus");
        g.wait(2000);
        expect("shader place without a shader", {L"! empty"});
    }
    {
        Game g;
        g.open(1, "ui_o_Leaderboard");
        g.label("", "BuildOn");
        g.label("leaderboard.cells", "BuildOn");
        g.label("leaderboard.headers", "cols3");
        g.label("leaderboard.cells.cell4.focus", "cols3");
        const wchar_t* heads[] = {L"Rank", L"Wins", L"Losses", L"Old"}; const wchar_t* row[] = {L"5", L"34", L"2", L"9"};
        for (int i = 3; i >= 0; --i) { g.text("leaderboard.headers.header" + std::to_string(i) + ".text", heads[i]); g.text("leaderboard.cells.cell4.focus.row" + std::to_string(i) + ".text", row[i]); }
        g.text("leaderboard.cells.cell4.focus.playerModuleVis.gamertag.gamertagText.text", L"Someone");
        g.wait(1000);
        said.clear();
        g.label("leaderboard.cells.cell4", "GainFocus");
        g.wait(300);
        expect("leaderboard row with its headings", {L"! 5, Someone, Wins 34, Losses 2"});
    }
    {
        Game g;
        g.open(1, "ui_s_ControllerConfig");
        g.label("", "BuildOn");
        g.text("BaseScreen.Elements.Types.Cell_2.TextLayer.Text", L"Heavy Attack");
        g.text("BaseScreen.Elements.SectionsBase.Sections.Cell_0.Inputs.Cell_3.FocusElement.TextLayer.Text", L"B");
        g.wait(1000);
        said.clear();
        g.label("BaseScreen.Elements.SectionsBase.Sections.Cell_0.Inputs.Cell_3", "GainFocus");
        g.wait(300);
        expect("button setting names its action", {L"! Heavy Attack, B"});
    }
    {
        Game g;
        g.open(1, "ui_k_KombatKard");
        g.label("", "BuildOn");
        const std::string page = "BaseElements.HistoryPageInterface", list = page + ".HistoryPageElementsInterface.CharacterListElements";
        g.label(page, "BuildOn");
        const auto fill = [&](int first) {
            for (int i = 0; i < 9; ++i) {
                const std::wstring n = std::to_wstring(first + i);
                g.text(list + ".CharacterHistory_" + std::to_string(i) + ".rank.RankText", n.c_str());
                g.text(list + ".CharacterHistory_" + std::to_string(i) + ".character.CharacterNameText", (L"Fighter" + n).c_str());
            }
        };
        fill(1);
        g.wait(2000);
        said.clear();
        fill(2);
        g.label(list, "ScrollDown");
        g.wait(500);
        expect("history scrolls: only the new line", {L"10, Fighter10"});
    }
    {
        Game g;
        g.open(1, "ui_s_ChapterSelect");
        g.label("BaseScreen", "BuildOn");
        const std::string cell = "BaseScreen.elements.cellBase.elements.Cell_2";
        g.label(cell + ".FocusElement", "Fight");
        g.label(cell, "Locked");
        g.label(cell, "GainFocusFromLeft");
        g.text("BaseScreen.elements.title.nameText.Text", L"Godfall");
        g.wait(300);
        expect("locked stays known under the cursor", {L"! Godfall, fight, locked"});
        g.open(2, "ui_s_EventResults");
        g.label("", "BuildOn");
        g.label("panelPos.panel1.chest0", "BuildOn");
        g.label("panelPos.panel1.chest0.mbIcon", "Guild_Gold");
        expect("chest won", {L"Guild gold chest"});
    }
    {   // from the first session in the running game
        Game g;
        g.open(1, "ui_ps_CharGrid");
        const std::string panel = "playerSelectPos.playerSelectGrid.P1module.CAPSelect";
        g.text(panel + ".panelHeader.headerText.Text", L"<font color='#EDC741'>Loadout 1</font>");
        for (const std::string& clip : {std::string("playerSelectPos"), std::string("playerSelectPos.playerSelectGrid"), panel}) g.label(clip, "BuildOn");
        g.label(panel + ".panelHeader.lockState", "Unlocked");
        g.wait(400);
        expect("loadout picker", {L"! Loadout 1"});
        g.label(panel + ".panelHeader.lockState", "Locked");
        g.text(panel + ".panelHeader.headerText.Text", L"Loadout 4");
        g.wait(400);
        expect("locked loadout", {L"! Loadout 4, locked"});

        g.open(2, "ui_c_MsgBox");
        g.text("msgBoxAnim.mainText.messaging", L"Returning in 10 seconds.");
        g.call("PlayBuildOnGeneric");
        g.wait(400);
        expect("countdown", {L"! Returning in 10 seconds."});
        g.text("msgBoxAnim.mainText.messaging", L"Returning in 9 seconds.");
        g.wait(400);
        expect("countdown does not start over", {});

        g.open(3, "ui_s_Options");
        const std::string list = "BaseOptionsScreen.Elements.GridSelectInterface.";
        for (const char* clip : {"BaseOptionsScreen", "BaseOptionsScreen.Elements.GridSelectInterface.Cell_7"}) g.label(clip, "BuildOn");
        g.text(list + "Cell_3.FocusElement.TextLayer.Text", L"VSYNC");
        g.label(list + "Cell_7", "Locked");
        g.wait(1000);
        said.clear();
        g.label(list + "Cell_3", "GainFocus");
        for (int i = 0; i < 6; ++i) { g.label(list + "Cell_7", "Locked"); g.wait(15); }
        expect("a label repeated in every frame does not delay the line", {L"! VSYNC"});
    }
    {
        Game g;
        g.open(1, "ui_ps_ArenaSelect");
        g.label("", "BuildOn");
        const std::string panel = "matchOptions.matchOptionsLocation";
        const wchar_t* names[] = {L"COMPETITIVE MODE", L"ARENA TRANSITIONS"}; const wchar_t* buttons[] = {L"[!1LSH]", L"[!1LTRIG]"};
        for (int i = 0; i < 2; ++i) {
            const std::string n = std::to_string(i);
            g.text(panel + ".matchOptionsPanelBacking.left.button" + n + ".Text", buttons[i]);
            g.text(panel + ".option" + n + ".optionLine.text", names[i]);
            g.text(panel + ".option" + n + ".optionLineDesc.text", i ? L"Other arenas." : L"No gear.");
            g.text(panel + ".option" + n + ".switchModule_P1.settingText.Text", i ? L"ON" : L"OFF");
            g.text(panel + ".option" + n + ".switchModule_P2.settingText.Text", L"ON");
            g.label(panel + ".option" + n + ".switchModule_P1", i ? "On" : "Off");
        }
        g.text(panel + ".panelHeader.headerText.Text", L"MATCH OPTIONS");
        g.wait(2000);
        expect("match options are closed", {});
        g.label(panel, "BuildOn");
        g.wait(2000);
        expect("match options", {L"MATCH OPTIONS, COMPETITIVE MODE, OFF: Left Shoulder, No gear. ARENA TRANSITIONS, ON: Left Trigger, Other arenas."});
        g.text(panel + ".option0.switchModule_P1.settingText.Text", L"ON");
        g.label(panel + ".option0.switchModule_P1", "TurnOn");
        g.wait(2000);
        expect("one option changed", {L"COMPETITIVE MODE, ON: Left Shoulder"});
    }
    {
        Game g;
        g.open(1, "ui_s_Inventory");
        g.label("", "BuildOn");
        const std::string cell = "inventoryPopup.gearGridSize.gearGrid.cell1";
        for (const char* clip : {"inventoryPopup", "inventoryPopup.gearGridSize.gearGrid"}) g.label(clip, "BuildOn");
        g.text(cell + ".focus.details.gearName.Text", L"Cowl");
        g.label(cell, "BuildOnMarked");
        g.label(cell, "BuildOffMarked");
        g.wait(1000);
        said.clear();
        g.label(cell + ".focus", "GainFocus");
        g.wait(300);
        if (said.empty() || said[0].find(L"Cowl") == std::wstring::npos) { ++failed; std::puts("FAIL an unmarked item can still be read"); }
        said.clear();
    }
    {   // reported by a tester, 2026-12-14: an ability only said what it replaces
        Game g;
        g.open(1, "ui_s_CAPCustomization");
        const std::string vis = "BaseScreen.customizeMain.Parts.PartsGrid.gearModuleVis", card = vis + ".gearModule.module";
        for (const char* clip : {"", "BaseScreen", "BaseScreen.customizeMain", "BaseScreen.customizeMain.Parts", "BaseScreen.customizeMain.Parts.PartsGrid"}) g.label(clip, "BuildOn");
        g.text(card + ".statsLine.strStat.titleText.Text", L"STRENGTH");
        g.label(vis, "BuildOn");
        g.label(card, "AbilityExpanded");
        g.text(card + ".gearName.Text", L"Dual Batarangs");
        g.text(card + ".abilityDetailsAll.Text", L"Replaces Batarang.");
        g.text(card + ".abilityShortText.Text", L"Batman flings two Batarangs straight ahead.");
        g.wait(2000);
        expect("an ability says what it does, then what it replaces", {L"Dual Batarangs, Batman flings two Batarangs straight ahead. Replaces Batarang."});
        g.label(card, "Expanded");
        g.text(card + ".gearName.Text", L"Cowl");
        g.wait(2000);
        expect("gear after an ability does not get its texts", {L"Cowl"});
    }
    const auto figures = [](Game& g, const std::string& panel, const wchar_t* level, std::vector<const wchar_t*> values) {
        const char* stats[] = {"strStat", "ablStat", "defStat", "hrtStat"};
        const wchar_t* names[] = {L"STR", L"ABL", L"DEF", L"HP"};
        g.text(panel + ".charLevel.centerLevelText.levelValue", level);
        for (int i = 0; i < 4; ++i) {
            g.text(panel + ".stats." + stats[i] + ".centerText.statName", names[i]);
            g.text(panel + ".stats." + stats[i] + ".valueCompare.centerText.statValue", values[i]);
        }
    };
    {
        Game g;
        g.open(1, "ui_ps_CharGrid");
        const std::string grid = "playerSelectPos.playerSelectGrid", side = grid + ".P1module", panel = side + ".charModVis.charModule";
        for (const std::string& clip : {std::string("playerSelectPos"), grid, side, side + ".charNameVis", side + ".charModVis"}) g.label(clip, "BuildOn");
        g.text(side + ".charNameVis.nameText.Text", L"BATMAN");
        figures(g, panel, L"7", {L"1255", L"1406", L"1057", L"1129"});
        g.wait(400);
        expect("fighter select: level and figures", {L"! Player 1, BATMAN, level 7, STRENGTH 1255, ABILITY 1406, DEFENSE 1057, HEALTH 1129"});
        g.label(side + ".CAPSelect", "BuildOn");
        g.text(side + ".CAPSelect.panelHeader.headerText.Text", L"Loadout 2");
        figures(g, panel, L"7", {L"1242", L"1325", L"1057", L"1120"});
        g.wait(400);
        expect("another loadout: the figures that change", {L"! Loadout 2, STRENGTH 1242, ABILITY 1325, HEALTH 1120"});
        g.label(side + ".charModVis", "BuildOff");
        g.text(side + ".charNameVis.nameText.Text", L"BANE");
        g.wait(400);
        expect("no figures while the panel is hidden", {L"! BANE"});
    }
    {
        Game g;
        g.open(1, "ui_i_EndRound");
        g.label("", "BuildOn");
        for (const char* side : {"Left", "Right"}) {
            const std::string base = std::string("characterModuleBase.module") + side, panel = base + ".module.module";
            g.text(panel + ".CharacterNameVis.CharacterName.Text", side[0] == 'L' ? L"BATMAN" : L"BANE");
            g.label(panel + ".CharacterNameVis", "On");
            figures(g, panel, L"7", {L"1255", L"1406", L"1057", L"1129"});
            g.label(base, "BuildOn");
        }
        g.wait(1000);
        said.clear();
        for (const char* side : {"Left", "Right"}) {  // only the own fighter's new level is news
            const std::string panel = std::string("characterModuleBase.module") + side + ".module.module";
            g.text(panel + ".charLevel.centerLevelText.levelValue", L"8");
            g.label(panel + ".levelUp", "Flash");
            figures(g, panel, L"8", {L"1283", L"1431", L"1080", L"1139"});
        }
        g.wait(1000);
        expect("new level after a fight", {L"BATMAN, new level 8, STRENGTH 1283 (+28), ABILITY 1431 (+25), DEFENSE 1080 (+23), HEALTH 1139 (+10)"});
    }
    {   // reported by the user, 2026-12-14
        Game g;
        g.open(1, "ui_ps_CharGrid");
        const std::string grid = "playerSelectPos.playerSelectGrid", side = grid + ".P1module", panel = side + ".CAPSelect";
        for (const std::string& clip : {std::string("playerSelectPos"), grid, side, panel}) g.label(clip, "BuildOn");
        const auto cell = [&](int i, const wchar_t* name, const wchar_t* level) { g.text(panel + ".Cell_" + std::to_string(i) + ".gearName.Text", name); g.text(panel + ".Cell_" + std::to_string(i) + ".rarityIcon.levelText", level); };
        cell(0, L"Cowl", L"6"); cell(1, L"Torso", L""); cell(5, L"Ability", L""); cell(6, L"Depth Charge", L""); cell(7, L"The Gotham Knight", L""); cell(8, L"Augment", L"");
        g.label(panel + ".panelHeader.lockState", "Unlocked");
        g.text(panel + ".panelHeader.headerText.Text", L"Loadout 1");
        g.wait(400);
        expect("fighter select: what is in the loadout", {L"! Loadout 1, Equipped: Cowl, Depth Charge, The Gotham Knight"});
        g.label(panel + ".panelHeader.lockState", "Locked");
        g.text(panel + ".panelHeader.headerText.Text", L"Loadout 4");
        g.wait(400);
        expect("nothing is in a locked loadout", {L"! Loadout 4, locked"});
    }
    {
        Game g;
        g.open(1, "ui_s_CAPCustomization");
        const std::string loadout = "BaseScreen.loadoutModule.loadout", hint = "BaseScreen.navVis.navText.Text";
        for (const char* clip : {"BaseScreen", "BaseScreen.loadoutModule", "BaseScreen.navVis"}) g.label(clip, "BuildOn");
        for (int i = 1; i < 4; ++i) g.text(loadout + std::to_string(i) + ".loadoutText.Text", (L"Loadout " + std::to_wstring(i)).c_str());
        g.text(hint, L"[Y] CHANGE LOADOUT NAME  [X] COPY LOADOUT");
        g.label(loadout + "1", "GainFocus");
        g.wait(1000);
        expect("loadout list: what the buttons do", {L"! Loadout 1, Y CHANGE LOADOUT NAME, X COPY LOADOUT, 1 of 3"});
        g.text(loadout + "1.loadoutText.Text", L"Zoner");
        g.wait(1000);
        expect("the new name of a loadout", {L"! Zoner"});
        g.text(hint, L"");
        g.label(loadout + "1", "LoseFocus");
        g.text(hint, L"[Y] CHANGE LOADOUT NAME  [X] COPY LOADOUT");
        g.label(loadout + "2", "GainFocus");
        g.wait(1000);
        expect("the buttons only once", {L"! Loadout 2, 2 of 3"});
        g.reader.set_typing(true);
        g.open(2, "ui_c_MsgBox");
        g.text("msgBoxAnim.FrameTop.Pos.title.text", L"LOADOUT NAME");
        g.text("msgBoxAnim.navigationGroup.Pos.optionCenter", L"ACCEPT");
        g.label("msgBoxAnim.FrameTop.Pos", "TitleOn");
        g.call("PlayBuildOnGeneric");
        g.wait(1000);
        expect("a name box opens", {L"! LOADOUT NAME, ACCEPT"});
        g.text("msgBoxAnim.mainText.messaging", L"Z");
        g.wait(300);
        g.text("msgBoxAnim.mainText.messaging", L"Z1");
        g.wait(300);
        g.text("msgBoxAnim.mainText.messaging", L"Z2");
        g.wait(300);
        expect("typing says only the name", {L"! Z", L"! Z1", L"! Z2"});
    }
    {   // the calls of a logged session; only the gear that was worn had been said
        Game g;
        g.open(1, "ui_i_EndRound");
        g.label("", "BuildOn");
        const std::string base = "gearBaseLeft", fresh = base + ".gearVis0.gearVis.gearCard.module", worn = base + ".compareModule.compareSide.gearCard.module";
        g.label(base + ".gearVis0.gearVis", "BuildOn");
        g.text(fresh + ".gearName.Text", L"Savage Pauldrons");
        g.text(fresh + ".level.Text", L"1");
        g.label(base + ".gearVis0", "GainFocus");
        g.wait(1000);
        said.clear();
        g.call(base + ".ExpandModule", "(0, 2, 0, 0)");
        g.label(base + ".compareModule.compareSide", "BuildOn");
        g.label(worn, "Expanded");
        g.text(worn + ".gearName.Text", L"Inlaid Shoulder Guard");
        g.text(worn + ".level.Text", L"1");
        g.wait(1000);
        expect("compare: the new gear and the worn one", {L"! New: Savage Pauldrons, level 1. Equipped: Inlaid Shoulder Guard, level 1"});
        g.call(base + ".CollapseModule", "(0, 2, 0, 0)");
        g.label(base + ".compareModule.compareSide", "BuildOff");
        g.call(base + ".ExpandModule", "(0, 2, 0, 0)");
        g.wait(1000);
        expect("details of the new gear alone", {L"! Savage Pauldrons, level 1"});
    }
    {   // the pause panel shows itself without a label
        Game g;
        g.open(1, "ui_i_pauseLoadouts");
        for (const char* player : {"1", "2"}) {
            const std::string panel = std::string("pauseMods.CAPSelectP") + player;
            g.text(panel + ".panelHeader.headerText.Text", player[0] == '1' ? L"BATMAN" : L"SUPERMAN");
            figures(g, std::string("pauseMods.charModVisP") + player + ".charModule", L"7", {L"1255", L"1406", L"1057", L"1129"});
            g.text(panel + ".Cell_0.gearName.Text", L"Cape");
            g.text(panel + ".Cell_0.rarityIcon.levelText", L"1");
        }
        g.wait(1000);
        const std::wstring rest = L", level 7, STRENGTH 1255, ABILITY 1406, DEFENSE 1057, HEALTH 1129, Equipped: Cape";
        expect("pause: the gear of both fighters", {L"You: BATMAN" + rest, L"Opponent: SUPERMAN" + rest});
    }
    {
        // Round timer, as the user chose 2026-12-16, only where the time matters (2026-12-19); values and labels as logged (240 at the start, one value a second).
        Game g;
        const std::string timer = "HUDBase.top.timerVis.timer.text";
        const auto count = [&](int from, int to) { for (int left = from; left >= to; --left) { g.text(timer, std::to_wstring(left).c_str()); g.text(timer, std::to_wstring(left).c_str()); g.wait(30); } };
        g.open(1, "ui_i_HUD_Health");
        g.text(timer, L"240");
        g.call("HUDBase.top.timerVis.gotoAndStop", "On");
        count(239, 0);
        expect("round timer: a normal fight is silent", {});
        g.open(5, "ui_s_Towers");
        g.label("baseScreen.towerSelect.eventDetailsLocation.eventDetails.eventDesc.headerImage", "Boss");
        g.open(2, "ui_i_HUD_Health");
        g.text(timer, L"240");
        count(239, 0);
        expect("round timer: a boss battle, half time, 10, 5, 3, 2, 1", {L"Half time, 120 seconds", L"10 seconds", L"5 seconds", L"3", L"2", L"1"});
        g.text(timer, L"240");
        count(239, 118);
        expect("round timer: the boss's next round", {L"Half time, 120 seconds"});
        g.use(5, "ui_s_Towers");
        g.label("baseScreen.towerSelect.eventDetailsLocation.eventDetails.eventDesc.headerImage", "Standard");
        g.open(3, "ui_i_HUD_Health");
        g.text(timer, L"240");
        g.text(timer, L"45");  // a modifier sets its limit after the first value
        count(44, 12);
        expect("round timer: a short limit set at the start", {L"Half time, 22 seconds"});
        g.text(timer, L"9");
        g.wait(30);
        expect("round timer: a stop that jumps past 10 still says it", {L"10 seconds"});
        g.text(timer, L"20");
        g.wait(30);
        expect("round timer: time picked up", {L"Time added, 20 seconds"});
        count(19, 4);
        expect("round timer: the marks come again", {L"10 seconds", L"5 seconds"});
        g.reader.set_timer_calls(false);
        count(3, 0);
        expect("round timer: setting off", {});
        g.reader.set_timer_calls(true);
        g.open(4, "ui_i_HUD_Health");
        g.text(timer, L"0");
        g.call("HUDBase.top.timerVis.gotoAndStop", "Off");
        g.wait(1000);
        expect("round timer: practice has none", {});
    }
    {
        // Attack level in practice (2026-12-19); as logged 2026-12-13: the contact, then the cell's text in the same tick.
        Game g;
        g.open(1, "ui_i_PracticeHUD");
        const std::string cell = "BaseScreen.Elements.DamageBase.Damage.Cell";
        g.reader.contact(0, 0.03f, false, g.now);
        g.text(cell + "0.HitText.text", L"MID");
        g.reader.contact(1, 0.0f, true, g.now);
        g.text(cell + "1.HitText.text", L"LOW");
        g.wait(3000);
        g.reader.contact(1, 0.02f, false, g.now);
        g.text(cell + "0.HitText.text", L"MID");  // the ring came round: same cell, same level
        g.text(cell + "2.HitText.text", L"");
        g.label("BaseScreen.Elements.DamageBase", "Off");
        g.text(cell + "3.HitText.text", L"HIGH");
        expect("practice: attack levels", {L"Opponent's MID", L"LOW, blocked", L"MID"});
    }
    {
        // Damage of single hits (asked for 2026-12-16, off by default); figures as logged: 0.0661 of a life bar.
        Game g;
        g.reader.contact(1, 0.0661f, false, g.now);
        g.wait(2000);
        expect("single hit: off by default", {});
        g.reader.set_single_hits(true);
        g.reader.contact(1, 0.0661f, false, g.now);
        g.wait(2000);
        expect("single hit: your hit", {L"Hit, 6.6 percent"});
        g.reader.contact(0, 0.05f, false, g.now);
        g.wait(2000);
        expect("single hit: the opponent's", {L"Opponent's hit, 5.0 percent"});
        g.reader.contact(1, 0.0661f, false, g.now); g.wait(400);
        g.reader.contact(1, 0.0561f, false, g.now); g.wait(2000);
        expect("single hit: a combo is left to the combo counter", {});
        g.reader.contact(1, 0.002f, true, g.now); g.wait(2000);
        g.reader.contact(1, 100.0f, false, g.now); g.wait(2000);
        expect("single hit: blocked, and the end of a life bar, are silent", {});
    }
    {
        // A piece of a set from a Mother Box: the order of writes as in the program (0xD67F10), no set piece was ever logged.
        Game g;
        g.open(1, "ui_s_LootChestUnlock");
        const std::string cell = "lootDrops.lootDropCells.cell0", card = cell + ".cellVis.items.gearModule";
        g.text(card + ".setTitle.titleText.Text", L"SET BONUS");
        g.label(card + ".setTitle", "Enabled");
        for (int i = 0; i < 3; ++i) g.label(card + ".setBonuses.setBonus" + std::to_string(i), i ? "Hidden" : "Incomplete");
        g.text(card + ".gearName.Text", L"Pilot Helmet");
        g.text(card + ".level.Text", L"2");
        g.text(card + ".setTitle.gearSetName.Text", L"Intergalactic Pilot");
        g.text(card + ".setBonuses.setBonus0.completionText.Text", L"[1/2]");
        g.text(card + ".setBonuses.setBonus0.detailText.Text", L"+20 Strength");
        g.text(card + ".setBonuses.setBonus1.detailText.Text", L"Old bonus");
        g.label(cell + ".cellVis", "On");
        g.label(cell, "GainFocus");
        g.wait(2000);
        expect("gear set: its name and bonus", {L"! Pilot Helmet, level 2, SET BONUS, Intergalactic Pilot, +20 Strength 1/2"});
    }
    {
        // A Mother Box with five items: the movie lays out six cells, the sixth keeps a piece of an earlier box.
        Game g;
        g.open(1, "ui_s_LootChestUnlock");
        for (int i = 0; i < 6; ++i) {
            const std::string cell = "lootDrops.lootDropCells.cell" + std::to_string(i), card = cell + ".cellVis.items.gearModule";
            g.text(card + ".gearName.Text", i == 5 ? L"Old Cowl" : (L"Piece " + std::to_wstring(i + 1)).c_str());
            g.text(card + ".level.Text", L"2");
            g.label(cell + ".cellVis", "On");
            g.label(cell + ".cellVis.items", "ShowGear");
        }
        g.call("lootDrops.lootDropCells.ArrangeDropCells", "5");
        g.label("lootDrops.lootDropCells.cell0", "GainFocus");
        g.wait(2000);
        expect("mother box: the engine's count, not the cells", {L"! Piece 1, level 2, 1 of 5"});
    }
    {
        // Gear inventory (Customize, INVENTORY page): the cells have a picture and a level, the card beside them the name.
        // The labels of the cells come from the movie; nobody has been recorded marking gear yet.
        Game g;
        g.open(1, "ui_s_CAPCustomization");
        g.open(2, "ui_s_Inventory");
        const std::string grid = "inventoryPopup.gearGridSize.gearGrid.", card = "inventoryPopup.gearCardScreenBuildOn.gearCardCodeVis.gearCard.";
        g.text(grid + "itemCountVis.itemCount.Text", L"84 ITEMS");
        g.text("inventoryPopup.navTextVis.navText.Text", L"[Y] FAVORITE   [A] MARK FOR SALE   [X] BULK MARK");
        for (int i = 0; i < 3; ++i) {
            const std::string c = grid + "cell" + std::to_string(i);
            g.label(c, "UnMarked");
            g.label(c + ".focus.details", i == 2 ? "Empty" : "Gear");
            g.label(c + ".focus.details.rarity", "Common");
            g.text(c + ".focus.details.levelText.Text", i == 2 ? L"" : L"5");
        }
        g.wait(600);
        expect("inventory: loaded with the customize page", {L"84 ITEMS"});
        g.label("inventoryPopup.navTextVis", "BuildOn");
        g.label(grid + "cell0.focus", "GainFocus");
        g.text(card + "gearName.Text", L"Ocean Wave Strap");
        g.text(card + "level.Text", L"5");
        g.text(card + "sellPrice.Text", L"SELL PRICE: 44");
        g.wait(600);
        expect("inventory: name first, no position, the buttons", {L"! Ocean Wave Strap, level 5, common, SELL PRICE: 44, Y FAVORITE, A MARK FOR SALE, X BULK MARK"});
        // Marking mode, from the program (button masks, "%s (+%s)" with "Positive"); the English of the new buttons is assumed.
        g.label(grid + "backing", "EnterMarking");
        g.label(grid + "cell0", "BuildOnMarked");
        g.text("inventoryPopup.navTextVis.navText.Text", L"[Y] FAVORITE   [A] MARK FOR SALE   [Start] SELL MARKED   [B] CLEAR MARK");
        g.label(grid + "walletVis.wallet", "Positive");
        g.text(grid + "walletVis.wallet.color.Text", L"48,006 (+44)");
        g.wait(600);
        g.label(grid + "cell0", "Marked");
        g.wait(100);
        expect("inventory: A marks the piece, with the new buttons and the credits", {L"! marked for sale", L"Credits 48,006 (+44)", L"Start SELL MARKED, B CLEAR MARK"});
        g.label(grid + "cell0.focus", "LoseFocus");
        g.label(grid + "cell1.focus", "GainFocus");
        g.text(card + "gearName.Text", L"Ocean Wave Mail");
        g.wait(600);
        expect("inventory: the next piece is not marked", {L"! Ocean Wave Mail, level 5, common, SELL PRICE: 44"});
        g.label(grid + "cell1.focus", "LoseFocus");
        g.label(grid + "cell0.focus", "GainFocus");
        g.text(card + "gearName.Text", L"Ocean Wave Strap");
        g.wait(600);
        expect("inventory: back on the marked piece", {L"! Ocean Wave Strap, level 5, common, marked for sale, SELL PRICE: 44"});
        g.label(grid + "cell0", "BuildOffMarked");
        g.wait(100);
        g.label(grid + "cell0", "UnMarked");
        g.wait(600);
        expect("inventory: A again takes the mark away", {L"! not marked for sale"});
        g.label(grid + "cell1", "BuildOnMarked");
        g.wait(600);
        expect("inventory: a mark away from the cursor is silent", {});
        g.label(grid + "cell0.focus", "LoseFocus");
        g.label(grid + "cell2.focus", "GainFocus");
        g.wait(600);
        expect("inventory: an empty cell", {L"! empty"});
        for (int i = 0; i < 2; ++i) {
            g.text(grid + "warningMessage.msg.Text", L"You cannot mark equipped gear for sale.");
            g.label(grid + "warningMessage", "Trigger");
            g.wait(600);
        }
        expect("inventory: a warning at every try", {L"You cannot mark equipped gear for sale.", L"You cannot mark equipped gear for sale."});
    }
    for (const auto& [token, name] : std::vector<std::pair<std::wstring, std::wstring>>{{L"vk0D_INT", L"Enter"}, {L"vk41_FRA", L"A"}, {L"vk70_INT", L"F1"}, {L"!1Confirm", L"Confirm"}, {L"Qsmall", L""}, {L"PS4_L2", L"L2"}, {L"UpsS_B", L"B"}, {L"UpsB_A", L"A"}, {L"FPS_high", L"high"}}) {
        said = {button_name(token)};
        expect(("button " + narrow(token)).c_str(), {name});
    }
    said = {wallet_text({{45478, 2700, 4, 0}}), wallet_text({{1000000, 999, 1000, 12}})};
    expect("currency", {L"45,478 CREDITS, 2,700 SOURCE CRYSTALS, 4 REGEN TOKENS, 0 GUILD CREDITS", L"1,000,000 CREDITS, 999 SOURCE CRYSTALS, 1,000 REGEN TOKENS, 12 GUILD CREDITS"});
    std::printf(failed ? "%d failed\n" : "all passed\n", failed);
    return failed != 0;
}
