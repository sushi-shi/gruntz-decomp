#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/MainMenuBuilder.h>

#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/MenuItemState.h>
#include <Gruntz/MenuPage.h>
#include <Gruntz/MenuTree.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/StartUpPrompt.h>

RVA_DYNINIT(0x000a1190, 0x29, s_rcVersion)

static inline void
DisableUnlessCompleted(CMenuItem* item, QuestLevel completedLevel, QuestLevel requiredLevel) {
    if (completedLevel > QUESTLEVEL_LAST || completedLevel < requiredLevel) {
        item->SetState(MENUSTATE_DISABLED);
    }
}

RVA(0x000a11d0, 0x180d)
b32 BuildMainMenu(CMenuTree* menuTree, i32 previousStateId) {
    if (menuTree == NULL) {
        return false;
    }

    CMenuPage* page;
    CMenuItem* item;
    QuestLevel completedLevel;

    page = new CMenuPage;
    if (!page->Configure(menuTree, "MAIN", "MENU_MAINMENU_TITLE", NULL, MENU_PAGE_FLAGS_NONE)) {
        delete page;
        return false;
    }
    item = page->AddItem(
        "SINGLEPLAYER",
        "MENU_MAINMENU_SINGLEPLAYER",
        0,
        "SINGLEPLAYER",
        MENU_ITEM_FLAGS_NONE
    );
    if (g_cdPromptResult) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "MULTIPLAYER",
        "MENU_MAINMENU_MULTIPLAYER",
        0,
        "MULTIPLAYER",
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem(
        "OPTIONZ",
        "MENU_MAINMENU_OPTIONZ",
        IDX(CMD_CONFIG_SETTINGS),
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    item = page->AddItem("MOVIEZ", "MENU_MAINMENU_MOVIEZ", 0, "MOVIEZ", MENU_ITEM_FLAGS_NONE);
    if (g_cdPromptResult) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "HELP",
        "MENU_MAINMENU_HELP",
        IDX(CMD_SHOW_BOOTY_STATE),
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem("QUIT", "MENU_MAINMENU_QUIT", IDX(CMD_QUIT), NULL, MENU_ITEM_FLAGS_NONE);
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "SINGLEPLAYER",
            "MENU_SINGLEPLAYER_TITLE",
            "MAIN",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    page->AddItem(
        "QUICKSTART",
        "MENU_SINGLEPLAYER_QUICKSTART",
        IDX(CMD_CONTINUE_AT_MAX_LEVEL),
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem("QUESTZ", "MENU_SINGLEPLAYER_QUESTZ", 0, "QUESTZ", MENU_ITEM_FLAGS_NONE);
    page->AddItem(
        "BATTLEZ",
        "MENU_SINGLEPLAYER_BATTLEZ",
        IDX(CMD_OPEN_BATTLEZ_SETUP),
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem(
        "LOADGAME",
        "MENU_SINGLEPLAYER_LOADGAME",
        IDX(CMD_LOAD_GAME_DIALOG),
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem(
        "CUSTOMLEVELZ",
        "MENU_SINGLEPLAYER_CUSTOMLEVELZ",
        IDX(CMD_CAPTURE_WORLD),
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem("BACK", "MENU_SINGLEPLAYER_BACK", 0, "MAIN", MENU_ITEM_FLAGS_NONE);
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "MULTIPLAYER",
            "MENU_MULTIPLAYER_TITLE",
            "MAIN",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    item = page->AddItem(
        "HOST",
        "MENU_MULTIPLAYER_HOST",
        IDX(CMD_MULTI_HOST),
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (g_cdPromptResult) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem("JOIN", "MENU_MULTIPLAYER_JOIN", IDX(CMD_MULTI_JOIN), NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem("BACK", "MENU_MULTIPLAYER_BACK", 0, "MAIN", MENU_ITEM_FLAGS_NONE);
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(menuTree, "MOVIEZ", "MENU_MOVIEZ_TITLE", "MAIN", MENU_PAGE_FLAGS_NONE)) {
        delete page;
        return false;
    }
    page->AddItem("LOGO", "MENU_MOVIEZ_LOGO", IDX(CMD_RESTART_LEVEL), NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem("INTRO", "MENU_MOVIEZ_INTRO", IDX(CMD_RESTART_WORLD), NULL, MENU_ITEM_FLAGS_NONE);
    item = page->AddItem(
        "FINAL",
        "MENU_MOVIEZ_FINAL",
        IDX(CMD_RESTART_GAME),
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (!g_gameReg->GetSaveGame()->IsCampaignComplete()) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem("CREDITZ", "MENU_MOVIEZ_CREDITZ", IDX(CMD_SHOW_HELP), NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem("BACK", "MENU_MOVIEZ_BACK", 0, "MAIN", MENU_ITEM_FLAGS_NONE);
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "QUESTZ",
            "MENU_QUESTZ_TITLE",
            "SINGLEPLAYER",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    completedLevel = g_gameReg->GetSaveGame()->GetCompletedLevel();
    page->AddItem("TRAINING", "MENU_QUESTZ_TRAINING", 0, "TRAINING", MENU_ITEM_FLAGS_NONE);
    page->AddItem(
        "AREA1",
        "MENU_QUESTZ_AREA1",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_ROCKY_ROADZ),
        0,
        "AREA1",
        MENU_ITEM_FLAGS_NONE
    );
    item = page->AddItem(
        "AREA2",
        "MENU_QUESTZ_AREA2",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_GRUNTZICLEZ),
        0,
        "AREA2",
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA1_STAGE4);
    item = page->AddItem(
        "AREA3",
        "MENU_QUESTZ_AREA3",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_TROUBLE_IN_THE_TROPICZ),
        0,
        "AREA3",
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA2_STAGE4);
    item = page->AddItem(
        "AREA4",
        "MENU_QUESTZ_AREA4",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_HIGH_ON_SWEETZ),
        0,
        "AREA4",
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA3_STAGE4);
    item = page->AddItem(
        "AREA5",
        "MENU_QUESTZ_AREA5",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_HIGH_ROLLERZ),
        0,
        "AREA5",
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA4_STAGE4);
    item = page->AddItem(
        "AREA6",
        "MENU_QUESTZ_AREA6",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_HONEY_I_SHRUNK_THE_GRUNTZ),
        0,
        "AREA6",
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA5_STAGE4);
    item = page->AddItem(
        "AREA7",
        "MENU_QUESTZ_AREA7",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_MINIATURE_MASTERZ),
        0,
        "AREA7",
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA6_STAGE4);
    item = page->AddItem(
        "AREA8",
        "MENU_QUESTZ_AREA8",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_GRUNTZ_IN_SPACE),
        0,
        "AREA8",
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA7_STAGE4);
    page->AddItem("BACK", "MENU_QUESTZ_BACK", 0, "SINGLEPLAYER", MENU_ITEM_FLAGS_NONE);
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "TRAINING",
            "MENU_AREAS_TRAININGTITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    page->AddItem(
        "STAGE1",
        "MENU_AREAS_STAGE1",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_TRAINING_STAGE1),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_TRAINING_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_TRAINING_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_TRAINING_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem("BACK", "MENU_AREAS_BACK", 0, "QUESTZ", MENU_ITEM_FLAGS_NONE);
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "AREA1",
            "MENU_AREAS_AREA1TITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    page->AddItem(
        "STAGE1",
        "MENU_AREAS_STAGE1",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA1_STAGE1),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA1_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA1_STAGE1);
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA1_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA1_STAGE2);
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA1_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA1_STAGE3);
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "AREA2",
            "MENU_AREAS_AREA2TITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    item = page->AddItem(
        "STAGE1",
        "MENU_AREAS_STAGE1",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA2_STAGE1),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA1_STAGE4);
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA2_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA2_STAGE1);
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA2_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA2_STAGE2);
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA2_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA2_STAGE3);
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "AREA3",
            "MENU_AREAS_AREA3TITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    item = page->AddItem(
        "STAGE1",
        "MENU_AREAS_STAGE1",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA3_STAGE1),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA2_STAGE4);
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA3_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA3_STAGE1);
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA3_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA3_STAGE2);
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA3_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA3_STAGE3);
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "AREA4",
            "MENU_AREAS_AREA4TITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    item = page->AddItem(
        "STAGE1",
        "MENU_AREAS_STAGE1",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA4_STAGE1),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA3_STAGE4);
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA4_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA4_STAGE1);
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA4_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA4_STAGE2);
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA4_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA4_STAGE3);
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "AREA5",
            "MENU_AREAS_AREA5TITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    item = page->AddItem(
        "STAGE1",
        "MENU_AREAS_STAGE1",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA5_STAGE1),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA4_STAGE4);
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA5_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA5_STAGE1);
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA5_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA5_STAGE2);
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA5_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA5_STAGE3);
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "AREA6",
            "MENU_AREAS_AREA6TITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    item = page->AddItem(
        "STAGE1",
        "MENU_AREAS_STAGE1",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA6_STAGE1),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA5_STAGE4);
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA6_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA6_STAGE1);
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA6_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA6_STAGE2);
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA6_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA6_STAGE3);
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "AREA7",
            "MENU_AREAS_AREA7TITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    item = page->AddItem(
        "STAGE1",
        "MENU_AREAS_STAGE1",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA7_STAGE1),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA6_STAGE4);
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA7_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA7_STAGE1);
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA7_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA7_STAGE2);
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA7_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA7_STAGE3);
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (!menuTree->AddPage(page)) {
        return false;
    }

    page = new CMenuPage;
    if (!page->Configure(
            menuTree,
            "AREA8",
            "MENU_AREAS_AREA8TITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )) {
        delete page;
        return false;
    }
    item = page->AddItem(
        "STAGE1",
        "MENU_AREAS_STAGE1",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA8_STAGE1),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA7_STAGE4);
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA8_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA8_STAGE1);
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA8_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA8_STAGE2);
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA8_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    DisableUnlessCompleted(item, completedLevel, QUESTLEVEL_AREA8_STAGE3);
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    return menuTree->AddPage(page) != false;
}
