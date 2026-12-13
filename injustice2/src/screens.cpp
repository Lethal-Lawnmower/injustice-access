// SPDX-License-Identifier: GPL-3.0-only
#include "screens.h"

#include <cwctype>
#include <map>

namespace ija {
namespace {

bool contains(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

}  // namespace

bool has_fragment(const std::string& path, const char* fragment) {
    const size_t end = find_fragment(path, fragment);
    return end == path.size() || (end != std::string::npos && path[end] == '.');
}

const std::vector<TextGroup>& text_groups() {
    using G = TextGroup;
    static const std::vector<TextGroup> kGroups = {
        // Message boxes. The buttons come last because they say how to answer.
        {G::Alert, "ui_c_MsgBox", {"msgBoxAnim.FrameTop.Pos.title.text", "msgBoxAnim.mainText.title", "msgBoxAnim.mainText.messaging",
            "prisVis.price.priceColor.priceText", "msgBoxAnim.navigationGroup.Pos.optionLeft", "msgBoxAnim.navigationGroup.Pos.optionLeftButton", "msgBoxAnim.navigationGroup.Pos.optionCenter", "msgBoxAnim.navigationGroup.Pos.optionCenterButton",
            "msgBoxAnim.navigationGroup.Pos.optionRight", "msgBoxAnim.navigationGroup.Pos.optionRightButton"}, 0, true},
        {G::Alert, "ui_s_ChapterSelect", {"popUp.FrameTop.Pos.title.text", "popUp.navigationGroup.Pos.optionLeft", "popUp.navigationGroup.Pos.optionLeftButton", "popUp.navigationGroup.Pos.optionRight", "popUp.navigationGroup.Pos.optionRightButton"}, 0, true},
        {G::Screen, "ui_s_MainMenu", {"pressStart.message.text"}},
        {G::Detail, "ui_s_MainMenu", {"bottomLeftMsg.message.text"}},
        {G::Detail, "ui_s_Options", {"Tooltip"}},
        {G::Screen, "ui_s_BetaBoot", {"betaMsg.Text"}},

        // Fighter select: the cursor has no text of its own; the name stands beside the picture.
        {G::Cursor, "ui_ps_CharGrid", {"P1module.charNameVis.nameText.Text"}, 1},
        {G::Cursor, "ui_ps_CharGrid", {"P2module.charNameVis.nameText.Text"}, 2},
        {G::Detail, "ui_ps_CharGrid", {"playerSelectGrid.lockInfo.lockMsg.Text"}},
        {G::Cursor, "ui_ps_CharGrid", {"difficultySelect.titleBox.titleText", "difficultySelect.optionBox.optionText"}},
        {G::Detail, "ui_ps_CharGrid", {"AIFighterVis.leftBackingVis.helpText.Text"}},
        {G::Cursor, "ui_ps_ArenaSelect", {"p1ArenaName.arenaName.Text"}, 1},
        {G::Cursor, "ui_ps_ArenaSelect", {"p2ArenaName.arenaName.Text"}, 2},
        {G::Screen, "ui_ps_ArenaSelect", {"InfoTextVis.InfoText.text", "warningTextAnim.warningText.Text"}},
        {G::Detail, "ui_ps_ArenaSelect", {"optionLineDesc.text"}},

        // Fight display. Health, meter, clashes and combos are handled in the reader.
        {G::Fight, "ui_i_HUD_General", {"centerMessage.msg.text"}},
        {G::Fight, "ui_i_HUD_General", {"leftNotification.notification.leftTitleText.text", "leftNotification.notification.rightTitleText.text",
            "leftNotification.notification.leftDescText.text", "leftNotification.notification.rightDescText.text"}, 1},
        {G::Fight, "ui_i_HUD_General", {"rightNotification.notification.leftTitleText.text", "rightNotification.notification.rightTitleText.text",
            "rightNotification.notification.leftDescText.text", "rightNotification.notification.rightDescText.text"}, 2},
        {G::Fight, "ui_i_HUD_General", {"leftSmallNote.msg.leftNote.text", "leftSmallNote.msg.rightNote.text"}, 1},
        {G::Fight, "ui_i_HUD_General", {"rightSmallNote.msg.leftNote.text", "rightSmallNote.msg.rightNote.text"}, 2},
        {G::Fight, "ui_i_HUD_General", {"challengeBox.desc.text", "challengeBox.progress.text"}},

        // Tutorials and story scenes with button prompts.
        {G::Screen, "ui_i_Tutorial", {"topMessage.title.text", "topMessage.mainText.textScaler.text", "topMessage.counter.counterText.text"}},
        {G::Screen, "ui_i_Tutorial", {"mainMessage.mainText.text", "mainMessage.promptText.text"}},
        {G::Screen, "ui_i_Tutorial", {"lowMsg.lowMsgVis.nav.Text"}},
        {G::Screen, "ui_i_Tutorial", {"leftSmallNote.msg.leftNote.text"}},
        {G::Screen, "ui_i_Tutorial", {"questTracker.questCount.questHeader.headerText.Text", "questTracker.questCount.quest#.summary.color.Text"}},
        {G::Screen, "ui_s_TutorialWindows", {"gridPos.Meter_#.TextStateVis.hitText.Text"}},

        // Rewards and results.
        {G::Alert, "ui_i_UniversalUnlock", {"unlockPopUpKrypt.ContextPreambleText.text", "unlockPopUpKrypt.unlockHeaderLarge.text",
            "unlockPopUpKrypt.unlockHeader.text", "unlockPopUpKrypt.gearText.text", "unlockPopUpKrypt.nav.text"}},
        {G::Screen, "ui_i_EndRound", {"winnerAnim.winnerName.text"}},
        {G::Screen, "ui_i_EndRound", {"matchRewardsBase.rewardsVisLeft.rewardInfo.rewardItem#.rewardState.rewardName.Text",
            "matchRewardsBase.rewardsVisLeft.rewardInfo.rewardItem#.rewardState.gearName.Text",
            "matchRewardsBase.rewardsVisLeft.rewardInfo.gearName.Text"}, 1},
        {G::Screen, "ui_i_EndRound", {"matchRewardsBase.rewardsVisRight.rewardInfo.rewardItem#.rewardState.rewardName.Text",
            "matchRewardsBase.rewardsVisRight.rewardInfo.rewardItem#.rewardState.gearName.Text",
            "matchRewardsBase.rewardsVisRight.rewardInfo.gearName.Text"}, 2},
        {G::Screen, "ui_i_EndRound", {"continueLeft.message.messageText"}},
        {G::Screen, "ui_s_EventResults", {"FrameTop.Pos.title.text", "msgBoxAnim.eventName.Text", "circleGraphics.header.Text", "circleGraphics.points.Text",
            "panel#.header.Text", "lineItem#.lineItemAnim.statText.Text", "lineItem#.lineItemAnim.LevelText.Text", "goalLineItem#.statText.Text",
            "goalLineItem#.LevelText.Text", "navigationGroup.Pos.Text"}},
        {G::Screen, "ui_s_LootChestUnlock", {"chestUnlock.lockedChest.unlockText.Text", "lootDrops.minorRewards.cell#.reward.Text"}},
        {G::Alert, "ui_s_LootChestUnlock", {"multiBuyPopUp.contributeText.Text", "multiBuyPopUp.amountSelect.amountText.Text",
            "multiBuyPopUp.payment.paymentAdjust.currencyText.Text", "multiBuyPopUp.buttonText.Text"}, 0, true},
        {G::Screen, "ui_s_LootChestUnlock", {"rerollPage.rerollResults.title.Text", "rerollPage.rerollResults.oldGear.Text", "rerollPage.rerollResults.newGear.Text",
            "rerollPage.rerollResults.details.Text", "transmogPage.transmogResults.title.Text"}},
        {G::Detail, "ui_s_LootChestUnlock", {"chestSelect.priceVis.price.descText", "chestSelect.priceVis.price.priceColor.priceText"}},

        // The card with everything about a piece of gear. It is attached to several screens.
        {G::Detail, "*", {"gearModule.gearName.Text", "module.gearName.Text", "gearCard.gearName.Text", "gearModule.level.Text", "module.level.Text",
            "gearCard.level.Text", "rarityState.rarityText.Text", "statsLine.strStat", "statsLine.ablStat", "statsLine.defStat", "statsLine.hrtStat",
            "xStatText.Text", "abilityDetailsAll.Text", "setBonuses.setBonus#.detailText.Text", "sellPrice.Text", "characterText.Text"}},

        // Multiverse: the event under the cursor and its rules.
        {G::Detail, "ui_s_Towers", {"eventDetailsLocation.eventDetails.eventDesc.eventTitle.Text", "eventDetailsLocation.eventDetails.eventDesc.eventLoreText.Text",
            "AIDifficultyMeter.AIDifficultyText.Text", "eventWarning#.warningText.Text.Text", "eventDesc.scoreLine.highscoreHeader.Text", "eventDesc.scoreLine.rankHeader.Text"}},
        {G::Detail, "ui_s_Towers", {"portalDetails.titleModule.titleText.Text", "portalDetails.titleModule.guildTitleText.Text", "portalDetails.titleModule.portalAlign.typeText.Text",
            "portalDetails.titleModule.threatLevel.difficultyText.Text", "portalDetails.titleModule.threatLevel.earthText.Text", "portalDetails.titleModule.timerText.Text", "portalDetails.titleModule.portalAlign.goalVisPos.promptVis.prompt.Text"}},
        {G::Detail, "ui_s_Towers", {"towerSelect.reqModule.reqTitleText.Text", "towerSelect.reqModule.reqText#.TextItem.Text",
            "towerSelect.reqModule.rewardTitleText.Text", "towerSelect.reqModule.rewardText#.TextItem.Text"}},
        {G::Alert, "ui_s_Towers", {"contributePopUp.contributeText.Text", "contributePopUp.payment.currencyText.Text", "contributePopUp.buttonText.Text"}, 0, true},
        {G::Detail, "ui_s_TowersProgression", {"infoVis.info.iconBox.oppNum.Text.Text", "infoVis.info.iconBox.oppName.Text", "modifiers.modifier_#.modName.Text", "modifiers.modifier_#.modDesc.Text",
            "challenge_#.challenge.Text", "challenge_#.header.Reward.Text", "lockStates.lockText.Text"}},
        {G::Detail, "ui_s_TowersProgression", {"progressionBacking.helptText.titleText.Text", "progressionBacking.helptText.descText.Text"}},

        {G::Detail, "ui_i_movelist", {"AdditionalInfoTextBox.text"}},
        {G::Detail, "ui_i_PracticeOptions", {"recordOptions.HelpText"}},
        {G::Screen, "ui_o_Connecting", {"connecting.mainText.text", "connecting.buttons.nav.text"}},
        {G::Screen, "ui_s_ConnectionStatus", {"baseScreen.titleModule.title.Text", "baseScreen.buttonPrompt.buttonText.Text"}},
    };
    return kGroups;
}

bool selected_is_focus(const std::string& movie, const std::string& clip) {
    if (movie == "ui_ps_CharGrid" || movie == "ui_i_pauseLoadouts" || movie == "ui_c_LoadScreen")
        for (const char* cell : {"CAPSelect.Cell_#.backing", "AILoadout.Cell_#.backing", "CAPSelectP#.Cell_#.backing", "AILoadoutP#.Cell_#.backing"})
            if (has_fragment(clip, cell)) return true;
    return (movie == "ui_s_TowersProgression" && has_fragment(clip, "ladderCells.Cell_#.playerCell")) ||
           (movie == "ui_s_ControllerConfig" && !contains(clip, "button"));
}

bool is_private(const std::string& movie, const std::string& path) {
    (void)movie;
    for (const char* part : {"amertag", "amerTag", "chatEntry", "chatText", "inputBox.inputText", "fieldText", "onlineName", "assword", "mail"})
        if (contains(path, part)) return true;
    return false;
}

bool is_ignored(const std::string& movie, const std::string& path) {
    if (movie == "ui_c_subtitles" || movie == "ui_i_GameSaveIcon" || movie == "ui_i_HUD_IgnorePause" || movie == "ui_i_InputVisualizer") return true;
    for (const char* part : {"hadow", "subtitleShad", "BenchmarkStats", "leftFocus.", "rightFocus.", "ButtonLogs"})
        if (contains(path, part)) return true;
    return false;
}

bool is_title(const std::string& movie, const std::string& path) {
    static const std::vector<std::pair<const char*, const char*>> kTitles = {
        {"ui_s_MainMenu", "mainMenu.menuLines.parentText.parentText.Text"}, {"ui_s_Options", "GridSelectInterface.Title.Text"},
        {"ui_ps_ArenaSelect", "matchOptionsLocation.panelHeader.headerText.Text"}, {"ui_ps_SkinSelect", "skinSelect_P#.panelHeader.headerText.Text"},
        {"ui_i_PracticeOptions", "practiceOptions.Title.Text"}, {"ui_i_PracticeOptions", "aiOptions.Title.Text"}, {"ui_i_PracticeOptions", "recordOptions.Title.Text"},
        {"ui_s_AIFighter", "Sections.grid.HeaderTextVis.Text"}, {"ui_s_Towers", "eventHeader.header.Text"}, {"ui_s_ChapterSelect", "BaseScreen.elements.title.chapterText.Text"}};
    for (const auto& [name, field] : kTitles)
        if (movie == name && has_fragment(path, field)) return true;
    return false;
}

std::string short_movie_name(const std::string& name) {
    const size_t slash = name.find_last_of("/\\");
    std::string out = slash == std::string::npos ? name : name.substr(slash + 1);
    if (const size_t dot = out.find('.'); dot != std::string::npos) out.resize(dot);
    return out;
}

std::wstring button_name(const std::wstring& token) {
    // The pictures the game draws for these tokens are named after the buttons of an Xbox pad.
    static const std::map<std::wstring, std::wstring> kNames = {
        {L"LSH", L"Left Shoulder"}, {L"RSH", L"Right Shoulder"}, {L"LTRIG", L"Left Trigger"}, {L"RTRIG", L"Right Trigger"},
        {L"L1", L"Left Shoulder"}, {L"R1", L"Right Shoulder"}, {L"L2", L"Left Trigger"}, {L"R2", L"Right Trigger"},
        {L"PS4_L1", L"L1"}, {L"PS4_R1", L"R1"}, {L"PS4_L2", L"L2"}, {L"PS4_R2", L"R2"}, {L"PS4_Select", L"Select"}, {L"PS4_Start", L"Options"},
        {L"X360_Select", L"Back"}, {L"X360_Start", L"Start"},
        {L"LThumb", L"Left Stick"}, {L"RThumb", L"Right Stick"}, {L"RThumb_LR", L"Right Stick left or right"}, {L"RThumb_UD", L"Right Stick up or down"},
        {L"LThumb_UD", L"Left Stick up or down"},
        {L"FP", L"X"}, {L"BP", L"Y"}, {L"FK", L"A"}, {L"BK", L"B"},  // the game's own pairs, "[!FP]/[!X]"
        {L"Towards", L"Toward"}, {L"TowardsUp", L"Toward Up"}, {L"TowardsDown", L"Toward Down"}, {L"AwayUp", L"Away Up"}, {L"AwayDown", L"Away Down"},
        {L"TowardsLeft", L"Left"}, {L"TowardsRight", L"Right"}, {L"+", L"plus"}, {L"-", L"minus"}, {L",", L","},
        {L"mousewheel", L"Mouse Wheel"}, {L"MouseLeftLR", L"Left Mouse Button"}, {L"MouseRightLR", L"Right Mouse Button"}};
    if (const auto name = kNames.find(token); name != kNames.end()) return name->second;
    if (token.compare(0, 6, L"Qsmall") == 0 || token.compare(0, 6, L"Qlarge") == 0 || token.compare(0, 7, L"Qadjust") == 0) return {};  // only space
    if (token.size() > 1 && token[0] == L'!') {  // "!1Confirm": the action, for player 1
        const std::wstring action = token.substr(token.size() > 2 && std::iswdigit(token[1]) ? 2 : 1);
        return button_name(action);
    }
    // Keys carry Windows' key code in hexadecimal: "vk0D_INT" is Enter.
    if (token.size() < 4 || token.compare(0, 2, L"vk") != 0 || !std::iswxdigit(token[2]) || !std::iswxdigit(token[3])) return token;
    const unsigned key = std::stoul(token.substr(2, 2), nullptr, 16);
    static const std::map<unsigned, const wchar_t*> kKeys = {
        {0x08, L"Backspace"}, {0x09, L"Tab"}, {0x0D, L"Enter"}, {0x13, L"Pause"}, {0x14, L"Caps Lock"}, {0x1B, L"Escape"}, {0x20, L"Space"},
        {0x21, L"Page Up"}, {0x22, L"Page Down"}, {0x23, L"End"}, {0x24, L"Home"}, {0x25, L"Left Arrow"}, {0x26, L"Up Arrow"}, {0x27, L"Right Arrow"}, {0x28, L"Down Arrow"},
        {0x2C, L"Print Screen"}, {0x2D, L"Insert"}, {0x2E, L"Delete"}, {0x5B, L"Left Windows"}, {0x5D, L"Menu Key"},
        {0x6A, L"Numpad Star"}, {0x6B, L"Numpad Plus"}, {0x6D, L"Numpad Minus"}, {0x6E, L"Numpad Period"}, {0x6F, L"Numpad Slash"},
        {0x90, L"Num Lock"}, {0x91, L"Scroll Lock"}, {0xA0, L"Left Shift"}, {0xA1, L"Right Shift"}, {0xA2, L"Left Control"}, {0xA3, L"Right Control"},
        {0xA4, L"Left Alt"}, {0xA5, L"Right Alt"}, {0xBA, L"Semicolon"}, {0xBB, L"Equals"}, {0xBC, L"Comma"}, {0xBD, L"Minus"}, {0xBE, L"Period"},
        {0xBF, L"Slash"}, {0xC0, L"Tilde"}, {0xDB, L"Left Bracket"}, {0xDC, L"Backslash"}, {0xDD, L"Right Bracket"}, {0xDE, L"Apostrophe"}};
    if (const auto name = kKeys.find(key); name != kKeys.end()) return name->second;
    if ((key >= '0' && key <= '9') || (key >= 'A' && key <= 'Z')) return std::wstring(1, static_cast<wchar_t>(key));
    if (key >= 0x60 && key <= 0x69) return L"Numpad " + std::to_wstring(key - 0x60);
    if (key >= 0x70 && key <= 0x87) return L"F" + std::to_wstring(key - 0x6F);
    return token;
}

}  // namespace ija
