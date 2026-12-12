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
        // Ladder, story, S.T.A.R. Labs
        {"ui_ps_ladder", "", Screen, {"StageText.StageLabel", "LadderSelectText.currentTitleText", "LadderSelectText.currentBodyText"}},
        {"ui_s_ChapterTitles", "", Screen, {"ChapterTitle.num", "ChapterTitle.title", "CenterLargeText", "BodyText", "movieText"}},
        {"ui_s_ScenarioMode_IntroSplash", "", Screen, {"IntroSplash.TitleSmall", "IntroSplash.Title", "IntroSplash.BodyText", "NavButton.NavText"}},
        {"ui_i_ScenarioMissionDetails", "", Screen, {"Title", "MainTask", "TextRow#"}},
        // Both results are filled in when the mission loads; the label says which one is shown.
        {"ui_i_ScenarioWidgets", "results", Screen, {"results.failure"}, "", false, false, L"", "", false, false, false, "failure"},
        {"ui_i_ScenarioWidgets", "leftMessage.messageContainer", Screen, {"leftMessage.messageContainer.message"}},
        {"ui_i_ScenarioWidgets", "rightMessage.messageContainer", Screen, {"rightMessage.messageContainer.message"}},
        {"ui_i_ScenarioWidgets", "", Screen, {"CheckList.ListItem_#", "worldTextContainer"}},
        {"ui_i_ScenarioWidgets", "", Screen, {"moveHelper.move", "moveHelper.buttons"}, "", true, true},
        {"ui_i_ScenarioWidgets", "", Screen, {"ButtonMash.ButtonMash"}, "", true, true},
        {"ui_i_StoryWidgets*", "", Screen, {"FreeText_#.message", "FreeText_#.Buttons"}, "", false, true},
        {"ui_i_StoryWidgets*", "", Screen, {"Button_Group.Btn_#.Btn.text"}, "", true, true},
        {"ui_i_StoryWidgets*", "", Screen, {"ButtonMash.ButtonMash"}, "", true, true},
        // Online
        {"ui_o_mainmenu", "", Screen, {"dailyChallengePopup."}},
        {"ui_o_onlinePopups", "popup_findGame", Screen, {"popup_findGame."}},
        {"ui_o_onlinePopups", "challenged", Screen, {"challenged.Module_Group.Title", "challenged.Module_Group.Challenge_Rules", "challenged.Module_Group.Count", "challenged.nav"}},
        {"ui_o_curtain", "", Screen, {"curtainWrapper.prompt"}},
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
        {"ui_i_movelist", "AddInfoBox", Detail, {"MoveTypeData", "AddInfoBox.TextBox", "MoveDamageText", "MoveDamageData", "StartUpTitle", "StartUpData", "HitText", "HitData", "BlockText", "BlockData", "MissText", "MissData"}, "", true, false, L"", "", true},
        {"ui_i_movelist", "AddInfoBox", Screen, {"AddInfoBox.TagText"}, "", false, false, L"", "", false, true},
    };
    return kGroups;
}

// The game does not care about capital letters in these names; it opens "ui_ps_ladder" from the file ui_ps_Ladder.
static bool same_letters(const char* a, const char* b, size_t size) {
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
    for (size_t i = 0; i < size; ++i)
        if (lower(a[i]) != lower(b[i])) return false;
    return true;
}

bool movie_matches(const char* pattern, const std::string& movie) {
    const size_t size = std::strlen(pattern);
    if (size && pattern[size - 1] == '*') return movie.size() >= size - 1 && same_letters(pattern, movie.c_str(), size - 1);
    return movie.size() == size && same_letters(pattern, movie.c_str(), size);
}

std::string known_movie_name(const std::string& movie) {
    for (const TextGroup& group : text_groups())
        if (group.movie[0] && group.movie[std::strlen(group.movie) - 1] != '*' && movie_matches(group.movie, movie)) return group.movie;
    return movie;
}

size_t find_fragment(const std::string& path, const char* fragment, int* number) {
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    for (size_t start = 0; start < path.size(); ++start) {
        if (start && path[start - 1] != '.') continue;  // fragments begin at a clip name
        size_t at = start;
        int value = -1;
        const char* f = fragment;
        for (; *f; ++f) {
            if (*f == '#') {
                if (at >= path.size() || !digit(path[at])) break;
                int n = 0;
                while (at < path.size() && digit(path[at])) n = n * 10 + (path[at++] - '0');
                if (value < 0) value = n;
            } else if (at < path.size() && path[at] == *f) {
                ++at;
            } else {
                break;
            }
        }
        if (*f) continue;
        if (number) *number = value;
        return at;
    }
    return std::string::npos;
}

std::string canonical(const std::string& path) { return path.compare(0, 6, "_root.") == 0 ? path.substr(6) : path; }

bool is_duplicate_field(const std::string& path) {
    for (const char* part : {"Shadow", "_Prev", "_prev", "TextPrev", ".prev", "MovesList_Next", "oldOptionText", "ArenaTitleNext"})
        if (path.find(part) != std::string::npos) return true;
    return false;
}

}  // namespace ija
