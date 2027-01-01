#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/MainMenuBuilder.h>

#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HelpState.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/MenuItemState.h>
#include <Gruntz/MenuPage.h>
#include <Gruntz/MenuTree.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/StartUpPrompt.h>

RVA_DYNINIT(0x000a1190, 0x29, g_menuTextRect)
DATA(0x00245d88)
CRect g_menuTextRect(5, 453, 635, 478);

RVA(0x000a11d0, 0x180d)
i32 BuildMainMenuTree(CMenuTree* menuTree, i32) {
    if (menuTree == NULL) {
        return 0;
    }

    CMenuPage* page;
    CMenuItem* item;
    QuestLevel questProgress;

    page = new CMenuPage;
    if (page->Configure(menuTree, "MAIN", "MENU_MAINMENU_TITLE", NULL, MENU_PAGE_FLAGS_NONE) == 0) {
        delete page;
        return 0;
    }
    item = page->AddItem(
        "SINGLEPLAYER",
        "MENU_MAINMENU_SINGLEPLAYER",
        0,
        "SINGLEPLAYER",
        MENU_ITEM_FLAGS_NONE
    );
    if (g_cdPromptResult != false) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "MULTIPLAYER",
        "MENU_MAINMENU_MULTIPLAYER",
        0,
        "MULTIPLAYER",
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem("OPTIONZ", "MENU_MAINMENU_OPTIONZ", 0x80e2, NULL, MENU_ITEM_FLAGS_NONE);
    item = page->AddItem("MOVIEZ", "MENU_MAINMENU_MOVIEZ", 0, "MOVIEZ", MENU_ITEM_FLAGS_NONE);
    if (g_cdPromptResult != false) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem("HELP", "MENU_MAINMENU_HELP", 0x8035, NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem("QUIT", "MENU_MAINMENU_QUIT", 0x8008, NULL, MENU_ITEM_FLAGS_NONE);
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(
            menuTree,
            "SINGLEPLAYER",
            "MENU_SINGLEPLAYER_TITLE",
            "MAIN",
            MENU_PAGE_FLAGS_NONE
        )
        == 0) {
        delete page;
        return 0;
    }
    page->AddItem("QUICKSTART", "MENU_SINGLEPLAYER_QUICKSTART", 0x8174, NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem("QUESTZ", "MENU_SINGLEPLAYER_QUESTZ", 0, "QUESTZ", MENU_ITEM_FLAGS_NONE);
    page->AddItem("BATTLEZ", "MENU_SINGLEPLAYER_BATTLEZ", 0x80e1, NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem("LOADGAME", "MENU_SINGLEPLAYER_LOADGAME", 0x80ce, NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem(
        "CUSTOMLEVELZ",
        "MENU_SINGLEPLAYER_CUSTOMLEVELZ",
        0x8042,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    page->AddItem("BACK", "MENU_SINGLEPLAYER_BACK", 0, "MAIN", MENU_ITEM_FLAGS_NONE);
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(
            menuTree,
            "MULTIPLAYER",
            "MENU_MULTIPLAYER_TITLE",
            "MAIN",
            MENU_PAGE_FLAGS_NONE
        )
        == 0) {
        delete page;
        return 0;
    }
    item = page->AddItem("HOST", "MENU_MULTIPLAYER_HOST", 0x80d3, NULL, MENU_ITEM_FLAGS_NONE);
    if (g_cdPromptResult != false) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem("JOIN", "MENU_MULTIPLAYER_JOIN", 0x80d2, NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem("BACK", "MENU_MULTIPLAYER_BACK", 0, "MAIN", MENU_ITEM_FLAGS_NONE);
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(menuTree, "MOVIEZ", "MENU_MOVIEZ_TITLE", "MAIN", MENU_PAGE_FLAGS_NONE)
        == 0) {
        delete page;
        return 0;
    }
    page->AddItem("LOGO", "MENU_MOVIEZ_LOGO", 0x8170, NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem("INTRO", "MENU_MOVIEZ_INTRO", 0x8171, NULL, MENU_ITEM_FLAGS_NONE);
    item = page->AddItem("FINAL", "MENU_MOVIEZ_FINAL", 0x8173, NULL, MENU_ITEM_FLAGS_NONE);
    if (g_gameReg->GetSaveGame()->IsCampaignComplete() == 0) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem("CREDITZ", "MENU_MOVIEZ_CREDITZ", 0x8021, NULL, MENU_ITEM_FLAGS_NONE);
    page->AddItem("BACK", "MENU_MOVIEZ_BACK", 0, "MAIN", MENU_ITEM_FLAGS_NONE);
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(
            menuTree,
            "QUESTZ",
            "MENU_QUESTZ_TITLE",
            "SINGLEPLAYER",
            MENU_PAGE_FLAGS_NONE
        )
        == 0) {
        delete page;
        return 0;
    }
    questProgress = g_gameReg->GetSaveGame()->GetCompletedLevel();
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
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA1_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "AREA3",
        "MENU_QUESTZ_AREA3",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_TROUBLE_IN_THE_TROPICZ),
        0,
        "AREA3",
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA2_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "AREA4",
        "MENU_QUESTZ_AREA4",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_HIGH_ON_SWEETZ),
        0,
        "AREA4",
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA3_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "AREA5",
        "MENU_QUESTZ_AREA5",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_HIGH_ROLLERZ),
        0,
        "AREA5",
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA4_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "AREA6",
        "MENU_QUESTZ_AREA6",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_HONEY_I_SHRUNK_THE_GRUNTZ),
        0,
        "AREA6",
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA5_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "AREA7",
        "MENU_QUESTZ_AREA7",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_MINIATURE_MASTERZ),
        0,
        "AREA7",
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA6_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "AREA8",
        "MENU_QUESTZ_AREA8",
        IDX(CMD_SET_QUEST_AREA),
        IDX(AREA_GRUNTZ_IN_SPACE),
        0,
        "AREA8",
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA7_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem("BACK", "MENU_QUESTZ_BACK", 0, "SINGLEPLAYER", MENU_ITEM_FLAGS_NONE);
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(
            menuTree,
            "TRAINING",
            "MENU_AREAS_TRAININGTITLE",
            "QUESTZ",
            MENU_PAGE_FLAGS_NONE
        )
        == 0) {
        delete page;
        return 0;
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
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(menuTree, "AREA1", "MENU_AREAS_AREA1TITLE", "QUESTZ", MENU_PAGE_FLAGS_NONE)
        == 0) {
        delete page;
        return 0;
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
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA1_STAGE1_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA1_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA1_STAGE2_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA1_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA1_STAGE3_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(menuTree, "AREA2", "MENU_AREAS_AREA2TITLE", "QUESTZ", MENU_PAGE_FLAGS_NONE)
        == 0) {
        delete page;
        return 0;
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
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA1_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA2_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA2_STAGE1_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA2_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA2_STAGE2_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA2_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA2_STAGE3_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(menuTree, "AREA3", "MENU_AREAS_AREA3TITLE", "QUESTZ", MENU_PAGE_FLAGS_NONE)
        == 0) {
        delete page;
        return 0;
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
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA2_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA3_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA3_STAGE1_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA3_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA3_STAGE2_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA3_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA3_STAGE3_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(menuTree, "AREA4", "MENU_AREAS_AREA4TITLE", "QUESTZ", MENU_PAGE_FLAGS_NONE)
        == 0) {
        delete page;
        return 0;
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
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA3_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA4_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA4_STAGE1_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA4_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA4_STAGE2_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA4_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA4_STAGE3_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(menuTree, "AREA5", "MENU_AREAS_AREA5TITLE", "QUESTZ", MENU_PAGE_FLAGS_NONE)
        == 0) {
        delete page;
        return 0;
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
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA4_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA5_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA5_STAGE1_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA5_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA5_STAGE2_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA5_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA5_STAGE3_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(menuTree, "AREA6", "MENU_AREAS_AREA6TITLE", "QUESTZ", MENU_PAGE_FLAGS_NONE)
        == 0) {
        delete page;
        return 0;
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
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA5_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA6_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA6_STAGE1_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA6_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA6_STAGE2_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA6_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA6_STAGE3_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(menuTree, "AREA7", "MENU_AREAS_AREA7TITLE", "QUESTZ", MENU_PAGE_FLAGS_NONE)
        == 0) {
        delete page;
        return 0;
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
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA6_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA7_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA7_STAGE1_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA7_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA7_STAGE2_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA7_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA7_STAGE3_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    if (menuTree->AddPage(page) == 0) {
        return 0;
    }

    page = new CMenuPage;
    if (page->Configure(menuTree, "AREA8", "MENU_AREAS_AREA8TITLE", "QUESTZ", MENU_PAGE_FLAGS_NONE)
        == 0) {
        delete page;
        return 0;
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
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA7_STAGE4_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE2",
        "MENU_AREAS_STAGE2",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA8_STAGE2),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA8_STAGE1_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE3",
        "MENU_AREAS_STAGE3",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA8_STAGE3),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA8_STAGE2_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    item = page->AddItem(
        "STAGE4",
        "MENU_AREAS_STAGE4",
        IDX(CMD_LOAD_WORLD),
        IDX(QUESTLEVEL_AREA8_STAGE4),
        0,
        NULL,
        MENU_ITEM_FLAGS_NONE
    );
    if (questProgress > QUESTLEVEL_LAST || questProgress < QUESTLEVEL_AREA8_STAGE3_END) {
        item->SetState(MENUSTATE_DISABLED);
    }
    page->AddItem(
        "BACK",
        "MENU_AREAS_BACK",
        IDX(CMD_SET_QUEST_AREA),
        0,
        0,
        "QUESTZ",
        MENU_ITEM_FLAGS_NONE
    );
    return menuTree->AddPage(page) != 0;
}
