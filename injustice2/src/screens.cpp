// SPDX-License-Identifier: GPL-3.0-only
#include "screens.h"

#include <cwctype>
#include <map>
#include <set>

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
        {G::Detail, "ui_s_Options", {"Tooltip.tooltipStop.description.text"}},  // its title repeats the line
        {G::Screen, "ui_s_BetaBoot", {"betaMsg.Text"}},

        // Fighter select: the cursor has no text of its own; the name stands beside the picture.
        {G::Cursor, "ui_ps_CharGrid", {"P1module.charNameVis.nameText.Text"}, 1},
        {G::Cursor, "ui_ps_CharGrid", {"P2module.charNameVis.nameText.Text"}, 2},
        {G::Detail, "ui_ps_CharGrid", {"playerSelectGrid.lockInfo.lockMsg.Text"}},
        {G::Alert, "ui_ps_CharGrid", {"P1module.CAPSelect.panelHeader.headerText.Text"}},  // left and right through the loadouts, without a cursor
        {G::Alert, "ui_ps_CharGrid", {"P2module.CAPSelect.panelHeader.headerText.Text"}},
        {G::Cursor, "ui_ps_CharGrid", {"difficultySelect.titleBox.titleText", "difficultySelect.optionBox.optionText"}},
        {G::Detail, "ui_ps_CharGrid", {"AIFighterVis.leftBackingVis.helpText.Text"}},
        {G::Detail, "ui_ps_CharGrid", {"P1module.comingSoonText.Text", "P1module.InstallStatus.Text"}},
        {G::Screen, "ui_i_pauseLoadouts", {"pauseMods.CAPSelectP1.panelHeader.headerText.Text"}, 1},
        {G::Screen, "ui_i_pauseLoadouts", {"pauseMods.CAPSelectP2.panelHeader.headerText.Text"}, 2},
        {G::Cursor, "ui_ps_ArenaSelect", {"p1ArenaName.arenaName.Text"}, 1},
        {G::Cursor, "ui_ps_ArenaSelect", {"p2ArenaName.arenaName.Text"}, 2},
        // Shaders, and the four turtles: pictures, and the name of the one under the cursor in the header.
        {G::Screen, "ui_ps_SkinSelect", {"turtleSelect_P#.panelHeader.chooseText.Text"}},
        {G::Cursor, "ui_ps_SkinSelect", {"turtleSelect_P1.panelHeader.headerText.Text"}, 1},
        {G::Cursor, "ui_ps_SkinSelect", {"turtleSelect_P2.panelHeader.headerText.Text"}, 2},
        {G::Cursor, "ui_ps_SkinSelect", {"skinSelect_P1.panelHeader.headerText.Text"}, 1},
        {G::Cursor, "ui_ps_SkinSelect", {"skinSelect_P2.panelHeader.headerText.Text"}, 2},
        {G::Screen, "ui_ps_ArenaSelect", {"InfoTextVis.InfoText.text", "warningTextAnim.warningText.Text"}},
        {G::Screen, "ui_ps_ArenaSelect", {"matchOptionsLocation.panelHeader.headerText.Text", "matchOptionsLocation.option#.optionLine.text", "matchOptionsLocation.option#.switchModule_P1.settingText.Text",
            "matchOptionsLocation.option#.switchModule_P2.settingText.Text", "matchOptionsLocation.option#.optionLineDesc.text"}},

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
        // A new instruction comes before what is still being said about the fight. Combo lessons: lessons.cpp.
        {G::Alert, "ui_i_Tutorial", {"topMessage.title.text", "topMessage.mainText.textScaler.text"}},
        {G::Screen, "ui_i_Tutorial", {"topMessage.counter.counterText.text"}},
        {G::Screen, "ui_i_Tutorial", {"topMessage.SlideOutMoreInfo.msg.text"}},
        {G::Alert, "ui_i_Tutorial", {"mainMessage.mainText.text"}},
        {G::Screen, "ui_i_Tutorial", {"mainMessage.promptText.text"}},  // "[A] OK" comes a second later and must not cut the text off
        {G::Screen, "ui_i_Tutorial", {"lowMsg.lowMsgVis.nav.Text"}},
        {G::Screen, "ui_i_Tutorial", {"leftSmallNote.msg.leftNote.text"}},
        {G::Screen, "ui_i_Tutorial", {"questTracker.questCount.questHeader.headerText.Text", "questTracker.questCount.quest#.summary.color.Text"}},

        // Rewards and results.
        {G::Alert, "ui_i_UniversalUnlock", {"unlockPopUpKrypt.ContextPreambleText.text", "unlockPopUpKrypt.unlockHeaderLarge.text",
            "unlockPopUpKrypt.unlockHeader.text", "unlockPopUpKrypt.gearText.text", "unlockPopUpKrypt.nav.text"}},
        {G::Screen, "ui_i_EndRound", {"winnerAnim.winnerName.text"}},
        {G::Screen, "ui_i_EndRound", {"matchRewardsBase.rewardsVisLeft.rewardInfo.gearName.Text", "matchRewardsBase.rewardsVisLeft.rewardInfo.rewardItem#.rewardState.rewardName.Text",
            "matchRewardsBase.rewardsVisLeft.rewardInfo.rewardItem#.rewardState.gearName.Text"}, 1},
        {G::Screen, "ui_i_EndRound", {"matchRewardsBase.rewardsVisRight.rewardInfo.gearName.Text", "matchRewardsBase.rewardsVisRight.rewardInfo.rewardItem#.rewardState.rewardName.Text",
            "matchRewardsBase.rewardsVisRight.rewardInfo.rewardItem#.rewardState.gearName.Text"}, 2},
        {G::Screen, "ui_i_EndRound", {"continueLeft.message.messageText"}},
        {G::Screen, "ui_i_EndRound", {"gearBaseLeft.gearVis0.gearVis.gearAcquired.newGearText.Text"}},
        {G::Screen, "ui_i_EndRound", {"gearBaseRight.gearVis0.gearVis.gearAcquired.newGearText.Text"}, 2},
        {G::Screen, "ui_s_EventResults", {"FrameTop.Pos.title.text", "msgBoxAnim.eventName.Text", "panel#.header.Text", "lineItem#.lineItemAnim.statText.Text", "lineItem#.lineItemAnim.LevelText.Text", "goalLineItem#.statText.Text",
            "goalLineItem#.LevelText.Text"}},
        {G::Screen, "ui_s_EventResults", {"circleGraphics.points.Text"}},
        {G::Screen, "ui_s_EventResults", {"navigationGroup.Pos.Text"}},
        {G::Screen, "ui_s_LootChestUnlock", {"lootDrops.minorRewards.cell#.reward.Text"}},
        {G::Alert, "ui_s_LootChestUnlock", {"multiBuyPopUp.contributeText.Text", "multiBuyPopUp.amountSelect.amountText.Text",
            "multiBuyPopUp.payment.paymentAdjust.currencyText.Text", "multiBuyPopUp.buttonText.Text"}, 0, true},
        {G::Screen, "ui_s_LootChestUnlock", {"rerollPage.rerollResults.title.Text", "rerollPage.rerollResults.oldGear.Text", "rerollPage.rerollResults.newGear.Text",
            "rerollPage.rerollResults.details.Text", "transmogPage.transmogResults.title.Text"}},
        {G::Detail, "ui_s_LootChestUnlock", {"chestUnlock.lockedChest.unlockText.Text"}},
        {G::Detail, "ui_s_LootChestUnlock", {"chestSelect.priceVis.price.priceColor.priceText"}},
        {G::Detail, "ui_s_LootChestUnlock", {"wallet.walletPos.entryCoins.addition.Text", "wallet.walletPos.entryPremium.addition.Text",
            "wallet.walletPos.entryRerollTokens.addition.Text", "wallet.walletPos.entryGuildCoins.addition.Text"}},

        // The card with everything about a piece of gear. It is attached to several screens.
        {G::Detail, "*", {"gearModule.gearName.Text", "module.gearName.Text", "gearCard.gearName.Text", "gearModule.level.Text", "module.level.Text",
            "gearCard.level.Text", "rarityState.rarityText.Text", "statsLine.strStat", "statsLine.ablStat", "statsLine.defStat", "statsLine.hrtStat",
            "xStatText.Text", "abilityShortText.Text", "abilityDetailsAll.Text", "setBonuses.setBonus#.detailText.Text", "sellPrice.Text", "characterText.Text"}},

        // Multiverse: the event under the cursor and its rules.
        {G::Detail, "ui_s_Towers", {"eventDetailsLocation.eventDetails.eventDesc.eventTitle.Text", "eventDetailsLocation.eventDetails.eventDesc.eventLoreText.Text",
            "AIDifficultyMeter.AIDifficultyText.Text", "eventWarning#.warningText.Text.Text", "eventDesc.scoreLine.highscoreHeader.Text", "eventDesc.scoreLine.rankHeader.Text"}},
        {G::Detail, "ui_s_Towers", {"portalDetails.titleModule.titleText.Text", "portalDetails.titleModule.guildTitleText.Text", "portalDetails.titleModule.portalAlign.typeText.Text",
            "portalDetails.titleModule.threatLevel.difficultyText.Text", "portalDetails.titleModule.threatLevel.earthText.Text", "portalDetails.titleModule.timerText.Text"}},
        {G::Detail, "ui_s_Towers", {"towerSelect.reqModule.reqTitleText.Text", "towerSelect.reqModule.reqText#.TextItem.Text",
            "towerSelect.reqModule.rewardTitleText.Text", "towerSelect.reqModule.rewardText#.TextItem.Text"}},
        {G::Alert, "ui_s_Towers", {"contributePopUp.contributeText.Text", "contributePopUp.payment.currencyText.Text", "contributePopUp.buttonText.Text"}, 0, true},
        {G::Detail, "ui_s_TowersProgression", {"infoVis.info.iconBox.oppNum.Text.Text", "infoVis.info.iconBox.oppName.Text", "modifiers.modifier_#.modName.Text", "modifiers.modifier_#.modDesc.Text",
            "challenge_#.challenge.Text", "challenge_#.header.Reward.Text", "lockStates.lockText.Text", "lockStates.timerState.timerText.Text"}},
        {G::Detail, "ui_s_TowersProgression", {"progressionBacking.helptText.titleText.Text", "progressionBacking.helptText.descText.Text"}},

        {G::Detail, "ui_i_movelist", {"AdditionalInfoTextBox.text"}},
        {G::Detail, "ui_i_PracticeOptions", {"recordOptions.HelpText"}},
        {G::Screen, "ui_o_Connecting", {"connecting.mainText.text", "connecting.buttons.nav.text"}},
        {G::Screen, "ui_s_ConnectionStatus", {"baseScreen.titleModule.title.Text", "baseScreen.globalInfo.cell_#.state.Text", "baseScreen.playerInfo#.cell_#.state.Text", "baseScreen.buttonPrompt.buttonText.Text"}},

        // Online.
        {G::Screen, "ui_o_Connecting", {"looking.mainText.text", "looking.modeType.Text", "looking.matchType.Text", "looking.matchTextBig.text", "looking.matchTextSmall.text",
            "looking.helpText.text", "looking.buttonText.text"}},
        {G::Screen, "ui_o_ChatLobby", {"RoomListInterfaceElement.onlineTitle.text"}},
        {G::Alert, "ui_o_ChatLobby", {"PlayerListContainerElement.backing.FrameTop.Pos.title.text", "backing.navigationGroup.Pos.optionLeft", "backing.navigationGroup.Pos.optionLeftButton",
            "backing.navigationGroup.Pos.optionRight", "backing.navigationGroup.Pos.optionRightButton"}, 0, true},
        {G::Screen, "ui_o_ChatLobbyTop", {"roomText.CurrentRoomNameTextElement", "playerCount.PlayerCountTextElement", "onlineSort.HeaderView.Text", "MultiSelectInterfaceElement.inviteHeader.text"}},
        {G::Screen, "ui_o_Leaderboard", {"leaderboard.titles.titleText.title.text", "leaderboard.titles.subtitleText.mode.text"}},
        // The ticker (onlineMainMenu.panel.news) changes every eight seconds for ever; F3 reads it.
        {G::Screen, "ui_o_MainMenu", {"factionChallenges.challenge#.summary.color.Text", "factionChallenges.challenge#.type.challengeCounter.Text"}},
        {G::Screen, "ui_o_Curtain", {"Player#CharacterNameElement.TextElement.Text", "PromptAnimElement.PromptElement.PromptTextElement.Text"}},
        {G::Screen, "ui_o_Theater", {"topText.pos.centerText.text", "topText.pos.leftDetailTitle.text", "topText.pos.leftDetailDesc.text", "topText.pos.rightDetailTitle.text",
            "topText.pos.rightDetailDesc.text", "topText.pos.leftDetailTitleVert.text", "topText.pos.leftDetailDescVert.text", "topText.pos.rightDetailTitleVert.text",
            "topText.pos.rightDetailDescVert.text"}},
        {G::Alert, "ui_o_Theater", {"matchResultsBetPopup.title.Text"}},
        {G::Detail, "ui_k_KombatKard", {"StatTextInterface.Cell_#.FocusElement.title.TitleText", "StatTextInterface.Cell_#.FocusElement.value.ValueText"}},
        {G::Detail, "ui_k_KombatKard", {"progressChallenge#.challengeTitle.text", "progressChallenge#.challengeDesc.text", "progressChallenge#.progNum.text", "progressChallenge#.rewardDesc.text"}},
        {G::Detail, "ui_k_KombatKard", {"CharacterHistory_#.rank.RankText", "CharacterHistory_#.character.CharacterNameText", "CharacterHistory_#.wins.WinsText", "CharacterHistory_#.losses.LossesText",
            "CharacterHistory_#.winPercent.WinPercentText"}},
        {G::Screen, "ui_k_KombatKard", {"ProgressPageElementsInterface.TitleTextElement.Text",
            "PlayersPageElementsInterface.TitleTextElement.Text", "HistoryPageElementsInterface.TitleTextElement.Text"}},

        // Guilds.
        {G::Screen, "ui_s_Guilds", {"pendingRequests.titleText.Text", "editGuild.titleText.Text", "joinGuildPage.titleText.Text", "joinGuild.titleText.Text", "createGuild.titleText.Text",
            "editBanner.titleText.Text", "joinGuildPage.infoBox.infoText.Text"}},
        {G::Screen, "ui_s_Guilds", {"trophies.topBanner.guildTrophies", "trophies.topBanner.trophyCount", "trophies.topBanner.nextStageText"}},
        {G::Detail, "ui_s_Guilds", {"challengeBox#.challengeTitle", "challengeBox#.challengeDescription", "challengeBox#.numberAchieved", "challengeBox#.challengeTimeRemaining"}},
        // A on a guild: its page, from the attached movie ui_k_GuildInfoModule (texts written, then infoModulePage BuildOn; logged 2026-12-13).
        {G::Alert, "ui_s_Guilds", {"infoPanel.guildInfo.guildName.Text", "infoPanel.guildInfo.guildMotto.Text", "infoPanel.guildInfo.guildID.Text",
            "infoPanel.guildInfo.guildMemberCount.Text", "infoPanel.guildInfo.guildLevelRequirement.Text", "infoPanel.guildInfo.timeRemaining.timeRemaining.Text",
            "infoPanel.guildInfo.createdBy.Text", "infoPanel.guildInfo.createdByTag.Text", "infoPanel.guildInfo.createdByMotto.Text", "infoPanel.guildTrophies.trophiesTitle.Text",
            "infoPanel.guildTrophies.recentTitle", "infoPanel.guildTrophies.cell#.trophy.titleText", "infoPanel.guildTrophies.cell#.trophy.levelText",
            "infoPanel.guildTrophies.cell#.trophy.rewardText"}, 0, true},
        {G::Alert, "ui_s_Guilds", {"messagePanel.titleText", "messagePanel.promptText", "messagePanel.messageText"}, 0, true},  // the join request (label "Message"; not logged)
        {G::Detail, "ui_s_Guilds", {"playerInfoPage.module.activityText", "playerInfoPage.module.dailyText", "playerInfoPage.module.weeklyText", "playerInfoPage.module.lifetimeText"}},
        {G::Screen, "ui_s_Guilds", {"EditGuildHeader.guildName", "EditGuildHeader.rankHeaderText", "EditGuildHeader.rankText", "EditGuildHeader.guildPointsHeader", "EditGuildHeader.pointsText"}},
        {G::Screen, "ui_s_GuildPortalInvite", {"baseScreen.Title.text", "baseScreen.buttonText.text"}},

        // Gear and customizing.
        {G::Cursor, "ui_s_CAPCustomization", {"Dyes.dyeHeader.dyeName.Text", "Dyes.dyeHeader.levelText.Text"}},
        {G::Detail, "ui_s_CAPCustomization", {"Dyes.priceVis.price.priceColor.priceText"}},
        {G::Detail, "ui_s_CAPCustomization", {"Dyes.genMsgVis.message.descText"}},
        {G::Screen, "ui_s_CAPCustomization", {"selectedCharacter.characterName.Text", "loadoutModule.loadoutTitle.Text"}},
        {G::Screen, "ui_s_CAPSummaryPage", {"selectedCharacter.characterName.Text"}},
        {G::Detail, "ui_s_CAPSummaryPage", {"setBonus.setTitle.titleText.Text", "setBonus.setTitle.gearSetName.Text", "setBonus.setEquipText.Text", "setBonus.setHeaderBar.setTitle.Text",
            "setBonus.setHeaderBar.setTitleRight.Text", "setBonus.setBonuses.setBonus#.completionText.Text"}},
        {G::Alert, "ui_s_Inventory", {"inventoryPopup.popUp.FrameTop.Pos.title.text", "inventoryPopup.popUp.navigationGroup.Pos.optionLeft", "inventoryPopup.popUp.navigationGroup.Pos.optionLeftButton",
            "inventoryPopup.popUp.navigationGroup.Pos.optionRight", "inventoryPopup.popUp.navigationGroup.Pos.optionRightButton"}, 0, true},
        {G::Screen, "ui_s_Inventory", {"gearGrid.warningMessage.msg.Text", "gearGrid.AwarenessText.Container.Text", "gearGrid.itemCountVis.itemCount.Text"}},
        {G::Detail, "ui_s_Inventory", {"gearGrid.priceVis.price.descText", "gearGrid.priceVis.price.priceColor.priceText", "gearGrid.walletVis.wallet.color.Text"}},
        {G::Screen, "ui_s_GearCardPopup", {"buttonCallouts.prompt.Text"}},
        {G::Detail, "ui_s_GearCharacterSelect", {"charSelectVis.priceVis.price.descText", "charSelectVis.priceVis.price.priceColor.priceText"}},
        {G::Screen, "ui_s_GearFilter", {"gearFilter.filterHeaderText.Text", "gearFilter.headerDescText.Text"}},
        {G::Screen, "ui_s_LootChestUnlock", {"rerollPage.topHelp.helpText.Text", "transmogPage.topHelp.helpText.Text", "buyChestWait.unlockText.Text"}},

        // AI battles.
        {G::Screen, "ui_s_AIF_BattleLog", {"BaseGridSelect.TextVis.MainText", "DefendingGrid.Defending_NoMatchesVis.Defending_NoMatches.Text", "AttackingGrid.Attacking_NoMatchesVis.Attacking_NoMatches.Text"}},
        {G::Screen, "ui_s_AIF_EndMatch", {"EndScreenVis.Team_#.WinnerTextVis.WinnerText.Text", "EndScreenVis.PromptTextVis.Text"}},
        {G::Screen, "ui_s_AIF_SelectOpponent", {"BaseGridSelect.backingAnim.FrameTop.Pos.title.text", "BaseGridSelect.titleText.Text"}},

        // Story.
        {G::Screen, "ui_s_ChapterTitles", {"ChapterTitle.num.text", "ChapterTitle.title.text"}},
        {G::Screen, "ui_s_ChapterTitles", {"TitleCardPos.TitleCard_Center.title.text", "TitleCardPos.TitleCard_Left.title.text", "TitleCardPos.TitleCard_Right.title.text",
            "TitleCardPos.TitleCard_CenterBig.title.text", "TitleCardPos.TitleCard_Subtitle.title.text"}},
        {G::Screen, "ui_s_ChapterTitles", {"rewards.rewardText.Text"}},
        {G::Cursor, "ui_s_ChapterSelect", {"title.nameText.Text", "title.sceneText.Text"}},
        {G::Detail, "ui_s_ChapterSelect", {"completionModule.completionTotal.Text", "completionModule.charCompletion#.completionText.Text"}},
        {G::Alert, "ui_s_ChapterSelect", {"warningState.warningText.Text"}},
        // The names first: there are about four seconds to choose, and the sides change from fight to fight.
        {G::Alert, "ui_s_StoryQTE", {"leftPlayerNameTransitions.leftPlayerName.Text", "rightPlayerNameTransitions.rightPlayerName.Text", "baseScreen.messageVis.messageText.Text"}},

        // Settings and the rest.
        {G::Screen, "ui_s_Brightness", {"BaseBrightnessInterface.Title.Text", "BaseBrightnessInterface.brightness.HDRSupportMsg.message.Text",
            "HDRCalibrationVis.page.helpText"}},
        {G::Detail, "ui_s_Brightness", {"BaseBrightnessInterface.brightness.helpText.text"}},
        {G::Detail, "ui_s_Brightness", {"HDRCalibrationVis.page.currentValue"}},
        {G::Screen, "ui_s_ControllerConfig", {"BaseScreen.Elements.Title.Text"}},
        {G::Alert, "ui_s_ControllerConfig", {"savePrompt.msg.text", "savePrompt.prompt.text", "savePromptLarge.msg.text", "savePromptLarge.prompt.text"}, 0, true},
        {G::Screen, "ui_s_DailyChallengesPopup", {"dailyChallenges.noChallenges.message.msgText", "challenge#.challengeInfo.titleText", "challenge#.challengeInfo.descText",
            "challenge#.challengeInfo.progressText"}},
        {G::Screen, "ui_s_MainMenuBanners", {"challengeInfo.challengeHeader.Text", "challengeInfo.challenge#.summary.color.Text", "challengeInfo.challenge#.type.challengeCounter.Text"}},
        {G::Screen, "ui_s_InGameStore", {"BaseStoreScreen.titles.titleText.title.text", "BaseStoreScreen.Title.Text"}},
        {G::Detail, "ui_s_InGameStore", {"DetailsView.TitleText", "DetailsView.ProductName.ProductNameText.Text", "DetailsView.ProductQuantityText", "DetailsView.PriceText.PriceText",
            "DetailsView.ScrollingTextInterface.ScrollingText.Text", "DetailsView.ButtonText.BuyButton"}},
        {G::Screen, "ui_s_LegalDocumentViewer", {"LegalDocViewer.Header.TitleTextElement.statsTitle.Text", "LegalDocViewer.TextWindow.InstructionsText.Text", "LegalDocViewer.NavButtonsElement.ButtonText.Text"}},
        {G::Screen, "ui_s_ThankYou", {"textVis.text"}},
        {G::Screen, "ui_s_TutorialHub", {"Screen.header.Text", "Screen.completionBar.completion.title.Text"}},
        {G::Detail, "ui_s_TutorialHub", {"Screen.topDesc.Text"}},
        {G::Detail, "ui_s_TutorialHub", {"details.rewardBox.rewardText.Text"}},
        {G::Screen, "ui_s_ArenaFilter", {"arenaFilter.headerText.Text", "arenaFilter.instructionalText.Text"}},
        {G::Screen, "ui_s_MatchReplay", {"BaseScreen.Elements.Header.titles.MainHeader.Text", "BaseScreen.Elements.HelpText.text"}},
        {G::Screen, "ui_s_Upsell_InGameCom", {"InGameComs.TextLayer.HeaderText.Text", "InGameComs.TextLayer.MainText.Text", "OfferLayer.TextBoxes.TitleText", "OfferLayer.TextBoxes.DescriptionText",
            "OfferLayer.TextBoxes.PriceText", "OfferLayer.TextBoxes.DiscountedPriceText", "InGameComs.SurveyLayer.HeaderText.Text", "specialOffer.title.text", "specialOffer.mainText.text", "specialOffer.prompt.text"}},
        {G::Screen, "ui_s_Upsell", {"messageScreen.header", "messageScreen.message", "messageScreen.callToAction.text", "messageScreen.prompt.text", "banner.prompt.text", "bigVideoScreen.prompt.text"}},
        {G::Screen, "ui_c_LoadScreen", {"textOnlyTip.tipVis.FrameTop.Pos.title.text", "textOnlyTip.tipVis.tipText.Text", "clashTip.tipVis.title.Text", "clashTip.tipVis.tipText.Text", "controllerTip.tipVis.title.Text"}},
        {G::Screen, "ui_c_LoadScreen", {"towerModule.nextOppText.textVis.Text", "towerModule.challengeBox.desc.text", "towerModule.modifiers.modifier#.itemVis.nameText", "towerModule.modifiers.modifier#.itemVis.descText"}},
        {G::Screen, "ui_i_MatchPlayback", {"BaseScreen.Elements.BottomMessage.text"}},
        {G::Screen, "ui_i_movelist", {"MoveListBaseLayer.Elements.CharText.Text", "MoveListBaseLayer.Elements.moveTaggingCallout.text"}},
        {G::Screen, "ui_i_movelist", {"GridSelectInterface.TaggedTextVis.MoveHeader_#.Text"}},
        {G::Screen, "ui_i_movelist", {"QuickMoveListBaseLayer.Elements.headerText.Text", "QuickMovesLeftLayer.Header.Text", "QuickMovesLeftLayer.Cell_#.FocusElement.FocusText0.Text", "QuickMovesLeftLayer.Cell_#.FocusElement.FocusText1.Text",
            "QuickMovesLeftLayer.Cell_#.FocusElement.FocusText2.Text", "QuickMovesLeftLayer.Cell_#.FocusElement.FocusText3.Text", "QuickMovesLeftLayer.Cell_#.FocusElement.FocusText4.Text"}},
        {G::Screen, "ui_i_movelist", {"QuickMovesRightLayer.Header.Text", "QuickMovesRightLayer.Cell_#.FocusElement.FocusText0.Text", "QuickMovesRightLayer.Cell_#.FocusElement.FocusText1.Text",
            "QuickMovesRightLayer.Cell_#.FocusElement.FocusText2.Text", "QuickMovesRightLayer.Cell_#.FocusElement.FocusText3.Text", "QuickMovesRightLayer.Cell_#.FocusElement.FocusText4.Text"}},
        {G::Screen, "ui_i_TestYourLuck", {"modifierList#.modeHeader.Text", "modifierList#.modifier#.modName.text", "modifierList#.modifier#.modDesc.text"}},

        // Multiverse, the rest of an event and a portal.
        {G::Detail, "ui_s_Towers", {"eventDetails.eventHeader.header.Text", "eventDetails.eventLine#.event.Text", "eventDetails.eventLine#.rewardCount.Text",
            "rewardBox.eventHeader.header.Text", "rewardBox.chestReward#.chestText.Text", "rewardBox.chestReward#.scoreText.Text", "rewardBox.chestReward#.scoreTextCenter.Text",
            "bonusBox.eventHeader.header.Text", "bonusBox.eventLine#.event.Text", "bonusBox.eventLine#.nameText.Text", "bonusBox.eventLine#.rewardCount.Text"}},
        {G::Detail, "ui_s_Towers", {"goalVis.goalText.Text", "goalVis.goalPercent.goalPercentText.Text",
            // Y opens the list: each objective and how far it is, then the reward rows (see beyond_count for which part a row shows).
            "goalVis.goal#.goalText.towerGoalText.Text", "goalVis.goal#.icon.goalCompletion.goalCounter.Text", "goalVis.goal#.goalText.towerRewardHeader.Text", "goalVis.goal#.goalText.towerReward.Text",
            "goalVis.goal#.goalText.legendaryReward.event.Text", "goalVis.goal#.goalText.legendaryReward.nameText.Text", "goalVis.goal#.goalText.legendaryReward.rewardCount.Text", "guildBanner.FocusElement.missionText.Text",
            "guildBanner.FocusElement.stageText.Text"}},

        // What the buttons do, after everything else about an item. button_line.cpp has the same list and the rules.
        {G::Detail, "ui_s_LootChestUnlock", {"buttons.navText.Text"}},
        {G::Detail, "ui_i_PracticeOptions", {"aiOptions.navText.text", "practiceOptions.navText.text", "recordOptions.navText.text"}},
        {G::Detail, "ui_s_CAPCustomization", {"BaseScreen.navVis.navText.Text"}},
        {G::Detail, "ui_s_Inventory", {"inventoryPopup.navTextVis.navText.Text"}},
        {G::Detail, "ui_s_GearFilter", {"gearFilterVis.gearFilter.navText.Text"}},
        {G::Detail, "ui_ps_ArenaSelect", {"grid.navButtons.Text"}},
        {G::Detail, "ui_s_Guilds", {"baseScreen.navText.navText.Text"}},
        {G::Detail, "ui_s_Towers", {"navTextAnim.navText.text"}},
        {G::Detail, "ui_s_TowersProgression", {"baseScreen.navVis.navText.Text"}},
        {G::Detail, "ui_s_AIF_SelectOpponent", {"BaseGridSelect.Elements.GridSelectInterface.PromptTextVis.Text"}},
        {G::Detail, "ui_s_AIF_BattleLog", {"BaseGridSelect.TextVis.ScreenTextVis.PromptTextVis.PromptText.Text"}},
        {G::Detail, "ui_o_Leaderboard", {"leaderboard.NavButtonsElement.ButtonText.Text"}},
        {G::Detail, "ui_k_KombatKard", {"BaseElements.NavButtonsElement.ButtonText.Text"}},
        {G::Detail, "ui_s_Options", {"BaseOptionsScreen.Elements.GridSelectInterface.navButtons.buttonText.Text"}},
        {G::Detail, "ui_s_Brightness", {"BaseBrightnessInterface.backing.navButtons.buttonText.Text"}},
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

