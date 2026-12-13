// SPDX-License-Identifier: GPL-3.0-only
#include "screens.h"

#include <cstring>

namespace ija {

const std::vector<TextGroup>& text_groups() {
    using enum GroupKind;
    static const std::vector<TextGroup> kGroups = {
        // Unlocks, rewards, results
        {"ui_i_Unlock", "UnlockScreen", Screen, {"UnlockTitle.Unlocked", "UnlockTitle.NewItems", "Line#.line.LineItemHead", "Line#.line.LineItemDesc", "Line#.line.continueLine"}},
        {"ui_i_Unlock", "LevelUpTitle", Screen, {"LevelUpDetails.levelText", "prompt.continueLine"}},
        {"ui_i_ContentPopup", "contentPopup", Screen, {"contentPopup.Title", "contentPopup.DescriptionText", "contentPopup.buttonPrompts"}},
        {"ui_i_Stats", "", Screen, {"WinAnim.title", "LadderWin.title"}},
        {"ui_i_Stats", "P1_StatLineAnim.stats.bufPos", Screen, {"P1_StatLineAnim.stats.bufPos.ExtraText_#", "P1_StatLineAnim.stats.bufPos.TotalText"}, "P1_StatLineAnim.playerModule.module.playerName"},
        {"ui_i_Stats", "P2_StatLineAnim.stats.bufPos", Screen, {"P2_StatLineAnim.stats.bufPos.TotalText"}, "P2_StatLineAnim.playerModule.module.playerName"},
        {.movie = "ui_i_Stats", .gate = "", .kind = Screen, .fields = {"P1_StatLineAnim.icon#.icon.descText", "P1_StatLineAnim.icon#.icon.multiplierText"}, .built = true},
        {.movie = "ui_i_Stats", .gate = "", .kind = Screen, .fields = {"P1_StatLineAnim.StatLine.stat_#"}, .lead = "P1_StatLineAnim.playerModule.module.playerName", .built = true},
        {.movie = "ui_i_Stats", .gate = "", .kind = Screen, .fields = {"P2_StatLineAnim.StatLine.stat_#"}, .lead = "P2_StatLineAnim.playerModule.module.playerName", .built = true},
        // Copyright lines at the start, and the pages of the Warner Bros. account, filled in at every start.
        {.movie = "ui_s_legal", .gate = "", .kind = Screen, .fields = {"legal.varLine"}},
        {.movie = "ui_s_WBID", .gate = "", .kind = Screen, .fields = {"mainMenu.titleText", "mainMenu.bodyText", "create.titleText", "create.bodyText", "existing.titleText", "existing.bodyText", "legal.nav"}, .built = true},
        {.movie = "ui_s_WBID", .gate = "", .kind = Screen, .fields = {"create.nav", "existing.nav"}, .legend = true, .built = true},
        // Ladder, story, S.T.A.R. Labs
        {"ui_ps_ladder", "", Screen, {"StageText.StageLabel", "LadderSelectText.currentTitleText", "LadderSelectText.currentBodyText"}},
        {"ui_s_ChapterTitles", "", Screen, {"ChapterTitle.num", "ChapterTitle.title", "CenterLargeText", "BodyText", "movieText", "loadingText"}},
        {"ui_s_ScenarioMode_IntroSplash", "", Screen, {"IntroSplash.TitleSmall", "IntroSplash.Title", "IntroSplash.BodyText", "NavButton.NavText"}},
        {"ui_i_ScenarioMissionDetails", "", Screen, {"Title", "MainTask", "TextRow#", "DetailsLineItem#"}},
        // Both results are filled in when the mission loads; the label says which one is shown.
        {"ui_i_ScenarioWidgets", "results", Screen, {"results.failure"}, "", false, false, L"", "", false, false, false, "failure"},
        {"ui_i_ScenarioWidgets", "leftMessage.messageContainer", Screen, {"leftMessage.messageContainer.message"}},
        {"ui_i_ScenarioWidgets", "rightMessage.messageContainer", Screen, {"rightMessage.messageContainer.message"}},
        {"ui_i_ScenarioWidgets", "", Screen, {"CheckList.ListItem_#", "worldTextContainer"}},
        {"ui_i_ScenarioWidgets", "", Screen, {"moveHelper.move", "moveHelper.buttons"}, "", true, true},
        {"ui_i_ScenarioWidgets", "", Screen, {"ButtonMash.ButtonMash"}, "", true, true},
        // Set up when the mission loads. The rest of these displays is in widgets.cpp.
        {.movie = "ui_i_ScenarioWidgets", .gate = "", .kind = Screen, .fields = {"textContainer2D.TextAnim"}, .built = true},
        {.movie = "ui_i_ScenarioWidgets", .gate = "", .kind = Screen, .fields = {"FreeText_#.message", "FreeText_#.Buttons"}, .urgent = true, .built = true},
        {.movie = "ui_i_ScenarioWidgets", .gate = "", .kind = Screen, .fields = {"rangeCounter.rangeCounterAnim.counter.score", "rangeCounter.rangeCounterAnim.counter.total"}, .whole = true, .built = true, .between = L" of "},
        {.movie = "ui_i_ScenarioWidgets", .gate = "", .kind = Screen, .fields = {"rangeCounter2.rangeCounterAnim.counter.score", "rangeCounter2.rangeCounterAnim.counter.total"}, .whole = true, .built = true, .between = L" of "},
        {.movie = "ui_i_ScenarioWidgets", .gate = "", .kind = Screen, .fields = {"infiniteCounter.infiniteCounterAnim.counter.score"}, .built = true},
        {.movie = "ui_i_ScenarioWidgets", .gate = "", .kind = Screen, .fields = {"infiniteCounter2.infiniteCounterAnim.counter.score"}, .built = true},
        {.movie = "ui_i_ScenarioWidgets", .gate = "", .kind = Screen, .fields = {"ButtonZones.Zone_#.Button"}, .built = true},
        {.movie = "ui_i_ScenarioWidgets", .gate = "Sniper", .kind = Screen, .fields = {"Sniper.Scope.Button"}, .urgent = true, .built = true},
        {.movie = "ui_i_ScenarioWidgets", .gate = "MeterVerticalAnim.Buttons", .kind = Screen, .fields = {"MeterVerticalAnim.Buttons."}, .whole = true, .urgent = true, .side = L"Mash", .gate_state = "show4"},
        {.movie = "ui_i_ScenarioWidgets", .gate = "MeterVerticalAnim.Buttons", .kind = Screen, .fields = {"MeterVerticalAnim.Buttons.TopBtn"}, .whole = true, .urgent = true, .gate_state = "show1"},
        // Story minigames. The first one has a movie of its own, with one button at a time.
        {"ui_i_buttonMatchGame", "", Screen, {"buttonPrompt.container.buttonContainer.button"}, "", true, true},
        {"ui_i_StoryWidgets*", "", Screen, {"FreeText_#.message", "FreeText_#.Buttons"}, "", false, true},
        {"ui_i_StoryWidgets*", "", Screen, {"Button_Group.Btn_#.Btn.text"}, "", true, true},
        {"ui_i_StoryWidgets*", "", Screen, {"ButtonMash.ButtonMash"}, "", true, true, L"Mash"},
        {"ui_i_StoryWidgets*", "MeterVerticalAnim.Buttons", Screen, {"MeterVerticalAnim.Buttons."}, "", true, true, L"Mash", "", false, false, false, "show4"},
        {"ui_i_StoryWidgetsGA", "", Screen, {"rangeCounterAnim.counter.score", "rangeCounterAnim.counter.total"}, "", true, false, L"", "", false, false, false, "", false, L" of "},
        // Online
        {"ui_o_mainmenu", "", Screen, {"dailyChallengePopup."}},
        // Without "challenge_time", which counts down.
        {.movie = "ui_o_mainmenu", .gate = "bkgdWindow", .kind = Screen, .fields = {"dailyChallenge.challenge_title", "dailyChallenge.challenge_text", "dailyChallenge.challenge_goal", "dailyChallenge.challenge_reward", "dailyChallenge.challenge_complete"}},
        {.movie = "ui_o_mainmenu", .gate = "", .kind = Screen, .fields = {"bkgdWindow.bonus_#"}, .built = true},
        // The news line goes round; every message is spoken once.
        {.movie = "ui_o_mainmenu", .gate = "", .kind = Screen, .fields = {"ticker.tickerText"}, .rows = true},
        {.movie = "ui_o_koth", .gate = "", .kind = Screen, .fields = {"ticker.tickerText"}, .rows = true},
        {"ui_o_onlinePopups", "popup_findGame", Screen, {"popup_findGame."}},
        {"ui_o_onlinePopups", "challenged", Screen, {"challenged.Module_Group.Title", "challenged.Module_Group.Challenge_Rules", "challenged.Module_Group.Count", "challenged.Module_Group.Player_Record", "challenged.nav"}},
        {.movie = "ui_o_onlinePopups", .gate = "popup_filter", .kind = Screen, .fields = {"popup_filter.title", "popup_filter.roomName"}},
        {.movie = "ui_o_onlinePopups", .gate = "slotSelectionAnim", .kind = Screen, .fields = {"slotSelectionAnim.slotSelectionDesc", "slotSelection.NumberText"}, .urgent = true},
        {.movie = "ui_o_onlinePopups", .gate = "connecting", .kind = Screen, .fields = {"connecting.anim_ps3"}},
        {.movie = "ui_o_onlineStatus", .gate = "", .kind = Screen, .fields = {"online_statusAnim.elements.var_stats"}},
        {"ui_o_curtain", "", Screen, {"curtainWrapper.prompt"}},
        {.movie = "ui_o_curtain", .gate = "", .kind = Screen, .fields = {"curtainWrapper.NavTextAnim"}, .legend = true},
        // King of the Hill: the challenge, its pot, the survivor lines and the bets
        {.movie = "ui_o_koth", .gate = "", .kind = Screen, .fields = {"challenge.newChallengeTitle", "challenge.newChallengeDetails", "challenge.pot.txt_potTitle", "challenge.pot.potAmount", "challenge.bonus"}},
        {.movie = "ui_o_koth", .gate = "", .kind = Screen, .fields = {"survivor.survivalText_#"}},
        {.movie = "ui_o_koth", .gate = "bettingAnim", .kind = Screen, .fields = {"bettingAnim.bettingTitle", "bettingAnim.challengeText.title_text", "bettingAnim.challengeText.text"}},
        {.movie = "ui_o_koth", .gate = "challengeAnim", .kind = Screen, .fields = {"challengeAnim.title", "challengeAnim.difficulty"}},
        {.movie = "ui_o_koth", .gate = "", .kind = Screen, .fields = {"nav.txt_buttons"}, .legend = true},
        {.movie = "ui_o_onlinelist", .gate = "", .kind = Screen, .fields = {"hof.trophy.trophy_title_#", "hof.trophy.trophyInfo_#.name", "hof.trophy.trophyInfo_#.stat"}, .rows = true, .built = true},
        {.movie = "ui_o_onlinelist", .gate = "", .kind = Screen, .fields = {"nav_line#.txt_playerButtons", "roomButtons.txt_roomButtons"}, .legend = true, .built = true},
        // Filled in offline as well, but shown only online.
        {.movie = "ui_ps_ArenaSelect", .gate = "P1VotePrompt", .kind = Screen, .fields = {"P1VotePrompt"}},
        {.movie = "ui_ps_ArenaSelect", .gate = "P2VotePrompt", .kind = Screen, .fields = {"P2VotePrompt"}},
        {"ui_s_MainMenu", "", Screen, {"cntrlDisconnect"}},
        // Button help at the bottom of any screen
        {"*", "", Screen, {"LegendText.text", "HelpText.text"}, "", false, false, L"", "", false, true},
        // Loaded together with fighter select, long before it is shown.
        {"ui_ps_ArenaSelect", "screen.labels", Screen, {"LegendItem.text"}, "", false, false, L"", "", false, true},
        // During a fight
        {"ui_i_HealthHUD", "", Fight, {"leftMessage.messageContainer.message"}, "", false, false, L"Player 1"},
        {"ui_i_HealthHUD", "", Fight, {"rightMessage.messageContainer.message"}, "", false, false, L"Player 2"},
        // Filled in long before they are shown, hence the gate.
        {"ui_i_HealthHUD", "leftClashResults", Fight, {"leftClashResults.title", "leftClashResults.desc"}, "", false, false, L"Player 1"},
        {"ui_i_HealthHUD", "rightClashResults", Fight, {"rightClashResults.title", "rightClashResults.desc"}, "", false, false, L"Player 2"},
        // Descriptions that follow the focused item
        {"ui_s_ScenarioMode", "", Detail, {"MissionText.MissionBody.MissionNum", "MissionText.MissionBody.MissionName", "MissionText.MissionBody.MissionBody", "MissionText.MissionDetails.Line#", "MissionDetails.DetailsBody"}, "", true},
        {"ui_s_ScenarioMode", "", Detail, {"TotalNumStars.TotalStars", "TotalNumStars.NumStars"}, "", true},
        {"ui_s_ChapterSelect", "", Detail, {"ChapterTextAll.ChapterHeader", "ChapterTextAll.ChapterName", "ChapterTextAll.SceneName"}},
        {"ui_s_ArchivesDLC", "", Detail, {"Small_Viewer.Viewer.Title", "Small_Viewer.Viewer.SubTitle", "SmallViewer_Info.description"}, "", true},
        {"ui_s_ArchivesDLC", "", Screen, {"unlocks.armoryTitle", "unlocks.armoryNum", "unlocks.accessCodeTitle", "unlocks.accessCodeNum"}, "", true, false, L"", "unlocks.armoryNum"},
        {"ui_s_ArchivesDLC", "LeftInfo_Group", Detail, {"LeftInfo_Group.cardInfo.title", "RightInfo_Group.bio", "RightInfo_Group.stats"}},
        {"ui_s_ArchivesDLC", "", Detail, {"Large_Viewer.Viewer.Title", "Large_Viewer.Viewer.PageNumber", "Large_Viewer.Viewer.descriptionText"}, "", true},
        {"ui_s_DLC", "", Detail, {"DetailView.Title", "DetailView.OfferName", "DetailView.PriceText", "DetailView.DescriptionText"}, "", true},
        {"ui_ps_LadderSelect", "", Detail, {"ListSelect.LadderTitle", "DescText_Anim.DescText", "ListSelect.LeaderboardLine"}},
        {"ui_s_LadderStats", "", Detail, {"StatList.Title", "StatList.LineItem_#"}},
        {"ui_h_herocard", "statsPage", Screen, {"stats.stat_#.txt_stat"}, "", false, false, L"", "", false, false, true},
        {"ui_h_herocard", "", Detail, {"UnlockDescription"}},
        // Without "TimeRemaining", which counts down.
        {.movie = "ui_h_herocard", .gate = "", .kind = Screen, .fields = {"badges.icon_#.Title", "badges.icon_#.valueText", "badges.boosticon_#.Title", "badges.boosticon_#.valueText"}},
        {"ui_i_movelist", "AddInfoBox", Detail, {"MoveTypeData", "AddInfoBox.TextBox", "MoveDamageText", "MoveDamageData", "StartUpTitle", "StartUpData", "HitText", "HitData", "BlockText", "BlockData", "MissText", "MissData"}, "", true, false, L"", "", true},
        {"ui_i_movelist", "AddInfoBox", Screen, {"AddInfoBox.TagText"}, "", false, false, L"", "", false, true},
    };
    return kGroups;
}

std::string known_movie_name(const std::string& movie) {
    for (const TextGroup& group : text_groups())
        if (group.movie[0] && group.movie[std::strlen(group.movie) - 1] != '*' && movie_matches(group.movie, movie)) return group.movie;
    return movie;
}

bool is_duplicate_field(const std::string& path) {
    for (const char* part : {"Shadow", "_Prev", "_prev", "TextPrev", ".prev", "MovesList_Next", "oldOptionText", "ArenaTitleNext"})
        if (path.find(part) != std::string::npos) return true;
    return false;
}

}  // namespace ija