namespace {
// "movie:Cells.Cell_12" as the lists write it: "movie:Cells.Cell_#".
std::string list_key(const std::string& movie, const std::string& clip) {
    std::string key = movie + ":";
    for (size_t i = 0; i < clip.size(); ++i) {
        const bool digit = clip[i] >= '0' && clip[i] <= '9';
        if (digit && key.back() == '#') continue;
        key += digit ? '#' : clip[i];
    }
    return key;
}
}  // namespace

bool starts_hidden(const std::string& movie, const std::string& clip) {
    static const std::set<std::string> kClips = {
#include "hidden_clips.inc"
    };
    return kClips.count(list_key(movie, clip)) != 0;
}

bool opens_itself(const std::string& movie, const std::string& clip) {
    static const std::set<std::string> kClips = {
#include "own_clips.inc"
    };
    return kClips.count(list_key(movie, clip)) != 0;
}

bool waits_for_parent(const std::string& movie, const std::string& clip) {
    static const std::set<std::string> kParts = {
#include "start_parts.inc"
    };
    return kParts.count(list_key(movie, clip)) != 0;
}

// Boxes of the guild pages: name, tag and so on. Spoken, because the player has to check them, but not logged.
bool is_guild_entry(const std::string& path) { return contains(path, "Guild.grid.Cell_") && contains(path, ".inputField.fieldText"); }

bool is_typed(const std::string& path) {
    if (contains(path, "Guild.grid.Cell_") && contains(path, ".inputField.")) return false;
    for (const char* part : {"chatEntry", "ChatInterfaceElement.", "chatText", "setChatText", "inputText", "inputField", "assword", "mail"})
        if (contains(path, part)) return true;
    return false;
}

bool is_account_name(const std::string& path) {
    for (const char* part : {"amertag", "amerTag", "onlineName", "playerName", "PlayerName", "creatorName", "panel.news"})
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
        {"ui_i_PracticeOptions", "practiceOptions.Title.Text"}, {"ui_i_PracticeOptions", "aiOptions.Title.Text"}, {"ui_i_PracticeOptions", "recordOptions.Title.Text"},
        {"ui_s_AIFighter", "Sections.grid.HeaderTextVis.Text"}, {"ui_s_ChapterSelect", "BaseScreen.elements.title.chapterText.Text"}};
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
        {L"TowardsLeft", L"Right"}, {L"TowardsRight", L"Left"}, {L"AwayLeft", L"Left"}, {L"AwayRight", L"Right"},  // the arrows drawn for them: towards, seen from the left side, is right
        {L"FPS_high", L"high"}, {L"FPS_medium", L"medium"}, {L"FPS_low", L"low"}, {L"FPS_unknown", L"unknown"},  // benchmark pictures (ui_c_buttonLib); logged "Your current benchmark result is [FPS_high]"
        {L"TutStart", L"Start"}, {L"TutR2", L"Right Trigger"}, {L"+", L"plus"}, {L"-", L"minus"}, {L",", L","},
        {L"mousewheel", L"Mouse Wheel"}, {L"MouseLeftLR", L"Left Mouse Button"}, {L"MouseRightLR", L"Right Mouse Button"}};
    if (const auto name = kNames.find(token); name != kNames.end()) return name->second;
    if (token.compare(0, 6, L"Qsmall") == 0 || token.compare(0, 6, L"Qlarge") == 0 || token.compare(0, 7, L"Qadjust") == 0) return {};  // only space
    // The pre-order banner (ui_s_Upsell) draws its buttons small and big: "[UpsS_B] CONTINUE [UpsB_A] PRE-ORDER NOW" (log 2026-12-19).
    if (token.size() > 5 && (token.compare(0, 5, L"UpsS_") == 0 || token.compare(0, 5, L"UpsB_") == 0)) return button_name(token.substr(5));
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
