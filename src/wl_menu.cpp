////////////////////////////////////////////////////////////////////
//
// WL_MENU.C
// by John Romero (C) 1992 Id Software, Inc.
//
////////////////////////////////////////////////////////////////////

#include <sys/stat.h>
#include <sys/types.h>
#ifdef _WIN32
    #include <io.h>
    #include <direct.h>
#else
    #include <unistd.h>
#endif

#include "wl_def.h"
#include "cpp_pad.h"
#pragma hdrstop

extern int lastgamemusicoffset;
extern int numEpisodesMissing;

//
// PRIVATE PROTOTYPES
//
int CP_ReadThis (int);

#ifdef SPEAR
#define STARTITEM       newgame

#else
#ifdef GOODTIMES
#define STARTITEM       newgame

#else
#define STARTITEM       readthis
#endif
#endif

// ENDSTRx constants are defined in foreign.h
char endStrings[9][80] = {
    ENDSTR1,
    ENDSTR2,
    ENDSTR3,
    ENDSTR4,
    ENDSTR5,
    ENDSTR6,
    ENDSTR7,
    ENDSTR8,
    ENDSTR9
};

static int CP_EndGameRow (int);

CP_itemtype MainMenu[] = {
#ifdef JAPAN
    {1, "", CP_NewGame},
    {1, "", CP_Sound},
    {1, "", CP_Control},
    {1, "", CP_LoadGame},
    {0, "", CP_SaveGame},
    {1, "", CP_ChangeView},
    {2, "", CP_ReadThis},
    {1, "", CP_ViewScores},
    {1, "", 0},
    {1, "", 0}
#else

    {1, STR_BD, 0},
    {1, "Hints", CP_Hints},
    {1, "Map", CP_MapMenu},
    {1, STR_NG, CP_NewGame},
    {1, "End Game", CP_EndGameRow},
    {1, "New Game", CP_NewGame},       // only in a game (outside one, the New Game row above does it)
    {1, "Load Game", CP_LoadGame},
    {1, STR_SD, CP_Sound},
    {1, STR_CL, CP_Control},
    {1, "More Options", CP_WallPress},
    {1, STR_VS, CP_ViewScores},
    {1, "Check for Updates", CP_Update},

#ifndef GOODTIMES
#ifndef SPEAR

#ifdef SPANISH
    {2, "Ve esto!", CP_ReadThis},
#else
    {2, "Read This!", CP_ReadThis},
#endif

#endif
#endif

    {1, STR_QT, 0}
#endif
};

CP_itemtype SndMenu[] = {
#ifdef JAPAN
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {0, "", 0},
    {0, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {0, "", 0},
    {0, "", 0},
    {1, "", 0},
    {1, "", 0},
#else
    // simplified: Sound Effects Off/On (rows 0-1), Music Off/On (rows 4-5)
    {1, "Off", 0},
    {1, "On", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {1, "Off", 0},
    {1, "On", 0},
    // Wallpressing Sound Off/On (rows 10-11)
    {0, "", 0},
    {0, "", 0},
    {1, "Off", 0},
    {1, "On", 0}
#endif
};

#ifdef JAPAN
enum { CTL_MOUSEENABLE, CTL_JOYENABLE, CTL_JOY2BUTTONUNKNOWN, CTL_GAMEPADUNKONWN, CTL_MOUSESENS, CTL_CUSTOMIZE };
#else
enum { CTL_MOUSEENABLE, CTL_MOUSESENS, CTL_JOYENABLE, CTL_CUSTOMIZE };
#endif

CP_itemtype CtlMenu[] = {
#ifdef JAPAN
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", MouseSensitivity},
    {1, "", CustomControls}
#else
    {0, STR_MOUSEEN, 0},
    {0, STR_SENS, MouseSensitivity},
    {0, STR_JOYEN, 0},
    {1, STR_CUSTOM, CustomControls}
#endif
};

#ifndef SPEAR
CP_itemtype NewEmenu[] = {
#ifdef JAPAN
#ifdef JAPDEMO
    {1, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
    {0, "", 0},
#else
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0}
#endif
#else
#ifdef SPANISH
    {1, "Episodio 1\n" "Fuga desde Wolfenstein", 0},
    {0, "", 0},
    {3, "Episodio 2\n" "Operacion Eisenfaust", 0},
    {0, "", 0},
    {3, "Episodio 3\n" "Muere, Fuhrer, Muere!", 0},
    {0, "", 0},
    {3, "Episodio 4\n" "Un Negro Secreto", 0},
    {0, "", 0},
    {3, "Episodio 5\n" "Huellas del Loco", 0},
    {0, "", 0},
    {3, "Episodio 6\n" "Confrontacion", 0}
#else
    {1, "Episode 1\n" "Escape from Wolfenstein", 0},
    {0, "", 0},
    {3, "Episode 2\n" "Operation: Eisenfaust", 0},
    {0, "", 0},
    {3, "Episode 3\n" "Die, Fuhrer, Die!", 0},
    {0, "", 0},
    {3, "Episode 4\n" "A Dark Secret", 0},
    {0, "", 0},
    {3, "Episode 5\n" "Trail of the Madman", 0},
    {0, "", 0},
    {3, "Episode 6\n" "Confrontation", 0}
#endif
#endif
};
#endif


CP_itemtype NewMenu[] = {
#ifdef JAPAN
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0}
#else
    {1, STR_DADDY, 0},
    {1, STR_HURTME, 0},
    {1, STR_BRINGEM, 0},
    {1, STR_DEATH, 0}
#endif
};

CP_itemtype LSMenu[] = {
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0}
};

CP_itemtype CusMenu[] = {
    {1, "", 0},
    {0, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0}
};

// WallPressing menu: Automatic Off/On (rows 0-1), Sound Off/On (rows 4-5)
CP_itemtype WallMenu[] = {
    {1, "LED Options", 0},
    {1, "Touch Screen Dimming", 0},
    {1, "Change View", 0},
    {1, "Check Updates on Boot", 0},
    {1, "Performance", 0},
    {1, "Stereo 3D", 0}
};

int mainGapIdx = 999, mainGapPx = 0;       // main menu in a game: a gap between "this game" rows and the rest
int rowPadNow = 0, rowFontNow = 0;          // list screens with big, padded rows: extra space per row, and the font
#define SPLIT_GAP 22                        // the Map menu's Face switch sits in its own box under the three maps
static CP_iteminfo *splitList = NULL;       // the list whose 4th row is set apart like that
static int RowGap (CP_iteminfo *it, int i)
{
    return (it == splitList && i >= 3 ? SPLIT_GAP : 0) + ((it == &MainItems && i >= mainGapIdx) ? mainGapPx : 0) + i * rowPadNow;
}
int MainMenuFirst = 3;     // first menu row shown: 0 = "Back to Game" is visible (game running), 3 = the three game rows are hidden
static CP_itemtype MainShown[16];    // the rows that are shown right now (a copy of MainMenu without the hidden rows)
static int mainMap[16];              // shown row -> row of MainMenu (the numbering of enum menuitems)
// in a game the main menu has no High Scores and no Check for Updates; outside a game it has no Back to Game, Hints and Map
static void BuildMainList (void)
{
    int n = 0;
    for (int i = 0; i < (int) lengthof (MainMenu) && n < 16; i++)
    {
        const bool shown = ingame ? (i != viewscores && i != updatemenu) : (i >= 3 && i != endgamemenu && i != newingame);
        if (!shown)
            continue;
        MainShown[n] = MainMenu[i];
        mainMap[n] = i;
        n++;
    }
    MainItems.amount = n;
}

// the check at app start can finish while the main menu is already up: then change that row to "Update Available"
static void MainUpdateRoutine (int w)
{
    if (!updateAvailable)
        return;
    for (int i = 0; i < MainItems.amount; i++)
    {
        if (MainShown[i].routine != CP_Update || !strcmp (MainShown[i].string, "Update Available"))
            continue;
        strcpy (MainShown[i].string, "Update Available");
        strcpy (MainMenu[updatemenu].string, "Update Available");
        PrintX = MainItems.x + MainItems.indent;
        PrintY = MainItems.y + i * 13 + RowGap (&MainItems, i);
        VWB_Bar (PrintX, PrintY, 150, 13, BKGDCOLOR);
        SetTextColor (MainShown + i, i == w);
        US_Print (MainShown[i].string);
        VW_UpdateScreen ();
    }
}
int lsmY = 55;              // top row of the Load/Save list
static unsigned int menuEnterTime = 0;   // when the control panel was last opened

// The Control screen is the layout reference: its red box sits a fixed gap below its title picture.
static int TitleGap (void)
{
    return (CTL_Y - 5) - pictable[C_CONTROLPIC - STARTPICS].height;
}

// Top edge of a red box that sits under the given title picture (drawn at y = 0)
static int BoxTopUnder (int pic)
{
    return pictable[pic - STARTPICS].height + TitleGap ();
}

// x that centres a picture on the screen
static int PicCenterX (int pic)
{
    return CENTERX - pictable[pic - STARTPICS].width / 2;
}

// CP_iteminfo struct format: short x, y, amount, curpos, indent;
CP_iteminfo MainItems = { MENU_X, MENU_Y, lengthof(MainMenu), STARTITEM, 24 },
            SndItems  = { SM_X, SM_Y1, lengthof(SndMenu), 0, 52 },
            WallItems = { SM_X, SM_Y1, lengthof(WallMenu), 0, 52 },
            LSItems   = { LSM_X, LSM_Y, LS_SLOTS, 0, 24 },
            CtlItems  = { CTL_X, CTL_Y, lengthof(CtlMenu), -1, 56 },
            CusItems  = { 8, CST_Y + 13 * 2, lengthof(CusMenu), -1, 0},
#ifndef SPEAR
            NewEitems = { NE_X, NE_Y, lengthof(NewEmenu), 0, 80 },
#endif
            NewItems  = { NM_X + 7, NM_Y, lengthof(NewMenu), 2, 30 };

int color_hlite[] = {
    DEACTIVE,
    HIGHLIGHT,
    READHCOLOR,
    0x67,
    DEACTIVE
};

int color_norml[] = {
    DEACTIVE,
    TEXTCOLOR,
    READCOLOR,
    0x6b,
    DEACTIVE
};

int EpisodeSelect[6] = { 1 };


static int SaveGamesAvail[LS_MAX];
static int StartGame;
static int SoundStatus = 1;
static int pickquick;
static char SaveGameNames[LS_MAX][32];
// the list shows the newest save first: lsOrder[position] is the slot (file) shown there; lsScroll is the top row
static int lsOrder[LS_MAX], lsScroll = 0;
static void LSSort (void);
static void LSRedrawRows (int lit);
static void DrawLSArrows (void);
static char SlotChar (int slot) { return (char) (slot < 10 ? '0' + slot : 'A' + slot - 10); }  // SAVEGAM0 ... 9, A, B
static void ClearLSEntry (int w);
static uint32_t SaveGameWhen[LS_MAX];           // when it was saved (0 = not known: saved by an older version)
static int SaveGameEp[LS_MAX], SaveGameMap[LS_MAX]; // episode and floor, -1 = not known
static char activeGameName[32] = "";       // name of the save slot the running game came from / was saved to
static char SaveName[13] = "savegam?.";


////////////////////////////////////////////////////////////////////
//
// INPUT MANAGER SCANCODE TABLES
//
////////////////////////////////////////////////////////////////////

#if 0
static const char *ScanNames[] =      // Scan code names with single chars
{
    "?", "?", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "+", "?", "?",
    "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "|", "?", "A", "S",
    "D", "F", "G", "H", "J", "K", "L", ";", "\"", "?", "?", "?", "Z", "X", "C", "V",
    "B", "N", "M", ",", ".", "/", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?",
    "?", "?", "?", "?", "?", "?", "?", "?", "\xf", "?", "-", "\x15", "5", "\x11", "+", "?",
    "\x13", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?",
    "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?",
    "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?"
};                              // DEBUG - consolidate these
static ScanCode ExtScanCodes[] =        // Scan codes with >1 char names
{
    1, 0xe, 0xf, 0x1d, 0x2a, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e,
    0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x57, 0x59, 0x46, 0x1c, 0x36,
    0x37, 0x38, 0x47, 0x49, 0x4f, 0x51, 0x52, 0x53, 0x45, 0x48,
    0x50, 0x4b, 0x4d, 0x00
};
static const char *ExtScanNames[] =   // Names corresponding to ExtScanCodes
{
    "Esc", "BkSp", "Tab", "Ctrl", "LShft", "Space", "CapsLk", "F1", "F2", "F3", "F4",
    "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "ScrlLk", "Enter", "RShft",
    "PrtSc", "Alt", "Home", "PgUp", "End", "PgDn", "Ins", "Del", "NumLk", "Up",
    "Down", "Left", "Right", ""
};

/*#pragma warning 737 9
static byte
                                        *ScanNames[] =          // Scan code names with single chars
                                        {
        "?","?","1","2","3","4","5","6","7","8","9","0","-","+","?","?",
        "Q","W","E","R","T","Y","U","I","O","P","[","]","|","?","A","S",
        "D","F","G","H","J","K","L",";","\"","?","?","?","Z","X","C","V",
        "B","N","M",",",".","/","?","?","?","?","?","?","?","?","?","?",
        "?","?","?","?","?","?","?","?","\xf","?","-","\x15","5","\x11","+","?",
        "\x13","?","?","?","?","?","?","?","?","?","?","?","?","?","?","?",
        "?","?","?","?","?","?","?","?","?","?","?","?","?","?","?","?",
        "?","?","?","?","?","?","?","?","?","?","?","?","?","?","?","?"
                                        };      // DEBUG - consolidate these
static byte ExtScanCodes[] =    // Scan codes with >1 char names
                                        {
        1,0xe,0xf,0x1d,0x2a,0x39,0x3a,0x3b,0x3c,0x3d,0x3e,
        0x3f,0x40,0x41,0x42,0x43,0x44,0x57,0x59,0x46,0x1c,0x36,
        0x37,0x38,0x47,0x49,0x4f,0x51,0x52,0x53,0x45,0x48,
        0x50,0x4b,0x4d,0x00
                                        };
static byte *ExtScanNames[] =   // Names corresponding to ExtScanCodes
                                        {
        "Esc","BkSp","Tab","Ctrl","LShft","Space","CapsLk","F1","F2","F3","F4",
        "F5","F6","F7","F8","F9","F10","F11","F12","ScrlLk","Enter","RShft",
        "PrtSc","Alt","Home","PgUp","End","PgDn","Ins","Del","NumLk","Up",
        "Down","Left","Right",""
                                        };*/

#else
static const char* const ScanNames[SDLK_LAST] =
    {
        "?","?","?","?","?","?","?","?",                                //   0
        "BkSp","Tab","?","?","?","Return","?","?",                      //   8
        "?","?","?","Pause","?","?","?","?",                            //  16
        "?","?","?","Esc","?","?","?","?",                              //  24
        "Space","!","\"","#","$","?","&","'",                           //  32
        "(",")","*","+",",","-",".","/",                                //  40
        "0","1","2","3","4","5","6","7",                                //  48
        "8","9",":",";","<","=",">","?",                                //  56
        "@","A","B","C","D","E","F","G",                                //  64
        "H","I","J","K","L","M","N","O",                                //  72
        "P","Q","R","S","T","U","V","W",                                //  80
        "X","Y","Z","[","\\","]","^","_",                               //  88
        "`","a","b","c","d","e","f","h",                                //  96
        "h","i","j","k","l","m","n","o",                                // 104
        "p","q","r","s","t","u","v","w",                                // 112
        "x","y","z","{","|","}","~","?",                                // 120
        "?","?","?","?","?","?","?","?",                                // 128
        "?","?","?","?","?","?","?","?",                                // 136
        "?","?","?","?","?","?","?","?",                                // 144
        "?","?","?","?","?","?","?","?",                                // 152
        "?","?","?","?","?","?","?","?",                                // 160
        "?","?","?","?","?","?","?","?",                                // 168
        "?","?","?","?","?","?","?","?",                                // 176
        "?","?","?","?","?","?","?","?",                                // 184
        "?","?","?","?","?","?","?","?",                                // 192
        "?","?","?","?","?","?","?","?",                                // 200
        "?","?","?","?","?","?","?","?",                                // 208
        "?","?","?","?","?","?","?","?",                                // 216
        "?","?","?","?","?","?","?","?",                                // 224
        "?","?","?","?","?","?","?","?",                                // 232
        "?","?","?","?","?","?","?","?",                                // 240
        "?","?","?","?","?","?","?","?",                                // 248
        "?","?","?","?","?","?","?","?",                                // 256
        "?","?","?","?","?","?","?","Enter",                            // 264
        "?","Up","Down","Right","Left","Ins","Home","End",              // 272
        "PgUp","PgDn","F1","F2","F3","F4","F5","F6",                    // 280
        "F7","F8","F9","F10","F11","F12","?","?",                       // 288
        "?","?","?","?","NumLk","CapsLk","ScrlLk","RShft",              // 296
        "Shift","RCtrl","Ctrl","RAlt","Alt","?","?","?",                // 304
        "?","?","?","?","PrtSc","?","?","?",                            // 312
        "?","?"                                                         // 320
    };

#endif

////////////////////////////////////////////////////////////////////
//
// Wolfenstein Control Panel!  Ta Da!
//
////////////////////////////////////////////////////////////////////
void
US_ControlPanel (ScanCode scancode)
{
    int which;

    menuEnterTime = SDL_GetTicks ();

#ifdef _arch_dreamcast
    DC_StatusClearLCD();
#endif

    if (ingame)
    {
        if (CP_CheckQuick (scancode))
            return;
        lastgamemusicoffset = StartCPMusic (MENUSONG);
    }
    else
        StartCPMusic (MENUSONG);
    SetupControlPanel ();
    menuStereo = true;              // menus use the 3D slider (layers pop out / push in)

    // "Back to Game" is the first row while a game is running; otherwise that row is hidden
    MainMenuFirst = ingame ? 0 : 3;
    BuildMainList ();
    MainItems.curpos = 0;

    //
    // F-KEYS FROM WITHIN GAME
    //
    switch (scancode)
    {
        case sc_F1:
#ifdef SPEAR
            BossKey ();
#else
#ifdef GOODTIMES
            BossKey ();
#else
            HelpScreens ();
#endif
#endif
            goto finishup;

        case sc_F2:
            CP_SaveGame (0);
            goto finishup;

        case sc_F3:
            CP_LoadGame (0);
            goto finishup;

        case sc_F4:
            CP_Sound (0);
            goto finishup;

        case sc_F5:
            CP_ChangeView (0);
            goto finishup;

        case sc_F6:
            CP_Control (0);
            goto finishup;

        finishup:
            CleanupControlPanel ();
#ifdef SPEAR
            UnCacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
#endif
            return;
    }

#ifdef SPEAR
    CacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
#endif

    DrawMainMenu ();
    MenuFadeIn ();
    StartGame = 0;

    //
    // MAIN MENU LOOP
    //
    do
    {
        fontnumber = 0;                     // the main list is always the small font
        which = HandleMenu (&MainItems, MainShown, MainUpdateRoutine);
        if (which >= 0)
            which = mainMap[which];         // back to the full-list numbering

#ifdef SPEAR
#ifndef SPEARDEMO
        IN_ProcessEvents();

        //
        // EASTER EGG FOR SPEAR OF DESTINY!
        //
        if (Keyboard[sc_I] && Keyboard[sc_D])
        {
            VW_FadeOut ();
            StartCPMusic (XJAZNAZI_MUS);
            UnCacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
            UnCacheLump (BACKDROP_LUMP_START, BACKDROP_LUMP_END);
            ClearMemory ();


            CA_CacheGrChunk (IDGUYS1PIC);
            VWB_DrawPic (0, 0, IDGUYS1PIC);
            UNCACHEGRCHUNK (IDGUYS1PIC);

            CA_CacheGrChunk (IDGUYS2PIC);
            VWB_DrawPic (0, 80, IDGUYS2PIC);
            UNCACHEGRCHUNK (IDGUYS2PIC);

            VW_UpdateScreen ();

            SDL_Color pal[256];
            CA_CacheGrChunk (IDGUYSPALETTE);
            VL_ConvertPalette(grsegs[IDGUYSPALETTE], pal, 256);
            VL_FadeIn (0, 255, pal, 30);
            UNCACHEGRCHUNK (IDGUYSPALETTE);

            while (Keyboard[sc_I] || Keyboard[sc_D])
                IN_WaitAndProcessEvents();
            IN_ClearKeysDown ();
            IN_Ack ();

            VW_FadeOut ();

            CacheLump (BACKDROP_LUMP_START, BACKDROP_LUMP_END);
            CacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
            DrawMainMenu ();
            StartCPMusic (MENUSONG);
            MenuFadeIn ();
        }
#endif
#endif

        switch (which)
        {
            case viewscores:
                DrawMainMenu();
                MenuFadeIn ();
                break;

            case backtodemo:
                StartGame = 1;
                if (!ingame)
                    StartCPMusic (INTROSONG);
                VL_FadeOut (0, 255, 0, 0, 0, 10);
                break;

            case -1:
                if (ingame)         // B during a game: straight back to the game, no quit question
                {
                    StartGame = 1;
                    VL_FadeOut (0, 255, 0, 0, 0, 10);
                }
                else
                    CP_Quit (0);
                break;

            case quit:
                CP_Quit (0);
                break;

            default:
                if (!StartGame)
                {
                    DrawMainMenu ();
                    MenuFadeIn ();
                }
        }

        //
        // "EXIT OPTIONS" OR "NEW GAME" EXITS
        //
    }
    while (!StartGame);

    //
    // DEALLOCATE EVERYTHING
    //
    CleanupControlPanel ();

    //
    // CHANGE MAINMENU ITEM
    //
    if (startgame || loadedgame)
        EnableEndGameMenuItem();

    // RETURN/START GAME EXECUTION

#ifdef SPEAR
    UnCacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
#endif
}

void EnableEndGameMenuItem()
{
    // (End Game is always the last yellow row of a running game)
}

////////////////////////
//
// DRAW MAIN MENU SCREEN
//
void
DrawMainMenu (void)
{
#ifdef JAPAN
    CA_CacheScreen (S_OPTIONSPIC);
#else
    ClearMScreen ();

    int boxTop = BoxTopUnder (C_OPTIONSPIC);
    // in a game: the game's name (yellow), then a box with this game's rows (Back to Game, Hints, Map, Save Game, End Game), a gap, then the box with the rest
    const int NAMEH = 28, GAP = 10, GAMEROWS = 5;
    const int extra = ingame ? NAMEH : 0;
    strcpy (MainMenu[updatemenu].string, updateAvailable ? "Update Available" : "Check for Updates");
    BuildMainList ();                                       // (also sets how many rows there are)
    int totalH = 13 * MainItems.amount + 6 + extra;
    if (ingame)
        totalH += GAP - 6;                                  // the extra gap and the second box's own border
    if (boxTop + totalH > (int) screenHeight - 14)          // keep everything on the screen
        boxTop = (int) screenHeight - 14 - totalH;
    if (ingame)                                             // in a game: no title picture, the boxes sit in the middle of the touch screen
    {
        boxTop = (226 - totalH) / 2;
        if (boxTop < 2)
            boxTop = 2;
    }
    MainItems.y = boxTop + 3 + extra;
    mainGapIdx = ingame ? GAMEROWS : 999;
    mainGapPx = ingame ? GAP : 0;
    DrawMenuPrompts ((MENU_X) - 8, boxTop, MENU_W, totalH);
    if (!ingame)
    {
        DrawStripes (10);
        VWB_DrawPic (PicCenterX (C_OPTIONSPIC), 0, C_OPTIONSPIC);
    }

#ifdef SPANISH
    DrawWindow (MENU_X - 8, boxTop, MENU_W + 8, MENU_H, BKGDCOLOR);
#else
    if (ingame)
    {
        DrawWindow (MENU_X - 8, boxTop + extra, MENU_W, GAMEROWS * 13 + 6, BKGDCOLOR);
        DrawWindow (MENU_X - 8, MainItems.y + GAMEROWS * 13 + GAP - 3, MENU_W, (MainItems.amount - GAMEROWS) * 13 + 6, BKGDCOLOR);
    }
    else
        DrawWindow (MENU_X - 8, boxTop, MENU_W, 13 * MainItems.amount + 6, BKGDCOLOR);
#endif
#endif

    //
    // CHANGE "GAME" AND "DEMO"
    //
    // in a running game the row next to "Back to Game" is "Save Game" (New Game moves into the Game menu)
    strcpy (MainMenu[newgame].string, ingame ? STR_SG : STR_NG);
    MainMenu[newgame].routine = ingame ? CP_SaveGame : CP_NewGame;
    if (ingame)
    {
#ifndef JAPAN

#ifdef SPANISH
        strcpy (&MainMenu[backtodemo].string, STR_GAME);
#else
        strcpy (&MainMenu[backtodemo].string[8], STR_GAME);
#endif

#else
        CA_CacheGrChunk (C_MRETGAMEPIC);
        VWB_DrawPic (12 * 8, 20 * 8, C_MRETGAMEPIC);
        UNCACHEGRCHUNK (C_MRETGAMEPIC);
        CA_CacheGrChunk (C_MENDGAMEPIC);
        VWB_DrawPic (12 * 8, 18 * 8, C_MENDGAMEPIC);
        UNCACHEGRCHUNK (C_MENDGAMEPIC);
#endif
        MainMenu[backtodemo].active = 1;
    }
    else
    {
#ifndef JAPAN
#ifdef SPANISH
        strcpy (&MainMenu[backtodemo].string, STR_BD);
#else
        strcpy (&MainMenu[backtodemo].string[8], STR_DEMO);
#endif
#else
        CA_CacheGrChunk (C_MRETDEMOPIC);
        VWB_DrawPic (12 * 8, 20 * 8, C_MRETDEMOPIC);
        UNCACHEGRCHUNK (C_MRETDEMOPIC);
        CA_CacheGrChunk (C_MSCORESPIC);
        VWB_DrawPic (12 * 8, 18 * 8, C_MSCORESPIC);
        UNCACHEGRCHUNK (C_MSCORESPIC);
#endif
        MainMenu[backtodemo].active = 1;
    }

    fontnumber = 0;                     // the main list is always the small font
    {
        static int yel = -1;                            // active code 3 = yellow ("Hints")
        if (yel < 0)
        {
            int bestY = 1 << 30;
            for (int i = 0; i < 256; i++)
            {
                const int dr = gamepal[i].r - 255, dg = gamepal[i].g - 235, db = gamepal[i].b - 70;
                const int d = dr * dr + dg * dg + db * db;
                if (d < bestY) { bestY = d; yel = i; }
            }
            color_hlite[3] = yel;
            color_norml[3] = yel;
        }
    }
    BuildMainList ();                   // (the texts above are final now)
    DrawMenu (&MainItems, MainShown);

    // the running game's name, in yellow, above the list
    if (ingame)
    {
        static int yellow = -1;
        if (yellow < 0)
        {
            int bestD = 1 << 30;
            for (int i = 0; i < 256; i++)
            {
                const int dr = gamepal[i].r - 255, dg = gamepal[i].g - 235, db = gamepal[i].b - 70;
                const int d = dr * dr + dg * dg + db * db;
                if (d < bestD) { bestD = d; yellow = i; }
            }
        }
        fontnumber = 1;                 // the game's name in the big font
        char gn[40];
        snprintf (gn, sizeof (gn), "%s", activeGameName[0] ? activeGameName : "Current Game");
        word gw = 0, gh = 0;
        VW_MeasurePropString (gn, &gw, &gh);
        while (gw > MENU_W - 12 && strlen (gn) > 1)
        {
            gn[strlen (gn) - 1] = 0;
            VW_MeasurePropString (gn, &gw, &gh);
        }
        SETFONTCOLOR (yellow, BORDCOLOR);
        PrintX = MENU_X - 8 + (MENU_W - gw) / 2;
        PrintY = boxTop + 1;
        US_Print (gn);
        SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
        fontnumber = 0;
    }

    VW_UpdateScreen ();
}

#ifndef GOODTIMES
#ifndef SPEAR
////////////////////////////////////////////////////////////////////
//
// READ THIS!
//
////////////////////////////////////////////////////////////////////
int
CP_ReadThis (int)
{
    StartCPMusic (CORNER_MUS);
    HelpScreens ();
    StartCPMusic (MENUSONG);
    return true;
}
#endif
#endif


#ifdef GOODTIMES
////////////////////////////////////////////////////////////////////
//
// BOSS KEY
//
////////////////////////////////////////////////////////////////////
void
BossKey (void)
{
#ifdef NOTYET
    byte palette1[256][3];
    SD_MusicOff ();
/*       _AX = 3;
        geninterrupt(0x10); */
    _asm
    {
    mov eax, 3 int 0x10}
    puts ("C>");
    SetTextCursor (2, 0);
//      while (!Keyboard[sc_Escape])
    IN_Ack ();
    IN_ClearKeysDown ();

    SD_MusicOn ();
    VL_SetVGAPlaneMode ();
    for (int i = 0; i < 768; i++)
        palette1[0][i] = 0;

    VL_SetPalette (&palette1[0][0]);
    LoadLatchMem ();
#endif
}
#else
#ifdef SPEAR
void
BossKey (void)
{
#ifdef NOTYET
    byte palette1[256][3];
    SD_MusicOff ();
/*       _AX = 3;
        geninterrupt(0x10); */
    _asm
    {
    mov eax, 3 int 0x10}
    puts ("C>");
    SetTextCursor (2, 0);
//      while (!Keyboard[sc_Escape])
    IN_Ack ();
    IN_ClearKeysDown ();

    SD_MusicOn ();
    VL_SetVGAPlaneMode ();
    for (int i = 0; i < 768; i++)
        palette1[0][i] = 0;

    VL_SetPalette (&palette1[0][0]);
    LoadLatchMem ();
#endif
}
#endif
#endif


////////////////////////////////////////////////////////////////////
//
// CHECK QUICK-KEYS & QUIT (WHILE IN A GAME)
//
////////////////////////////////////////////////////////////////////
int
CP_CheckQuick (ScanCode scancode)
{
    switch (scancode)
    {
        //
        // END GAME
        //
        case sc_F7:
            CA_CacheGrChunk (STARTFONT + 1);

            WindowH = 200;
#ifdef JAPAN
            if (GetYorN (7, 8, C_JAPQUITPIC))
#else
            if (Confirm (ENDGAMESTR))
#endif
            {
                playstate = ex_died;
                killerobj = NULL;
                pickquick = gamestate.lives = 0;
            }

            WindowH = 200;
            fontnumber = 0;
            activeGameName[0] = 0;
            return 1;

        //
        // QUICKSAVE
        //
        case sc_F8:
            if (SaveGamesAvail[lsOrder[lsScroll + LSItems.curpos]] && pickquick)
            {
                CA_CacheGrChunk (STARTFONT + 1);
                fontnumber = 1;
                Message (STR_SAVING "...");
                CP_SaveGame (1);
                fontnumber = 0;
            }
            else
            {
#ifndef SPEAR
                CA_CacheGrChunk (STARTFONT + 1);
                CA_CacheGrChunk (C_CURSOR1PIC);
                CA_CacheGrChunk (C_CURSOR2PIC);
                CA_CacheGrChunk (C_DISKLOADING1PIC);
                CA_CacheGrChunk (C_DISKLOADING2PIC);
                CA_CacheGrChunk (C_SAVEGAMEPIC);
                CA_CacheGrChunk (C_MOUSELBACKPIC);
#else
                CacheLump (BACKDROP_LUMP_START, BACKDROP_LUMP_END);
                CA_CacheGrChunk (STARTFONT + 1);                     // ADDEDFIX 8 - Andy
                CA_CacheGrChunk (C_CURSOR1PIC);
#endif

                VW_FadeOut ();
                if(screenHeight % 200 != 0)
                    VL_ClearScreen(0);

                lastgamemusicoffset = StartCPMusic (MENUSONG);
                pickquick = CP_SaveGame (0);

                SETFONTCOLOR (0, 15);
                IN_ClearKeysDown ();
                VW_FadeOut();
                if(viewsize != 21)
                    DrawPlayScreen ();

                if (!startgame && !loadedgame)
                    ContinueMusic (lastgamemusicoffset);

                if (loadedgame)
                    playstate = ex_abort;
                lasttimecount = GetTimeCount ();

                if (MousePresent && IN_IsInputGrabbed())
                    IN_CenterMouse();     // Clear accumulated mouse movement

#ifndef SPEAR
                UNCACHEGRCHUNK (C_CURSOR1PIC);
                UNCACHEGRCHUNK (C_CURSOR2PIC);
                UNCACHEGRCHUNK (C_DISKLOADING1PIC);
                UNCACHEGRCHUNK (C_DISKLOADING2PIC);
                UNCACHEGRCHUNK (C_SAVEGAMEPIC);
                UNCACHEGRCHUNK (C_MOUSELBACKPIC);
#else
                UnCacheLump (BACKDROP_LUMP_START, BACKDROP_LUMP_END);
#endif
            }
            return 1;

        //
        // QUICKLOAD
        //
        case sc_F9:
            if (SaveGamesAvail[lsOrder[lsScroll + LSItems.curpos]] && pickquick)
            {
                char string[100] = STR_LGC;


                CA_CacheGrChunk (STARTFONT + 1);
                fontnumber = 1;

                strcat (string, SaveGameNames[lsOrder[lsScroll + LSItems.curpos]]);
                strcat (string, "\"?");

                if (Confirm (string))
                    CP_LoadGame (1);

                fontnumber = 0;
            }
            else
            {
#ifndef SPEAR
                CA_CacheGrChunk (STARTFONT + 1);
                CA_CacheGrChunk (C_CURSOR1PIC);
                CA_CacheGrChunk (C_CURSOR2PIC);
                CA_CacheGrChunk (C_DISKLOADING1PIC);
                CA_CacheGrChunk (C_DISKLOADING2PIC);
                CA_CacheGrChunk (C_LOADGAMEPIC);
                CA_CacheGrChunk (C_MOUSELBACKPIC);
#else
                CA_CacheGrChunk (C_CURSOR1PIC);
                CA_CacheGrChunk (STARTFONT + 1);                     // ADDEDFIX 8 - Andy
                CacheLump (BACKDROP_LUMP_START, BACKDROP_LUMP_END);
#endif

                VW_FadeOut ();
                if(screenHeight % 200 != 0)
                    VL_ClearScreen(0);

                lastgamemusicoffset = StartCPMusic (MENUSONG);
                pickquick = CP_LoadGame (0);    // loads lastgamemusicoffs

                SETFONTCOLOR (0, 15);
                IN_ClearKeysDown ();
                VW_FadeOut();
                if(viewsize != 21)
                    DrawPlayScreen ();

                if (!startgame && !loadedgame)
                    ContinueMusic (lastgamemusicoffset);

                if (loadedgame)
                    playstate = ex_abort;

                lasttimecount = GetTimeCount ();

                if (MousePresent && IN_IsInputGrabbed())
                    IN_CenterMouse();     // Clear accumulated mouse movement

#ifndef SPEAR
                UNCACHEGRCHUNK (C_CURSOR1PIC);
                UNCACHEGRCHUNK (C_CURSOR2PIC);
                UNCACHEGRCHUNK (C_DISKLOADING1PIC);
                UNCACHEGRCHUNK (C_DISKLOADING2PIC);
                UNCACHEGRCHUNK (C_LOADGAMEPIC);
                UNCACHEGRCHUNK (C_MOUSELBACKPIC);
#else
                UnCacheLump (BACKDROP_LUMP_START, BACKDROP_LUMP_END);
#endif
            }
            return 1;

        //
        // QUIT
        //
        case sc_F10:
            CA_CacheGrChunk (STARTFONT + 1);

            WindowX = WindowY = 0;
            WindowW = 400;
            WindowH = 240;
#ifdef JAPAN
            if (GetYorN (7, 8, C_QUITMSGPIC))
#else
#ifdef SPANISH
            if (Confirm (ENDGAMESTR))
#else
            if (Confirm (endStrings[US_RndT () & 0x7 + (US_RndT () & 1)]))
#endif
#endif
            {
                VW_UpdateScreen ();
                SD_MusicOff ();
                SD_StopSound ();
                MenuFadeOut ();

                Quit (NULL);
            }

            DrawPlayBorder ();
            WindowH = 240;
            fontnumber = 0;
            return 1;
    }

    return 0;
}


////////////////////////////////////////////////////////////////////
//
// END THE CURRENT GAME
//
////////////////////////////////////////////////////////////////////
int
CP_EndGame (int)
{
    int res;
#ifdef JAPAN
    res = GetYorN (7, 8, C_JAPQUITPIC);
#else
    res = Confirm (ENDGAMESTR);
#endif
    DrawMainMenu();
    if(!res) return 0;

    pickquick = gamestate.lives = 0;
    playstate = ex_died;
    killerobj = NULL;

    activeGameName[0] = 0;

    return 1;
}


// End Game on the main menu: straight to the main menu (no high score entry, no title screens).
// It asks only when the game was not saved just now.
bool endToMenu = false;
int32_t savedAt = -1;
int savedMap = -1;

static int CP_EndGameRow (int)
{
    const bool saved = savedAt >= 0 && savedMap == gamestate.mapon
                       && gamestate.TimeCount >= savedAt && gamestate.TimeCount - savedAt <= 210;    // 3 seconds of play
    if (!saved)
    {
        DrawMainMenu ();        // the menu has already faded out here: bring it back, or the question is invisible
        VW_UpdateScreen ();
        MenuFadeIn ();
    }
    if (!saved && !Confirm ("The game is not saved.\nEnd it anyway? (A or B)"))
    {
        DrawMainMenu ();
        return 0;
    }
    pickquick = 0;
    killerobj = NULL;
    activeGameName[0] = 0;
    MainItems.curpos = 0;
    playstate = ex_abort;
    endToMenu = true;
    StartGame = 1;
    return 0;
}


////////////////////////////////////////////////////////////////////
//
// VIEW THE HIGH SCORES
//
////////////////////////////////////////////////////////////////////
int
CP_ViewScores (int)
{
    fontnumber = 0;

#ifdef SPEAR
    UnCacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
    StartCPMusic (XAWARD_MUS);
#else
    StartCPMusic (ROSTER_MUS);
#endif

    DrawHighScores ();
    VW_UpdateScreen ();
    MenuFadeIn ();
    fontnumber = 1;

    IN_Ack ();

    StartCPMusic (MENUSONG);
    MenuFadeOut ();

#ifdef SPEAR
    CacheLump (BACKDROP_LUMP_START, BACKDROP_LUMP_END);
    CacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
#endif
    return 0;
}


////////////////////////////////////////////////////////////////////
//
// NEW GAME: choose the secret hints and the touch screen map
//
////////////////////////////////////////////////////////////////////
static void WaitPadRelease (void);

static const char *const presetNames[8] = {
    "I'm a Moron", "I'm a Moron", "Just Listen", "Just Listen", "Just Look", "OG", "Custom", "Look Closely, Listen Later"
};
static const int presetOrder[5] = { 1, 7, 3, 4, 5 };     // the order of the rows (Custom is hidden)
static const char *PresetName (void)
{
    return presetNames[hintPreset >= 0 && hintPreset <= 7 ? hintPreset : 6];
}

// ---- the hint presets screen: the same look as the "How tough are you?" screen
static void RunCustomHints (void) __attribute__((unused));

static const char *const presetDesc[8] = {
    "You see it and you hear it.\nBarely a challenge.",
    "Spot the slightly different\ntile. In the room, a ping\nshows the way.",
    "No tile clues. A faint sound\nfrom all around.",
    "No tile clues. Very faint,\nrare ping, no direction.",
    "Slightly different tiles.\nSpot the difference.",
    "No tile clues. No sounds.\nJust you and the walls.",
    "Your own mix.\nOnly for those who dare.",
    "Spot the slightly different\ntile. One late, faint ping\nin the area. Recommended."
};
// the top screen of the new game screens: a face in the middle and its title below it (the menu itself is on the touch screen)
SDL_Surface *topSurf = NULL;
static SDL_Surface *faceTmp = NULL;
// simple 96 x 96 icons for the map choices (TopFace takes them in place of a picture)
#define ICON_FULLMAP   -2          // compass
#define ICON_ZOOMMAP   -3          // the player triangle
#define ICON_NOMAP     -4          // crossed out circle
static byte IconPixel (int icon, int x, int y)
{
    const int dx = x - 48, dy = y - 48, r2 = dx * dx + dy * dy;
    const bool ring = r2 <= 46 * 46 && r2 >= 39 * 39;
    if (icon == ICON_ZOOMMAP)
        return y >= 8 && y < 86 && abs (dx) * 78 <= (y - 8) * 30 ? 15 : 0;   // the player triangle of the map
    if (icon == ICON_NOMAP)
        return ring || (r2 < 39 * 39 && abs (dx + dy) <= 5) ? 15 : 0;
    if (abs (dy) <= 34 && abs (dx) * 34 <= 11 * (34 - abs (dy)))
        return dy < 0 ? 4 : 15;                     // the needle: red to the north
    return ring ? 15 : 0;
}

static void TopFace (int pic, const char *title, bool big = false)
{
    if (!topSurf) topSurf = SDL_CreateRGBSurface (SDL_SWSURFACE, 400, 240, 8, 0, 0, 0, 0);
    if (!faceTmp) faceTmp = SDL_CreateRGBSurface (SDL_SWSURFACE, 96, 96, 8, 0, 0, 0, 0);
    if (!topSurf || !faceTmp) return;

    SDL_Surface *oldSurf = curSurface;
    const unsigned oldPitch = curPitch;
    const bool oldStereo = menuStereo;
    const byte oldfc = fontcolor, oldbc = backcolor;
    const int oldfont = fontnumber;
    const word oldx = PrintX, oldy = PrintY;
    const int oldWX = WindowX, oldWW = WindowW;
    menuStereo = false;

    int fw = 0, fh = 0;
    byte picBg = BKGDCOLOR;
    const bool photo = pic >= C_EPISODE1PIC && pic < C_EPISODE1PIC + 6;
    if (pic >= 0)
    {
        CA_CacheGrChunk (pic);
        fw = pictable[pic - STARTPICS].width;
        fh = pictable[pic - STARTPICS].height;
        if (fw > 96) fw = 96;
        if (fh > 96) fh = 96;
        curSurface = faceTmp;
        curPitch = faceTmp->pitch;
        SDL_FillRect (faceTmp, NULL, BORDCOLOR);
        VWB_DrawPic (0, 0, pic);
        if (!photo)
        {                                                  // the picture's own background colour: the most common colour along its edge
            int cnt[256] = { 0 };
            const byte *px = (const byte *) faceTmp->pixels;
            for (int y = 0; y < fh; y++) { cnt[px[y * faceTmp->pitch]]++; cnt[px[y * faceTmp->pitch + fw - 1]]++; }
            int best = 0;
            for (int i = 1; i < 256; i++)
                if (cnt[i] > cnt[best]) best = i;
            picBg = (byte) best;
            // a plain one-colour bar along the top (or bottom) of the picture (the faces of the status bar have a blue one): remove it
            byte *wp = (byte *) faceTmp->pixels;
            for (int pass = 0; pass < 2; pass++)
                for (int k = 0; k < fh / 3; k++)
                {
                    const int y = pass ? fh - 1 - k : k;
                    bool plain = true;
                    for (int x = 1; x < fw; x++)
                        if (wp[y * faceTmp->pitch + x] != wp[y * faceTmp->pitch])
                            plain = false;
                    if (!plain)
                        break;
                    memset (wp + y * faceTmp->pitch, picBg, fw);
                }
            // the status bar faces also carry the bar's blue strip in their top 4 rows (not one plain colour): cut it off
            if (pic >= FACE1APIC && pic <= FACE8APIC)
                for (int y = 0; y < 4 && y < fh; y++)
                    memset (wp + y * faceTmp->pitch, picBg, fw);
        }
    }
    const bool icon = pic <= ICON_FULLMAP;
    if (icon)
        fw = fh = 96;
    curSurface = topSurf;
    curPitch = topSurf->pitch;
    SDL_FillRect (topSurf, NULL, 0);                  // black behind the face

    int scale = fh ? 120 / fh : 1;                  // the face is enlarged
    if (scale < 1) scale = 1;
    if (scale > 5) scale = 5;
    const int gap = fh ? 12 : 0;
    const int totalH = fh * scale + gap + 12;
    const int y0 = (240 - totalH) / 2;
    const int x0 = (400 - fw * scale) / 2;
    for (int y = 0; y < fh; y++)
        for (int x = 0; x < fw; x++)
        {
            byte c = icon ? IconPixel (pic, x, y) : ((const byte *) faceTmp->pixels)[y * faceTmp->pitch + x];
            if (!icon && !photo && (c == BORDCOLOR || c == BKGDCOLOR || c == picBg)) c = 0;
            for (int j = 0; j < scale; j++)
                memset ((byte *) topSurf->pixels + (y0 + y * scale + j) * topSurf->pitch + x0 + x * scale, c, scale);
        }

    fontnumber = big ? 1 : 0;
    SETFONTCOLOR (READHCOLOR, 0);
    WindowX = 0;
    WindowW = 400;
    PrintY = y0 + fh * scale + gap;
    US_CPrint (title);

    curSurface = oldSurf;
    curPitch = oldPitch;
    menuStereo = oldStereo;
    fontcolor = oldfc;
    backcolor = oldbc;
    fontnumber = oldfont;
    PrintX = oldx;
    PrintY = oldy;
    WindowX = oldWX;
    WindowW = oldWW;
    menuTopScene = 3;
}

#define HP_BY   26                          // (the hints list sits near the top of the touch screen)
#define MC_BY   26
#define DESC_Y  158                         // Hints and Map: the description box sits at the bottom, both in the same place
#define HPX     60                          // the hints box on the touch screen: wide, centred
#define HPW     280
static int hpLast = -1;                     // the row whose face and description are shown now
static int hpRows = 5;                      // 5 presets; 6 in a game (the sixth row is the Touch Screen Map switch)
#define HP_H    (LP_PITCH * hpRows + 15)
static CP_iteminfo HPItems = { HPX + 12, HP_BY, 5, 0, 30 };
static CP_itemtype HPMenu[6] = {                // Custom is kept in the code but hidden from the list
    {1, "I'm a Moron", 0},
    {1, "Look Closely, Listen Later", 0},
    {1, "Just Listen", 0},
    {1, "Just Look", 0},
    {1, "OG", 0},
    {1, "Touch Screen Map", 0}
};

static void HPRoutine (int w)
{
    const bool mapRow = (hpRows == 6 && w == 5);
    static const int faces[8] = { C_BABYMODEPIC, C_BABYMODEPIC, C_NORMALPIC, C_NORMALPIC, FACE1CPIC, C_HARDPIC, C_NORMALPIC, FACE1APIC };     // only the faces of the difficulty screen
    if (w >= 0 && w < 5)
        w = presetOrder[w];                 // row -> preset
    if ((mapRow ? 100 : w) == hpLast)
        return;                             // (the menu calls this on every blink: draw only when the row changes)
    hpLast = mapRow ? 100 : w;
    TopFace (!mapRow && w >= 0 && w < 8 ? faces[w] : -1, mapRow ? "Map" : presetNames[w >= 0 && w < 8 ? w : 6], true);     // the face and the title: top screen
    DrawWindow (HPX, DESC_Y, HPW, 62, BKGDCOLOR);        // description (under the list), with a faint note at its bottom
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    WindowX = HPX + 12;
    WindowW = HPW - 24;
    PrintX = HPX + 12;
    PrintY = DESC_Y + 5;
    if (mapRow)
        US_Print (!autoMapOn ? "No map, like the original game.\nPress A to change." :
                  mapZoom ? "Only the area around you; you face up.\nPress A to change." :
                            "The whole level, as you explore.\nPress A to change.");
    else
        US_Print (presetDesc[w >= 0 && w < 8 ? w : 0]);
    {
        static int faint = -1;
        if (faint < 0)
        {
            int bestF = 1 << 30;
            for (int i = 0; i < 256; i++)
            {
                const int dr = (gamepal[TEXTCOLOR].r * 4 + gamepal[BKGDCOLOR].r * 6) / 10 - gamepal[i].r;
                const int dg = (gamepal[TEXTCOLOR].g * 4 + gamepal[BKGDCOLOR].g * 6) / 10 - gamepal[i].g;
                const int db = (gamepal[TEXTCOLOR].b * 4 + gamepal[BKGDCOLOR].b * 6) / 10 - gamepal[i].b;
                const int d = dr * dr + dg * dg + db * db;
                if (d < bestF) { bestF = d; faint = i; }
            }
        }
        SETFONTCOLOR (faint, BKGDCOLOR);
        PrintX = HPX + 12;
        PrintY = DESC_Y + 62 - 22;
        US_Print ("You can change these\nanytime in the Hints menu.");
    }
    VW_UpdateScreen ();
}

static void DrawHPScreen (void)
{
    ClearMScreen ();
    hpLast = -1;
    rowPadNow = LP_PAD;
    rowFontNow = 1;
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = HP_BY - 23;
    US_CPrint ("Hints");
    fontnumber = 1;
    DrawMenuPrompts (HPX, HP_BY - 10, HPW, HP_H);

    DrawWindow (HPX, HP_BY - 10, HPW, HP_H, BKGDCOLOR);
    HPItems.x = HPX + 12;
    HPItems.y = HP_BY;
    HPItems.amount = hpRows;
    DrawMenu (&HPItems, HPMenu);

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    if (hpRows == 6)                        // the map switch
    {
        PrintX = HPX + HPW - 50;
        PrintY = HP_BY + 5 * LP_PITCH;
        US_Print (autoMapOn ? (mapZoom ? "Zoomed" : "Full") : "Off");
    }

    HPRoutine (HPItems.curpos);             // the face and the description for the row the cursor is on
    DrawMenuGun (&HPItems);
    VW_UpdateScreen ();
}

static bool hpFadeIn = false;               // opened from the main menu: the screen is faded out, fade it in
static bool RunHintPresetMenu (void)       // true = a preset was chosen, false = backed out with B
{
    int which;

    HPItems.amount = hpRows;
    HPItems.curpos = 1;                                   // the default row
    for (int i = 0; i < 5; i++)
        if (presetOrder[i] == hintPreset)
            HPItems.curpos = i;
    WaitKeyUp ();
    WaitPadRelease ();
    DrawHPScreen ();
    if (hpFadeIn)
    {
        MenuFadeIn ();
        hpFadeIn = false;
    }
    do
    {
        which = HandleMenu (&HPItems, HPMenu, HPRoutine);
        if (which == 5 && hpRows == 6)          // Touch Screen Map: a simple switch
        {
            if (autoMapOn && !mapZoom)              // Full -> Zoomed In -> Off -> Full
                mapZoom = true;
            else if (autoMapOn)
                autoMapOn = mapZoom = false;
            else
                autoMapOn = true;
            WaitPadRelease ();
            DrawHPScreen ();
            continue;
        }
        if (which >= 0 && which < 5)
        {
            ApplyHintPreset (presetOrder[which]);
            WaitPadRelease ();
            return true;
        }
        else if (which == 6)            // Custom: a warning first
        {
            WaitPadRelease ();
            if (Confirm ("SECRETS ARE SUPPOSED\nTO BE SECRETS!\nIf you think you know better\nthan the devs, go ahead."))
            {
                RunCustomHints ();
                ApplyHintPreset (6);
                WaitPadRelease ();
                return true;
            }
            DrawHPScreen ();
            WaitPadRelease ();
        }
    }
    while (which >= 0);
    return false;
}

static bool
NewGameHintsMenu (void)
{
    hpRows = 5;
    return RunHintPresetMenu ();
}

// new game: "Do you want a map?" with a small preview of the touch screen map
static int NearPal (int r, int g, int b)
{
    int best = 0, bestD = 1 << 30;
    for (int i = 0; i < 256; i++)
    {
        const int dr = r - gamepal[i].r, dg = g - gamepal[i].g, db = b - gamepal[i].b;
        const int d = dr * dr + dg * dg + db * db;
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

#define MC_H (LP_PITCH * 3 + 15)            // the three maps; the Face switch (settings only) has its own box
static CP_iteminfo MapChoiceItems = { NM_X + 7, MC_BY, 3, 0, 30 };
static CP_itemtype MapChoiceMenu[4] = {
    {1, "Full Map", 0},
    {1, "Zoomed In Map", 0},
    {1, "No Map (Original)", 0},
    {1, "Face: Top Screen", 0}       // where the face and ammo show while the map is on
};

static int mcLast = -1;
static void MapChoiceRoutine (int w)       // the description under the list, and the top screen picture
{
    static const char *const desc[4] = {
        "The whole level on the touch\nscreen, filling in as you explore.",
        "Only the area around you. You are\nalways in the middle, facing up.\nHelps a little, not too much.",
        "The original game has no map.\nPlaying without one is a valid way\nto test your memory and navigation.",
        "Where your face and ammo show\nwhile the map is up. A changes it."
    };
    if (w < 0 || w > 3 || w == mcLast)
        return;                                 // (the menu calls this on every blink: draw only when the row changes)
    mcLast = w;
    DrawWindow ((NM_X) - 5, DESC_Y, NM_W, 62, BKGDCOLOR);
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    WindowX = NM_X + 7;
    WindowW = NM_W - 24;
    PrintX = NM_X + 7;
    PrintY = DESC_Y + 5;
    US_Print (desc[w]);
    {
        static int faint2 = -1;
        if (faint2 < 0)
            faint2 = NearPal ((gamepal[TEXTCOLOR].r * 4 + gamepal[BKGDCOLOR].r * 6) / 10,
                              (gamepal[TEXTCOLOR].g * 4 + gamepal[BKGDCOLOR].g * 6) / 10,
                              (gamepal[TEXTCOLOR].b * 4 + gamepal[BKGDCOLOR].b * 6) / 10);
        SETFONTCOLOR (faint2, BKGDCOLOR);
        PrintX = NM_X + 7;
        PrintY = DESC_Y + 62 - 22;
        US_Print ("You can change this\nanytime in the Map menu.");
    }
    TopFace (w == 0 ? ICON_FULLMAP : w == 1 ? ICON_ZOOMMAP : w == 2 ? ICON_NOMAP : FACE1APIC, MapChoiceMenu[w].string, true);     // icon and title: top screen
    VW_UpdateScreen ();
}

static void DrawMapChoiceScreen (void)
{
    ClearMScreen ();
    rowPadNow = LP_PAD;
    rowFontNow = 1;
    DrawMenuPrompts ((NM_X) - 5, MC_BY - 10, NM_W, MC_H);

    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = MC_BY - 23;
    US_CPrint ("Map");

    DrawWindow ((NM_X) - 5, MC_BY - 10, NM_W, MC_H, BKGDCOLOR);
    splitList = &MapChoiceItems;
    if (MapChoiceItems.amount > 3)          // not one of the maps: a separate box for it
        DrawWindow ((NM_X) - 5, MC_BY + 3 * LP_PITCH + SPLIT_GAP - 10, NM_W, LP_PITCH + 15, BKGDCOLOR);
    MapChoiceItems.x = NM_X + 7;
    MapChoiceItems.y = MC_BY;
    strcpy (MapChoiceMenu[3].string, faceOnTop ? "Face: Top Screen" : "Face: On Map");
    DrawMenu (&MapChoiceItems, MapChoiceMenu);

    mcLast = -1;
    MapChoiceRoutine (MapChoiceItems.curpos);       // description and top screen picture
    DrawMenuGun (&MapChoiceItems);
    VW_UpdateScreen ();
}

static bool mcFadeIn = false;       // opened from the main menu: the screen is faded out, fade it in
static bool
NewGameMapMenu (void)               // true = chosen, false = backed out with B
{
    MapChoiceItems.curpos = autoMapOn ? (mapZoom ? 1 : 0) : 2;
    WaitKeyUp ();
    WaitPadRelease ();
    DrawMapChoiceScreen ();
    if (mcFadeIn)
    {
        MenuFadeIn ();
        mcFadeIn = false;
    }
    int which = HandleMenu (&MapChoiceItems, MapChoiceMenu, MapChoiceRoutine);
    while (which == 3)                          // the face switch: change it and stay here
    {
        faceOnTop = !faceOnTop;
        ShootSnd ();
        WaitPadRelease ();
        DrawMapChoiceScreen ();
        which = HandleMenu (&MapChoiceItems, MapChoiceMenu, MapChoiceRoutine);
    }
    if (which < 0)
        return false;
    autoMapOn = (which != 2);
    mapZoom = (which == 1);
    WaitPadRelease ();
    return true;
}

// main menu "Map" (only while a game is running)
int
CP_MapMenu (int)
{
    mcFadeIn = true;
    MapChoiceItems.amount = 4;              // the Face switch is only here, not on the new game screen
    NewGameMapMenu ();
    MapChoiceItems.amount = 3;
    MenuFadeOut ();
    return 0;
}

// main menu "Hints" (only while a game is running)
int
CP_Hints (int)
{
    hpFadeIn = true;
    hpRows = 5;
    RunHintPresetMenu ();
    MenuFadeOut ();
    return 0;
}

// The episode list: same look as the other new game screens (thumbnail and name on the top screen)
#define EP_PITCH 26                 // two-line high rows: room for the thumbnails
static CP_iteminfo EpItems = { NM_X + 7, NM_Y, 6, 0, 80 };     // (the indent leaves room for a thumbnail)
static CP_itemtype EpMenu[6] = {
    {1, "Escape from Wolfenstein", 0},
    {1, "Operation: Eisenfaust", 0},
    {1, "Die, Fuhrer, Die!", 0},
    {1, "A Dark Secret", 0},
    {1, "Trail of the Madman", 0},
    {1, "Confrontation", 0}
};
static int epLast = -1;
// the thumbnails in front of the names: the chosen one is lit, the others are darkened
static void DrawEpisodeThumbs (int lit)
{
    static byte dark[256], grey[256];           // grey: for episodes these game files do not have
    static bool darkReady = false;
    if (!darkReady)
    {
        darkReady = true;
        for (int c = 0; c < 256; c++)
        {
            int best = 1 << 30;
            for (int j = 0; j < 256; j++)
            {
                const int dr = gamepal[c].r * 45 / 100 - gamepal[j].r;
                const int dg = gamepal[c].g * 45 / 100 - gamepal[j].g;
                const int db = gamepal[c].b * 45 / 100 - gamepal[j].b;
                const int d = dr * dr + dg * dg + db * db;
                if (d < best) { best = d; dark[c] = (byte) j; }
            }
            const int lum = (gamepal[c].r * 30 + gamepal[c].g * 59 + gamepal[c].b * 11) / 100 * 45 / 100;
            best = 1 << 30;
            for (int j = 0; j < 256; j++)
            {
                const int dr = lum - gamepal[j].r, dg = lum - gamepal[j].g, db = lum - gamepal[j].b;
                const int d = dr * dr + dg * dg + db * db;
                if (d < best) { best = d; grey[c] = (byte) j; }
            }
        }
    }

    const int x = NM_X + 33;
    for (int i = 0; i < 6; i++)
    {
        const int y = EpItems.y + i * EP_PITCH - 6;     // centred on the name
        VWB_DrawPic (x, y, C_EPISODE1PIC + i);
        if (i == lit && EpisodeSelect[i]) continue;
        const byte *shade = EpisodeSelect[i] ? dark : grey;
        const int pw = pictable[C_EPISODE1PIC + i - STARTPICS].width;
        const int ph = pictable[C_EPISODE1PIC + i - STARTPICS].height;
        byte *buf = VL_LockSurface (curSurface);
        if (!buf) continue;
        for (int py = y; py < y + ph; py++)
            for (int px = x; px < x + pw; px++)
                buf[py * curPitch + px] = shade[buf[py * curPitch + px]];
        VL_UnlockSurface (curSurface);
    }
}
static void DrawEpisodeTop (int w)
{
    if (w < 0 || w > 5 || w == epLast)
        return;                             // (the menu calls this on every blink: draw only when the row changes)
    epLast = w;
    DrawEpisodeThumbs (w);
    TopFace (C_EPISODE1PIC + w, EpMenu[w].string, true);
}


////////////////////////////////////////////////////////////////////
//
// START A NEW GAME
//
////////////////////////////////////////////////////////////////////
int
CP_NewGame (int)
{
    int which, episode;

#ifdef SPEAR
    UnCacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
#endif


#ifndef SPEAR
  firstpart:

    DrawNewEpisode ();
    do
    {
        which = HandleMenu (&EpItems, &EpMenu[0], DrawEpisodeTop);
        switch (which)
        {
            case -1:
                MenuFadeOut ();
                return 0;

            default:
                if (!EpisodeSelect[which])
                {
                    SD_PlaySound (NOWAYSND);
                    Message ("Free version: Episode 1.\n"
                             "For all 6, buy the game\n"
                             "(Steam or GOG) and copy\n"
                             "its 8 .WL6 files to the\n"
                             "SD card, in the folder\n"
                             "3ds/wolf4sdl/wolf3d");
                    IN_ClearKeysDown ();
                    IN_Ack ();
                    DrawNewEpisode ();
                    which = -2;                     // show the list again
                }
                else
                {
                    episode = which;
                    which = 1;
                }
                break;
        }

    }
    while (which == -2);

    ShootSnd ();

    //
    // ALREADY IN A GAME?
    //
    if (ingame)
#ifdef JAPAN
        if (!GetYorN (7, 8, C_JAPNEWGAMEPIC))
#else
        if (!Confirm (CURGAME))
#endif
        {
            MenuFadeOut ();
            return 0;
        }

    MenuFadeOut ();

#else
    episode = 0;

    //
    // ALREADY IN A GAME?
    //
    CacheLump (NEWGAME_LUMP_START, NEWGAME_LUMP_END);
    DrawNewGame ();
    if (ingame)
        if (!Confirm (CURGAME))
        {
            MenuFadeOut ();
            UnCacheLump (NEWGAME_LUMP_START, NEWGAME_LUMP_END);
            CacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
            return 0;
        }

#endif

  secondpart:
    DrawNewGame ();
    which = HandleMenu (&NewItems, &NewMenu[0], DrawNewGameDiff);
    if (which < 0)
    {
        MenuFadeOut ();
#ifndef SPEAR
        goto firstpart;
#else
        UnCacheLump (NEWGAME_LUMP_START, NEWGAME_LUMP_END);
        CacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
        return 0;
#endif
    }

    ShootSnd ();
  hintspart:
    MenuFadeOut ();                         // the same fade as from the episode to the difficulty
    hpFadeIn = true;
    if (!NewGameHintsMenu ())               // choose the secret hints; B goes back to the difficulty
    {
        MenuFadeOut ();
        goto secondpart;
    }
    MenuFadeOut ();
    mcFadeIn = true;
    if (!NewGameMapMenu ())                 // choose the map; B goes back to the hints
        goto hintspart;
    activeGameName[0] = 0;
    NewGame (which, episode);
    StartGame = 1;
    MenuFadeOut ();

    //
    // CHANGE "READ THIS!" TO NORMAL COLOR
    //
#ifndef SPEAR
#ifndef GOODTIMES
    MainMenu[readthis].active = 1;
#endif
#endif

    pickquick = 0;

#ifdef SPEAR
    UnCacheLump (NEWGAME_LUMP_START, NEWGAME_LUMP_END);
    CacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
#endif

    return 0;
}


#ifndef SPEAR
/////////////////////
//
// DRAW NEW EPISODE MENU
//
void
DrawNewEpisode (void)
{
    ClearMScreen ();
    rowPadNow = EP_PITCH - 13;
    rowFontNow = 0;
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = NM_Y - 23;
    US_CPrint ("Episode");
    epLast = -1;
    DrawMenuPrompts (NM_X - 5, NM_Y - 10, NM_W, EP_PITCH * 6 + 10);
    DrawWindow (NM_X - 5, NM_Y - 10, NM_W, EP_PITCH * 6 + 10, BKGDCOLOR);

    for (int i = 0; i < 6; i++)
        EpMenu[i].active = EpisodeSelect[i] ? 1 : 4;
    DrawMenu (&EpItems, &EpMenu[0]);
    if (numEpisodesMissing)
    {
        fontnumber = 0;
        SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
        WindowX = 0;                                // (DrawMenu moved the window: centring would be off to the right)
        WindowW = screenWidth;
        PrintY = NM_Y - 10 + EP_PITCH * 6 + 13;     // centred under the list box, on two lines
        US_CPrint ("Other episodes need the full game:\n.WL6 files from Steam or GOG\n");
    }
    DrawEpisodeTop (EpItems.curpos);
    VW_UpdateScreen ();
    MenuFadeIn ();
    WaitKeyUp ();
}
#endif

/////////////////////
//
// DRAW NEW GAME MENU
//
static int ngLast = -1;                     // the difficulty whose face is on the top screen now

void
DrawNewGame (void)
{
#ifdef JAPAN
    CA_CacheScreen (S_SKILLPIC);
#else
    ClearMScreen ();
    rowPadNow = LP_PAD;
    rowFontNow = 1;
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = NM_Y - 23;
    US_CPrint ("Difficulty");
    fontnumber = 1;
    ngLast = -1;
    DrawMenuPrompts ((NM_X) - 5, NM_Y - 10, NM_W, NM_H);

    // (the face and the title "How tough are you?" are on the top screen)
    DrawWindow (NM_X - 5, NM_Y - 10, NM_W, NM_H, BKGDCOLOR);
#endif

    DrawMenu (&NewItems, &NewMenu[0]);
    DrawNewGameDiff (NewItems.curpos);
    VW_UpdateScreen ();
    MenuFadeIn ();
    WaitKeyUp ();
}


////////////////////////
//
// DRAW NEW GAME GRAPHIC
//
void
DrawNewGameDiff (int w)
{
    if (w == ngLast)
        return;                             // (the menu calls this on every blink: draw only when the row changes)
    ngLast = w;
    TopFace (w + C_BABYMODEPIC, NewMenu[w >= 0 && w < 4 ? w : 0].string, true);
}


////////////////////////////////////////////////////////////////////
//
// ON / OFF SCREENS: one row per setting, with big Off and On buttons side by side (touch or buttons)
//
////////////////////////////////////////////////////////////////////
struct TogRow { const char *label; bool *flag; bool (*get) (void); void (*set) (bool); const char *desc; };
static void RunToggleMenu (const char *title, TogRow *rows, int n, bool fadeIn);

static bool SfxGet (void) { return SoundMode != sdm_Off || DigiMode != sds_Off; }
static void SfxSet (bool v)
{
    if (v)
    {
        if (SoundMode == sdm_Off || DigiMode == sds_Off)
        {
            SD_WaitSoundDone ();
            SD_SetSoundMode (sdm_AdLib);                // best quality: AdLib effects + digitised sound
            SD_SetDigiDevice (sds_SoundBlaster);
            CA_LoadAllSounds ();
        }
    }
    else if (SoundMode != sdm_Off || DigiMode != sds_Off)
    {
        SD_WaitSoundDone ();
        SD_SetSoundMode (sdm_Off);                      // this also turns the digitised voices off
        SD_SetDigiDevice (sds_Off);
    }
}
static bool MusicGet (void) { return MusicMode == smm_AdLib; }
static void MusicSet (bool v)
{
    if (v && MusicMode != smm_AdLib)
    {
        SD_SetMusicMode (smm_AdLib);
        StartCPMusic (MENUSONG);
    }
    else if (!v && MusicMode != smm_Off)
    {
        SD_SetMusicMode (smm_Off);
    }
}
static TogRow soundTog[3] = {
    { "Sound Effects", NULL, SfxGet, SfxSet, "Sound effects and voices." },
    { "Music", NULL, MusicGet, MusicSet, "The music in the menus and the game." },
    { "Wallpressing Sound", &wallSound, NULL, NULL, "A sound when you press on a wall." }
};

int
CP_Sound (int)
{
    RunToggleMenu ("Sound", soundTog, 3, true);
    return 0;
}


//////////////////////
//
// DRAW THE SOUND MENU
//
void
DrawSoundMenu (void)
{
    int i, on;


#ifdef JAPAN
    CA_CacheScreen (S_SOUNDPIC);
#else
    //
    // DRAW SOUND MENU
    //
    ClearMScreen ();
    // two boxes: Sound Effects (rows 0-1) and Music (rows 6-7)
    // each title sits just above its own box, with a small gap
    // three boxes need the room: the first box sits close under its title picture, near the top
    int box1 = pictable[C_FXTITLEPIC - STARTPICS].height + 20;      // a bit of room above the first title
    if (box1 > BoxTopUnder (C_CONTROLPIC))
        box1 = BoxTopUnder (C_CONTROLPIC);
    if (box1 + 162 > (int) screenHeight - 2)                        // the three boxes must stay on the screen
        box1 = (int) screenHeight - 2 - 162;
    SndItems.y = box1 + 3;
    int box2 = SndItems.y + 6 * 13 - 3;
    int pic1 = box1 - pictable[C_FXTITLEPIC - STARTPICS].height - 4;
    int pic2 = box2 - pictable[C_MUSICTITLEPIC - STARTPICS].height - 4;

    const int box3 = SndItems.y + 10 * 13 - 3;

    DrawMenuPrompts (SM_X - 8, box2, SM_W, 2 * 13 + 6);
    DrawWindow (SM_X - 8, box1, SM_W, 2 * 13 + 6, BKGDCOLOR);
    DrawWindow (SM_X - 8, box2, SM_W, 2 * 13 + 6, BKGDCOLOR);
    DrawWindow (SM_X - 8, box3, SM_W, 2 * 13 + 6, BKGDCOLOR);
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = box3 - 14;
    US_CPrint ("Wallpressing Sound");
#endif

    DrawMenu (&SndItems, &SndMenu[0]);
#ifndef JAPAN
    VWB_DrawPic (PicCenterX (C_FXTITLEPIC), pic1, C_FXTITLEPIC);
    VWB_DrawPic (PicCenterX (C_MUSICTITLEPIC), pic2, C_MUSICTITLEPIC);
#endif

    for (i = 0; i < SndItems.amount; i++)
#ifdef JAPAN
        if (i != 3 && i != 4 && i != 8 && i != 9)
#else
        if (SndMenu[i].string[0])
#endif
        {
            //
            // DRAW SELECTED/NOT SELECTED GRAPHIC BUTTONS
            //
            on = 0;
            switch (i)
            {
                    //
                    // SOUND EFFECTS
                    //
                case 0:
                    if (SoundMode == sdm_Off && DigiMode == sds_Off)
                        on = 1;
                    break;
                case 1:
                    if (SoundMode != sdm_Off || DigiMode != sds_Off)
                        on = 1;
                    break;

                    //
                    // MUSIC
                    //
                case 6:
                    if (MusicMode == smm_Off)
                        on = 1;
                    break;
                case 7:
                    if (MusicMode == smm_AdLib)
                        on = 1;
                    break;

                    //
                    // WALLPRESSING SOUND
                    //
                case 10:
                    if (!wallSound)
                        on = 1;
                    break;
                case 11:
                    if (wallSound)
                        on = 1;
                    break;
            }

            if (on)
                VWB_DrawPic (SM_X + 24, SndItems.y + i * 13 + 2, C_SELECTEDPIC);
            else
                VWB_DrawPic (SM_X + 24, SndItems.y + i * 13 + 2, C_NOTSELECTEDPIC);
        }

    DrawMenuGun (&SndItems);
    VW_UpdateScreen ();
}


////////////////////////////////////////////////////////////////////
//
// HANDLE WALLPRESSING MENU: Automatic On/Off, Sound On/Off
//
////////////////////////////////////////////////////////////////////
static void WaitPadRelease (void);

// One row of a "More Options" sub menu: On/Off (kind 0), Touch Screen Dimming percent (kind 1), Dim Only After (kind 2)
struct OptRow { const char *label; bool *flag; int kind; const char *desc; };

// the little description box under a menu list: shows the text of the highlighted row
static const char *descList[16];
static int descX = 0, descY = 0, descW = 0;
static void SetDescs (const char *const *list, int n, int x, int y, int w)
{
    for (int i = 0; i < n && i < 16; i++)
        descList[i] = list[i];
    descX = x;
    descY = y;
    descW = w;
}
static void DescRoutine (int w)
{
    if (w < 0 || w >= 16 || !descList[w])
        return;
    DrawWindow (descX, descY, descW, 32, BKGDCOLOR);
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    WindowX = descX + 6;
    WindowW = descW - 12;
    PrintX = WindowX;
    PrintY = descY + 5;
    US_Print (descList[w]);
    VW_UpdateScreen ();
}

static OptRow ledRows[6] = {
    { "Hit LED", &hitLed, 0, "Red light when you are hit." },
    { "Secret LED", &secretLed, 0, "Purple pulse when a secret wall opens." },
    { "Shooting LED", &shootLed, 0, "Yellow flash when you fire." },
    { "Health LED", &healthLed, 0, "Green light for health pickups\nand full health." },
    { "Ammo LED", &ammoLed, 0, "Blue light for ammo pickups\nand full ammo." },
    { "Treasure LED", &treasureLed, 0, "White light for treasure\nand all treasure found." }
};
static TogRow ledTog[6] = {
    { "Hit LED", &hitLed, NULL, NULL, "Red light when you are hit." },
    { "Secret LED", &secretLed, NULL, NULL, "Purple pulse when a secret wall opens." },
    { "Shooting LED", &shootLed, NULL, NULL, "Yellow flash when you fire." },
    { "Health LED", &healthLed, NULL, NULL, "Green light for health pickups\nand full health." },
    { "Ammo LED", &ammoLed, NULL, NULL, "Blue light for ammo pickups\nand full ammo." },
    { "Treasure LED", &treasureLed, NULL, NULL, "White light for treasure\nand all treasure found." }
};
static OptRow dimRows[2] = {
    { "Touch Screen Dimming", NULL, 1, "How dim the touch screen is.\nPress A to step through the levels." },
    { "Dim Only After", NULL, 2, "Dim only from this hour until 9 AM\n(3DS clock). Off = always dim." }
};

// a value, right-aligned inside the dark red box of the settings menus
static void PrintRight (const char *txt, int y)
{
    word w = 0, h = 0;
    fontnumber = 0;
    VW_MeasurePropString (txt, &w, &h);
    PrintX = SM_X - 8 + SM_W - 10 - w;
    PrintY = y;
    US_Print (txt);
}

static void
DrawOptMenu (const char *title, OptRow *rows, int n, CP_iteminfo &it, CP_itemtype *items)
{
    ClearMScreen ();

    const int box = 50;
    it.x = SM_X - 6;
    it.indent = 28;
    it.y = box + 3;
    DrawWindow (SM_X - 8, box, SM_W, n * 13 + 6, BKGDCOLOR);

    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = box - 14;
    US_CPrint (title);

    DrawMenu (&it, items);

    {
        const char *dl[8];
        for (int i = 0; i < n; i++)
            dl[i] = rows[i].desc;
        SetDescs (dl, n, SM_X - 8, box + n * 13 + 10, SM_W);
    }

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    for (int i = 0; i < n; i++)
    {
        char v[16];
        if (rows[i].kind == 1)
            snprintf (v, sizeof (v), "%d%%", dimPct[touchDimIdx]);
        else if (rows[i].kind == 2)
        {
            if (!dimAfter)
                snprintf (v, sizeof (v), "Off");
            else
                snprintf (v, sizeof (v), "%d %s", dimAfter == 8 ? 12 : dimAfter + 4, dimAfter == 8 ? "AM" : "PM");
        }
        else
            snprintf (v, sizeof (v), "%s", *rows[i].flag ? "On" : "Off");
        PrintRight (v, it.y + i * 13);
    }

    DrawMenuGun (&it);
    VW_UpdateScreen ();
}

static void
RunOptMenu (const char *title, OptRow *rows, int n)
{
    static CP_itemtype items[8];
    CP_iteminfo it = { SM_X, SM_Y1, n, 0, 52 };
    for (int i = 0; i < n; i++)
    {
        items[i].active = 1;
        snprintf (items[i].string, sizeof (items[i].string), "%s", rows[i].label);
        items[i].routine = NULL;
    }

    int which;
    DrawOptMenu (title, rows, n, it, items);
    WaitKeyUp ();
    do
    {
        which = HandleMenu (&it, items, DescRoutine);
        if (which >= 0 && which < n)
        {
            if (rows[which].kind == 1)
            {
                touchDimIdx = (touchDimIdx + 1) % NUMDIM;
                bottomDirty = false;            // draw the touch screen again with the new brightness
            }
            else if (rows[which].kind == 2)
                dimAfter = (dimAfter + 1) % 9;  // Off, 5 PM ... 11 PM, 12 AM
            else
                *rows[which].flag = !*rows[which].flag;
            DrawOptMenu (title, rows, n, it, items);
            WaitPadRelease ();                  // one press = one click, even if the button is held
        }
    }
    while (which >= 0);
}

// ---- the On / Off screen: a list of settings, each one row with an Off button on the left and an On button on the right
#define TG_RH    24                         // row height
#define TG_BY    34                         // top of the list box
#define TG_BW    52                         // button width
static bool TogGet (TogRow &r) { return r.flag ? *r.flag : r.get (); }
static void TogSet (TogRow &r, bool v) { if (r.flag) *r.flag = v; else r.set (v); }
static void TogSetUI (TogRow &r, bool v) { TogSet (r, v); ShootSnd (); }      // every flip clicks

static void DrawToggleMenu (const char *title, TogRow *rows, int n, int cur)
{
    ClearMScreen ();
    const int boxX = SM_X - 8, boxW = SM_W;

    DrawWindow (boxX, TG_BY, boxW, n * TG_RH + 6, BKGDCOLOR);
    fontnumber = 1;                                 // a bigger title, in the middle between the top of the screen and the box
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = (TG_BY - 13) / 2;
    US_CPrint (title);
    fontnumber = 0;

    for (int i = 0; i < n; i++)
    {
        const int ry = TG_BY + 3 + i * TG_RH;
        if (i == cur)
            VWB_DrawPic (boxX + 2, ry + 3, C_CURSOR1PIC);
        fontnumber = 0;
        SETFONTCOLOR (i == cur ? HIGHLIGHT : TEXTCOLOR, BKGDCOLOR);
        PrintX = boxX + 30;
        PrintY = ry + 6;
        US_Print (rows[i].label);

        const bool on = TogGet (rows[i]);
        {
            // ONE switch (the original pictures): grey = Off, yellow = On
            const int pic = on ? C_SELECTEDPIC : C_NOTSELECTEDPIC;
            const int ph = pictable[pic - STARTPICS].height, pw = pictable[pic - STARTPICS].width;
            VWB_DrawPic (boxX + boxW - pw - 16, ry + (TG_RH - ph) / 2, pic);
        }
    }

    // the description of the row the cursor is on
    DrawWindow (boxX, TG_BY + n * TG_RH + 10, boxW, 32, BKGDCOLOR);
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    WindowX = boxX + 6;
    WindowW = boxW - 12;
    PrintX = WindowX;
    PrintY = TG_BY + n * TG_RH + 15;
    if (rows[cur].desc)
        US_Print (rows[cur].desc);
    VW_UpdateScreen ();
}

static void
RunToggleMenu (const char *title, TogRow *rows, int n, bool fadeIn)
{
    const int boxX = SM_X - 8, boxW = SM_W;
    const int swPw = pictable[C_SELECTEDPIC - STARTPICS].width;
    const int swX = boxX + boxW - swPw - 16 - 24;   // only the switch picture itself (a little margin) flips the setting
    const int swX2 = boxX + boxW - 16 + 24;
    int cur = 0, exit = 0;
    int cur0 = 0; (void) cur0;
    ControlInfo ci;

    SD_StopSound ();
    DrawToggleMenu (title, rows, n, cur);
    if (fadeIn)
        MenuFadeIn ();
    WaitKeyUp ();
    hidScanInput ();
    bool touchWas = (hidKeysHeld () & KEY_TOUCH) != 0;     // a finger already down does not press anything

    do
    {
        SDL_Delay (5);
        CheckPause ();
        ReadAnyControl (&ci);
        bool redraw = false;

        // touch: a new touch on a row selects it; a new touch on that row's switch flips it right away
        hidScanInput ();
        const bool touching = (hidKeysHeld () & KEY_TOUCH) != 0;
        if (touching)
        {
            touchPosition tp;
            hidTouchRead (&tp);
            const int mx = (int) tp.px + 40, my = (int) tp.py - 14;      // (the menu is drawn 14 pixels lower on the touch screen)
            int hit = -1;
            for (int i = 0; i < n; i++)
            {
                const int ry = TG_BY + 3 + i * TG_RH;
                if (my >= ry && my < ry + TG_RH && mx >= boxX && mx < boxX + boxW)
                    hit = i;
            }
            if (hit >= 0)
            {
                if (!touchWas && mx >= swX && mx < swX2)
                {
                    cur = hit;
                    TogSetUI (rows[hit], !TogGet (rows[hit]));
                    redraw = true;
                }
                else if (hit != cur)
                {
                    cur = hit;
                    redraw = true;
                }
            }
        }
        touchWas = touching;

        switch (ci.dir)
        {
            case dir_North:
                cur = (cur + n - 1) % n;
                redraw = true;
                SD_PlaySound (MOVEGUN2SND);     // the gun sound, as in the other menus
                TicDelay (20);
                break;
            case dir_South:
                cur = (cur + 1) % n;
                redraw = true;
                SD_PlaySound (MOVEGUN2SND);
                TicDelay (20);
                break;
            case dir_West:
                TogSetUI (rows[cur], false);
                redraw = true;
                TicDelay (20);
                break;
            case dir_East:
                TogSetUI (rows[cur], true);
                redraw = true;
                TicDelay (20);
                break;
            default:
                break;
        }

        if (ci.button0 || Keyboard[sc_Space] || Keyboard[sc_Enter])
        {
            TogSetUI (rows[cur], !TogGet (rows[cur]));
            redraw = true;
            WaitPadRelease ();                  // one press = one click, even if the button is held
        }
        if (ci.button1 && !Keyboard[sc_Alt])
        {
            SD_PlaySound (ESCPRESSEDSND);
            exit = 1;
        }

        if (redraw)
            DrawToggleMenu (title, rows, n, cur);
    }
    while (!exit);

    WaitPadRelease ();                      // the B that closed this screen must not close the next one too
    IN_ProcessEvents ();
    IN_ClearKeysDown ();
    if (fadeIn)
        MenuFadeOut ();
}

// ---- Customise Hints: Picture Hint (On/Off) and Sound Hint (Off / Same Room / Vague / Very Vague)
static CP_iteminfo CustItems = { SM_X, 50, 2, 0, 52 };
static CP_itemtype CustMenu[2] = {
    {1, "Tile Hint", 0},
    {1, "Sound Hint", 0}
};

static int CustSound (void)
{
    return cOn ? cWhen + 1 : 0;
}

static void DrawCust (void)
{
    ClearMScreen ();

    const int box = 50;
    CustItems.x = SM_X - 6;
    CustItems.indent = 28;
    CustItems.y = box + 3;

    DrawWindow (SM_X - 8, box, SM_W, 2 * 13 + 6, BKGDCOLOR);
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = box - 14;
    US_CPrint ("Customise Hints");

    DrawMenu (&CustItems, CustMenu);

    static const char *const sd[4] = {
        "No sounds. Only your eyes\nand your patience.",
        "A ping plays while a secret is in\nyour room. Easy to follow.",
        "A ping may come from near you.\nDon't rush. It takes a moment.",
        "A faint ping from somewhere around\nyou. Be patient and careful."
    };
    const char *dl[2];
    dl[0] = "Secret walls look a little different.\nLook closely. SELECT: preview.";
    dl[1] = sd[CustSound ()];
    SetDescs (dl, 2, SM_X - 8, box + 2 * 13 + 10, SM_W);

    static const char *const soundN[4] = { "Off", "Same Room", "Wide Radius", "Very Wide Radius" };
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = SM_X + 170;
    PrintY = CustItems.y;
    US_Print (cVisual ? "On" : "Off");
    PrintX = SM_X + 170;
    PrintY = CustItems.y + 13;
    US_Print (soundN[CustSound ()]);

    DrawMenuGun (&CustItems);
    VW_UpdateScreen ();
}

static void RunCustomHints (void)
{
    int which;

    CustItems.curpos = 0;
    if (!customInit)
        CustomFromActive ();            // first visit: start from the hints that are on now
    DrawCust ();
    WaitKeyUp ();
    do
    {
        which = HandleMenu (&CustItems, CustMenu, DescRoutine);
        if (which == 100)               // SELECT on Picture Hint: preview of every wall picture and its alt
        {
            TintGallery ();
            DrawCust ();
            WaitPadRelease ();
        }
        else if (which == 0 || which == 1)
        {
            if (which == 0)
                cVisual = !cVisual;
            else
            {
                const int snd = (CustSound () + 1) % 4;
                cOn = snd > 0;
                if (snd > 0)
                    cWhen = snd - 1;
            }
            ApplyHintPreset (6);        // any change switches to Custom (the other presets are untouched)
            DrawCust ();
            WaitPadRelease ();
        }
    }
    while (which >= 0);
}

// ---- main menu: Game. Left: Load Game, New Game (Save Game when no game). Right: the save slots.
#define GLX     48
#define GLW     100
#define GRX     152
#define GRW     200
#define GBOX    50
#define SLOT_X  (GRX + 28)
#define SLOT_Y  (GBOX + 5)

static CP_iteminfo GameItems = { GLX + 2, GBOX + 3, 2, 0, 24 };
static CP_iteminfo SlotItems = { GRX + 4, SLOT_Y, 6, 0, 24 };
static CP_itemtype GameMenuRows[2] = {
    {1, "Load Game", 0},
    {1, "New Game", 0}
};
static int slotLast = 0;

static void PrintSlot (int w, int color)
{
    SETFONTCOLOR (color, BKGDCOLOR);
    DrawOutline (SLOT_X, SLOT_Y + w * 13, GRW - 28 - 8, 11, color, color);
    PrintX = SLOT_X + 2;
    PrintY = SLOT_Y + w * 13 + 1;
    fontnumber = 0;
    if (SaveGamesAvail[w])
        US_Print (SaveGameNames[w]);
    else
        US_Print ("      - " STR_EMPTY " -");
}

static void TrackSlot (int w)
{
    PrintSlot (slotLast, TEXTCOLOR);
    PrintSlot (w, HIGHLIGHT);
    slotLast = w;
}

// slotMode 0: the left list is in use and the slots are greyed; 1: the slots are active
static void DrawGameMenu (int slotMode)
{
    ClearMScreen ();

    // in a running game: New Game is here (Save Game is on the main menu); otherwise this row is the greyed Save Game
    strcpy (GameMenuRows[1].string, ingame ? "New Game" : "Save Game");
    GameMenuRows[1].active = ingame ? 1 : 0;

    DrawWindow (GLX, GBOX, GLW, 2 * 13 + 6, BKGDCOLOR);
    DrawWindow (GRX, GBOX, GRW, 10 * 13 + 10, BKGDCOLOR);

    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = GBOX - 14;
    US_CPrint ("Game");

    DrawMenu (&GameItems, GameMenuRows);

    {
        // on the left list: saved games are a little dimmer than when the slots are active, empty ones dimmer still
        static int mid = -1;
        if (mid < 0)
        {
            int best = 1 << 30;
            for (int j = 0; j < 256; j++)
            {
                const int dr = (gamepal[TEXTCOLOR].r * 6 + gamepal[BKGDCOLOR].r * 4) / 10 - gamepal[j].r;
                const int dg = (gamepal[TEXTCOLOR].g * 6 + gamepal[BKGDCOLOR].g * 4) / 10 - gamepal[j].g;
                const int db = (gamepal[TEXTCOLOR].b * 6 + gamepal[BKGDCOLOR].b * 4) / 10 - gamepal[j].b;
                const int d = dr * dr + dg * dg + db * db;
                if (d < best) { best = d; mid = j; }
            }
        }
        for (int i = 0; i < SlotItems.amount; i++)
            PrintSlot (i, slotMode ? TEXTCOLOR : (SaveGamesAvail[i] ? mid : DEACTIVE));
    }


    if (slotMode)
        PrintSlot (SlotItems.curpos, HIGHLIGHT);
    slotLast = SlotItems.curpos;
    fontnumber = 0;

    DrawMenuGun (slotMode ? &SlotItems : &GameItems);
    VW_UpdateScreen ();
}

void DrawLSAction (int which);
// pick a slot to load; returns 1 when a game was loaded
static int RunLoadSlots (void)
{
    FILE *file;
    char name[13];
    char loadpath[300];
    int which;

    DrawGameMenu (1);
    do
    {
        which = HandleMenu (&SlotItems, &LSMenu[0], TrackSlot);
        if (which >= 0 && SaveGamesAvail[which])
        {
            ShootSnd ();
            strcpy (name, SaveName);
            name[7] = SlotChar (which);
            if (configdir[0])
                snprintf (loadpath, sizeof (loadpath), "%s/%s", configdir, name);
            else
                strcpy (loadpath, name);

            file = fopen (loadpath, "rb");
            if (!file)
                continue;
            fseek (file, 32, SEEK_SET);

            DrawLSAction (0);
            loadedgame = true;
            strcpy (activeGameName, SaveGameNames[which]);
            LoadTheGame (file, 96 + 8, 80 + 5);
            fclose (file);

            StartGame = 1;
            ShootSnd ();
            MenuFadeOut ();
            return 1;
        }
    }
    while (which >= 0);
    return 0;
}

int
CP_GameMenu (int)
{
    int which;

    GameItems.curpos = 0;
    SlotItems.curpos = 0;
    DrawGameMenu (0);
    MenuFadeIn ();
    WaitKeyUp ();
    do
    {
        which = HandleMenu (&GameItems, GameMenuRows, NULL);
        if (which >= 0 && GameMenuRows[which].active)
        {
            if (which == 0)
            {
                WaitPadRelease ();
                if (RunLoadSlots ())
                    return 0;           // a game was loaded: leave the menus
                DrawGameMenu (0);
                WaitPadRelease ();
            }
            else
            {
                CP_NewGame (0);
                if (StartGame)
                    return 0;           // a game was started or ended: leave the menus
                DrawGameMenu (0);
                MenuFadeIn ();
                WaitPadRelease ();
            }
        }
    }
    while (which >= 0);

    MenuFadeOut ();
    return 0;
}

// ---- More Options > Performance: three experimental switches
static CP_itemtype PerfMenuRows[3] = {
    {1, "No V-Sync", 0},
    {1, "Light Music", 0},
    {1, "Slow Map", 0}
};
static CP_iteminfo PerfItems = { SM_X, 60, 3, 0, 24 };
static void DescRoutine (int w);
static void SetDescs (const char *const *list, int n, int x, int y, int w);

static void DrawPerfMenu (void)
{
    ClearMScreen ();
    rowPadNow = LP_PAD;
    const int top = 40;
    PerfItems.x = SM_X - 6;
    PerfItems.indent = 28;
    PerfItems.y = top + 3;
    DrawWindow (SM_X - 8, top, SM_W, 3 * LP_PITCH + 6, BKGDCOLOR);
    fontnumber = 0;
    SETFONTCOLOR (READHCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = 12;
    US_CPrint ("Performance");
    DrawMenu (&PerfItems, PerfMenuRows);
    static const char *const pd[3] = {
        "Do not wait for the screen.\nFaster, but the picture may tear.",
        "Simpler music and sound synth,\nso the game gets more time.",
        "Redraw the touch screen map\nless often."
    };
    SetDescs (pd, 3, SM_X - 8, top + 3 * LP_PITCH + 10, SM_W);
    const bool on[3] = { perfNoVsync, perfLightMusic, perfSlowMap };
    for (int i = 0; i < 3; i++)
    {
        const int pic = on[i] ? C_SELECTEDPIC : C_NOTSELECTEDPIC;
        const int ph = pictable[pic - STARTPICS].height, pw = pictable[pic - STARTPICS].width;
        VWB_DrawPic (SM_X - 8 + SM_W - pw - 10, PerfItems.y + i * LP_PITCH + (13 - ph) / 2, pic);
    }
    DrawMenuGun (&PerfItems);
    VW_UpdateScreen ();
}

static void RunPerfMenu (void)
{
    int which;
    DrawPerfMenu ();
    WaitKeyUp ();
    do
    {
        which = HandleMenu (&PerfItems, PerfMenuRows, DescRoutine);
        if (which >= 0)
        {
            if (which == 0)
                perfNoVsync = !perfNoVsync;
            else if (which == 1)
                SD_SetLightMusic (!perfLightMusic);
            else
                perfSlowMap = !perfSlowMap;
            ShootSnd ();
            WaitPadRelease ();
            DrawPerfMenu ();
        }
    }
    while (which >= 0);
}

int
CP_WallPress (int)
{
    int which;

    DrawWallMenu ();
    MenuFadeIn ();
    WaitKeyUp ();

    do
    {
        which = HandleMenu (&WallItems, &WallMenu[0], DescRoutine);
        if (which == 0)
        {
            RunToggleMenu ("LED Options", ledTog, 6, false);
            DrawWallMenu ();
            WaitPadRelease ();
        }
        else if (which == 1)
        {
            RunOptMenu ("Touch Screen Dimming", dimRows, 2);
            DrawWallMenu ();
            WaitPadRelease ();
        }
        else if (which == 2)            // Change View (its own screen, then back here)
        {
            WaitPadRelease ();
            CP_ChangeView (0);
            DrawWallMenu ();
            MenuFadeIn ();
            WaitPadRelease ();
        }
        else if (which == 3)            // the switch
        {
            checkOnBoot = !checkOnBoot;
            ShootSnd ();
            WaitPadRelease ();
            DrawWallMenu ();
        }
        else if (which == 4)
        {
            RunPerfMenu ();
            DrawWallMenu ();
            WaitPadRelease ();
        }
        else if (which == 5)            // Stereo 3D: Simple / Full
        {
            stereoFull = !stereoFull;
            ShootSnd ();
            WaitPadRelease ();
            DrawWallMenu ();
        }
    }
    while (which >= 0);

    MenuFadeOut ();
    return 0;
}

void
DrawWallMenu (void)
{
    ClearMScreen ();
    rowPadNow = LP_PAD;                     // roomier rows

    // one box: two sub menus (LED Options, Touch Screen Dimming), then the hints and the map
    const int box1 = 36;
    WallItems.x = SM_X - 6;
    WallItems.indent = 28;
    WallItems.y = box1 + 3;

    DrawWindow (SM_X - 8, box1, SM_W, 6 * LP_PITCH + 6, BKGDCOLOR);

    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = box1 - 14;
    US_CPrint ("More Options");

    DrawMenu (&WallItems, &WallMenu[0]);

    {
        const char *wd[6] = {
            "Choose which events light the\nnotification LED.",
            "Dim the touch screen, and choose\nwhen the dimming starts.",
            "Make the game screen bigger\nor smaller.",
            "Look for a new version each time\nthe app starts (needs Wi-Fi).",
            "Experimental switches to make the\ngame faster (for the Old 3DS).",
            "Full: walls and enemies get depth\n(experimental, may run slower)."
        };
        SetDescs (wd, 6, SM_X - 8, box1 + 6 * LP_PITCH + 10, SM_W);
    }

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    static const char *const delayN[5] = { "Off", "5 secs", "1 min", "2 mins", "Exit" };
    (void) delayN;
    const char *vals[3] = { ">", ">", ">" };
    for (int i = 0; i < 3; i++)
    {
        PrintRight (vals[i], WallItems.y + i * LP_PITCH);
    }
    {                                       // the switch: grey = Off, yellow = On
        const int pic = checkOnBoot ? C_SELECTEDPIC : C_NOTSELECTEDPIC;
        const int ph = pictable[pic - STARTPICS].height, pw = pictable[pic - STARTPICS].width;
        VWB_DrawPic (SM_X - 8 + SM_W - pw - 10, WallItems.y + 3 * LP_PITCH + (13 - ph) / 2, pic);
    }

    PrintRight (">", WallItems.y + 4 * LP_PITCH);
    PrintRight (stereoFull ? "Full" : "Simple", WallItems.y + 5 * LP_PITCH);
    DrawMenuGun (&WallItems);
    VW_UpdateScreen ();
}

//
// DRAW LOAD/SAVE IN PROGRESS
//
void
DrawLSAction (int which)
{
#define LSA_X   96
#define LSA_Y   80
#define LSA_W   130
#define LSA_H   42

    DrawWindow (LSA_X, LSA_Y, LSA_W, LSA_H, TEXTCOLOR);
    DrawOutline (LSA_X, LSA_Y, LSA_W, LSA_H, 0, HIGHLIGHT);
    VWB_DrawPic (LSA_X + 8, LSA_Y + 5, C_DISKLOADING1PIC);

    fontnumber = 1;
    SETFONTCOLOR (0, TEXTCOLOR);
    PrintX = LSA_X + 46;
    PrintY = LSA_Y + 13;

    if (!which)
        US_Print (STR_LOADING "...");
    else
        US_Print (STR_SAVING "...");

    VW_UpdateScreen ();
}


////////////////////////////////////////////////////////////////////
//
// LOAD SAVED GAMES
//
////////////////////////////////////////////////////////////////////
int
CP_LoadGame (int quick)
{
    FILE *file;
    int which, exit = 0;
    char name[13];
    char loadpath[300];

    strcpy (name, SaveName);

    //
    // QUICKLOAD?
    //
    if (quick)
    {
        which = lsOrder[lsScroll + LSItems.curpos];

        if (SaveGamesAvail[which])
        {
            name[7] = SlotChar (which);

#ifdef _arch_dreamcast
            DC_LoadFromVMU(name);
#endif

            if(configdir[0])
                snprintf(loadpath, sizeof(loadpath), "%s/%s", configdir, name);
            else
                strcpy(loadpath, name);

            file = fopen (loadpath, "rb");
            fseek (file, 32, SEEK_SET);
            loadedgame = true;
            strcpy (activeGameName, SaveGameNames[which]);
            LoadTheGame (file, 0, 0);
            loadedgame = false;
            fclose (file);

            DrawFace ();
            DrawHealth ();
            DrawLives ();
            DrawLevel ();
            DrawAmmo ();
            DrawKeys ();
            DrawWeapon ();
            DrawScore ();
            ContinueMusic (lastgamemusicoffset);
            return 1;
        }
    }


#ifdef SPEAR
    UnCacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
    CacheLump (LOADSAVE_LUMP_START, LOADSAVE_LUMP_END);
#endif

    LSSort ();
    lsScroll = 0;
    LSItems.curpos = 0;
    DrawLoadSaveScreen (0);

    do
    {
        which = HandleMenu (&LSItems, &LSMenu[0], TrackWhichGame);
        if (which >= 0)
            which = lsOrder[lsScroll + which];      // screen row -> save slot
        if (which >= 0 && SaveGamesAvail[which])
        {
            ShootSnd ();
            name[7] = SlotChar (which);

#ifdef _arch_dreamcast
            DC_LoadFromVMU(name);
#endif

            if(configdir[0])
                snprintf(loadpath, sizeof(loadpath), "%s/%s", configdir, name);
            else
                strcpy(loadpath, name);

            file = fopen (loadpath, "rb");
            fseek (file, 32, SEEK_SET);

            DrawLSAction (0);
            loadedgame = true;
            strcpy (activeGameName, SaveGameNames[which]);

            LoadTheGame (file, 96 + 8, 80 + 5);
            fclose (file);

            StartGame = 1;
            ShootSnd ();
            //
            // CHANGE "READ THIS!" TO NORMAL COLOR
            //

#ifndef SPEAR
#ifndef GOODTIMES
            MainMenu[readthis].active = 1;
#endif
#endif

            exit = 1;
            break;
        }

    }
    while (which >= 0);

    MenuFadeOut ();

#ifdef SPEAR
    UnCacheLump (LOADSAVE_LUMP_START, LOADSAVE_LUMP_END);
    CacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
#endif

    return exit;
}


///////////////////////////////////
//
// HIGHLIGHT CURRENT SELECTED ENTRY
//
void
TrackWhichGame (int w)
{
    static int lastgameon = 0;

    PrintLSEntry (lastgameon, TEXTCOLOR);
    PrintLSEntry (w, HIGHLIGHT);

    lastgameon = w;
}


// A save's 32 byte name field: the name (at most 22 letters), then A5 5A, the time, episode and floor.
// A high score's name field has A5 5A and the time in its last 6 bytes. The files stay the same size.
static void PutStamp (char *at, uint32_t when)
{
    at[0] = (char) 0xA5;
    at[1] = 0x5A;
    memcpy (at + 2, &when, 4);
}
static uint32_t TakeStamp (const char *at)
{
    uint32_t when = 0;
    if ((byte) at[0] == 0xA5 && at[1] == 0x5A)
        memcpy (&when, at + 2, 4);
    return when;
}
void SetScoreStamp (char *name) { PutStamp (name + MaxHighName + 1 - 6, (uint32_t) time (NULL)); }
uint32_t GetScoreStamp (const char *name) { return TakeStamp (name + MaxHighName + 1 - 6); }

static const char *const stampMonths[12] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };

void MakeStamp (uint32_t when, char *out)       // out: 24 bytes
{
    out[0] = 0;
    if (!when) return;
    const time_t t = (time_t) when;
    const struct tm *tm = localtime (&t);
    const int hour = tm->tm_hour % 12 ? tm->tm_hour % 12 : 12;
    snprintf (out, 24, "%d.%02d%s %d %s %02d", hour, tm->tm_min, tm->tm_hour < 12 ? "AM" : "PM",
              tm->tm_mday, stampMonths[tm->tm_mon % 12], tm->tm_year % 100);
}

void FitText (const char *in, int maxW, char *out, int size)
{
    snprintf (out, size, "%s", in);
    word w, h;
    for (int n = (int) strlen (out); n > 0; n--)
    {
        VW_MeasurePropString (out, &w, &h);
        if ((int) w <= maxW) break;
        out[n - 1] = 0;
    }
}

// the 32 byte name field written at the start of a save, and the same details remembered for the list
static void StampSave (int which, const char *name, char field[32])
{
    memset (field, 0, 32);
    strncpy (field, name, 22);
    SaveGameWhen[which] = (uint32_t) time (NULL);
    SaveGameEp[which] = gamestate.episode;
    SaveGameMap[which] = gamestate.mapon;
    PutStamp (field + 23, SaveGameWhen[which]);
    field[29] = (char) gamestate.episode;
    field[30] = (char) gamestate.mapon;
}

// Name for a new save slot or high score: the 3DS owner's name (the time is kept separately)
void MakeSaveName (char *out)
{
    static char owner[16] = "";
    static bool tried = false;
    if (!tried)
    {
        tried = true;
        u16 raw[16] = { 0 };
        if (R_SUCCEEDED (cfguInit ()))
        {
            if (R_SUCCEEDED (CFGU_GetConfigInfoBlk2 (0x1C, 0xA0000, raw)))
            {
                int n = 0;
                for (int i = 0; i < 10 && raw[i]; i++)
                    owner[n++] = raw[i] < 128 ? (char) raw[i] : '?';
                owner[n] = 0;
            }
            cfguExit ();
        }
    }

    snprintf (out, 32, "%s", owner[0] ? owner : "Player");
}

// The 3DS keyboard, with the automatic name already typed in (it can be deleted and replaced).
// false = cancelled, and the name is left as it was.
bool AskName (char *name, const char *title)
{
    const int MAXCHARS = 22;                // what fits in the save and high score lists
    char typed[128] = "";

    WaitPadRelease ();                      // the A that got here must not press a key

    SwkbdState kbd;
    swkbdInit (&kbd, SWKBD_TYPE_WESTERN, 2, MAXCHARS);
    swkbdSetHintText (&kbd, title);
    swkbdSetInitialText (&kbd, name);
    swkbdSetValidation (&kbd, SWKBD_NOTEMPTY_NOTBLANK, 0, 0);
    const bool ok = swkbdInputText (&kbd, typed, sizeof (typed)) == SWKBD_BUTTON_RIGHT;

    CheckSystemClose ();
    WaitPadRelease ();
    IN_ClearKeysDown ();
    if (!ok)
        return false;

    int n = 0;                              // the game's font only has plain letters, numbers and signs
    for (const unsigned char *p = (const unsigned char *) typed; *p && n < MAXCHARS; p++)
        if (*p >= 32 && *p < 127)
            name[n++] = (char) *p;
        else if ((*p & 0xC0) != 0x80)
            name[n++] = '?';
    name[n] = 0;
    return true;
}


////////////////////////////
//
// DRAW THE LOAD/SAVE SCREEN
//
void
DrawLoadSaveScreen (int loadsave)
{
#define DISKX   100
#define DISKY   0

    int i;


    ClearMScreen ();
    rowPadNow = LS_PITCH - 13;              // tall slots, set apart
    rowFontNow = 0;
    fontnumber = 1;
    lsmY = 68;
    LSItems.y = lsmY;
    DrawStripes (10);
    if (!loadsave)
        VWB_DrawPic (PicCenterX (C_LOADGAMEPIC), 0, C_LOADGAMEPIC);
    else
        VWB_DrawPic (PicCenterX (C_SAVEGAMEPIC), 0, C_SAVEGAMEPIC);
    DrawMenuPrompts (LSM_X - 10, LSM_TOP, LSM_W, LSM_H);
    DrawWindow (LSM_X - 10, LSM_TOP, LSM_W, LSM_H, BKGDCOLOR);      // (over the foot of the title picture)

    for (i = 0; i < LS_SLOTS; i++)
        PrintLSEntry (i, TEXTCOLOR);
    DrawLSArrows ();

    DrawMenu (&LSItems, &LSMenu[0]);
    VW_UpdateScreen ();
    MenuFadeIn ();
    WaitKeyUp ();
}


///////////////////////////////////////////
//
// PRINT LOAD/SAVE GAME ENTRY W/BOX OUTLINE
//
void
PrintLSEntry (int w, int color)
{
    const int left = LSM_X + LSItems.indent, wide = LSM_W - LSItems.indent - 12 - LS_ARROWW;
    const int slot = lsOrder[lsScroll + w];             // w is the row on the screen
    const int top = LS_TOP (w), line = top + (LS_RECT - 10) / 2;
    SETFONTCOLOR (color, BKGDCOLOR);
    DrawOutline (left, top, wide, LS_RECT, color, color);
    fontnumber = 0;

    if (!SaveGamesAvail[slot])
    {
        PrintX = left + 8;
        PrintY = line;
        US_Print ("      - " STR_EMPTY " -");
        fontnumber = 1;
        return;
    }

    // name, episode picture, episode and floor, then the time over the date
    word sw, lw, th;
    VW_MeasurePropString ("30 Sep 26", &sw, &th);
    VW_MeasurePropString ("E6 - L10", &lw, &th);
    const int right = left + wide - 8;
    const int levelX = right - sw - 10 - lw, picX = levelX - 6 - 40;
    char text[32];

    FitText (SaveGameNames[slot], picX - 8 - (left + 8), text, sizeof (text));
    PrintX = left + 8;
    PrintY = line;
    US_Print (text);

    if (SaveGameEp[slot] >= 0)
    {
        // the episode thumbnail, a little smaller (40 x 20) so it has room inside the slot
        const int chunk = C_EPISODE1PIC + SaveGameEp[slot];
        CA_CacheGrChunk (chunk);
        const byte *src = grsegs[chunk];
        const int pw = pictable[chunk - STARTPICS].width, ph = pictable[chunk - STARTPICS].height;
        byte *buf = VL_LockSurface (curSurface);
        if (buf && src)
            for (int y = 0; y < 20; y++)
                for (int x = 0; x < 40; x++)
                {
                    const int sx = x * pw / 40, sy = y * ph / 20;
                    buf[(top + 2 + y) * curPitch + picX + x] =
                        src[sy * (pw >> 2) + (sx >> 2) + (sx & 3) * (pw >> 2) * ph];
                }
        if (buf)
            VL_UnlockSurface (curSurface);

        snprintf (text, sizeof (text), "E%d - L%d", SaveGameEp[slot] + 1, SaveGameMap[slot] + 1);
        PrintX = levelX;
        PrintY = line;
        US_Print (text);
    }

    MakeStamp (SaveGameWhen[slot], text);
    char *date = strchr (text, ' ');
    if (date)
    {
        *date++ = 0;
        word dw;
        VW_MeasurePropString (text, &dw, &th);
        PrintX = right - dw;
        PrintY = top + 2;
        US_Print (text);
        VW_MeasurePropString (date, &dw, &th);
        PrintX = right - dw;
        PrintY = top + LS_RECT - 11;
        US_Print (date);
    }

    fontnumber = 1;
}

// empty a slot's rectangle before its text changes
static void ClearLSEntry (int w)
{
    VWB_Bar (LSM_X + LSItems.indent + 1, LS_TOP (w) + 1, LSM_W - LSItems.indent - 13 - LS_ARROWW, LS_RECT - 1, BKGDCOLOR);
}

// newest save first, then the older ones, then the empty slots
static void LSSort (void)
{
    int n = 0;
    for (int i = 0; i < LS_MAX; i++)
        if (SaveGamesAvail[i])
        {
            int at = n++;
            while (at > 0 && SaveGameWhen[lsOrder[at - 1]] < SaveGameWhen[i])
            {
                lsOrder[at] = lsOrder[at - 1];
                at--;
            }
            lsOrder[at] = i;
        }
    for (int i = 0; i < LS_MAX; i++)
        if (!SaveGamesAvail[i])
            lsOrder[n++] = i;
}

// the up and down arrows beside the list (greyed when there is nothing more that way)
static void DrawLSArrows (void)
{
    const int cx = LSM_X - 10 + LSM_W - 15;
    const int upY = LS_TOP (0) + 6, downY = LS_TOP (LS_SLOTS - 1) + LS_RECT - 7;
    for (int i = 0; i < 8; i++)
    {
        VWB_Hlin (cx - i, cx + i, upY + i, lsScroll > 0 ? HIGHLIGHT : DEACTIVE);
        VWB_Hlin (cx - i, cx + i, downY - i, lsScroll < LS_MAX - LS_SLOTS ? HIGHLIGHT : DEACTIVE);
    }
}

static void LSRedrawRows (int lit)
{
    for (int r = 0; r < LS_SLOTS; r++)
    {
        ClearLSEntry (r);
        PrintLSEntry (r, r == lit ? HIGHLIGHT : TEXTCOLOR);
    }
    DrawLSArrows ();
    VW_UpdateScreen ();
}

////////////////////////////////////////////////////////////////////
//
// SAVE CURRENT GAME
//
////////////////////////////////////////////////////////////////////
int
CP_SaveGame (int quick)
{
    int which, exit = 0;
    FILE *file;
    char name[13];
    char savepath[300];
    char input[32];

    strcpy (name, SaveName);

    //
    // QUICKSAVE?
    //
    if (quick)
    {
        which = lsOrder[lsScroll + LSItems.curpos];

        if (SaveGamesAvail[which])
        {
            name[7] = SlotChar (which);

            if(configdir[0])
                snprintf(savepath, sizeof(savepath), "%s/%s", configdir, name);
            else
                strcpy(savepath, name);

            unlink (savepath);
            file = fopen (savepath, "wb");

            strcpy (input, &SaveGameNames[which][0]);
            strcpy (activeGameName, input);

            char field[32];
            StampSave (which, input, field);
            fwrite (field, 1, 32, file);
            fseek (file, 32, SEEK_SET);
            SaveTheGame (file, 0, 0);
            fclose (file);

#ifdef _arch_dreamcast
            DC_SaveToVMU(name, input);
#endif

            return 1;
        }
    }


#ifdef SPEAR
    UnCacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
    CacheLump (LOADSAVE_LUMP_START, LOADSAVE_LUMP_END);
#endif

    LSSort ();
    lsScroll = 0;
    LSItems.curpos = 0;
    DrawLoadSaveScreen (1);

    do
    {
        which = HandleMenu (&LSItems, &LSMenu[0], TrackWhichGame);
        if (which >= 0)
        {
            const int row = which;                  // where it is on the screen
            which = lsOrder[lsScroll + row];        // the save slot shown there
            //
            // OVERWRITE EXISTING SAVEGAME?
            //
            if (SaveGamesAvail[which])
            {
#ifdef JAPAN
                if (!GetYorN (7, 8, C_JAPSAVEOVERPIC))
#else
                if (!Confirm (GAMESVD))
#endif
                {
                    DrawLoadSaveScreen (1);
                    continue;
                }
                else
                {
                    DrawLoadSaveScreen (1);
                    PrintLSEntry (row, HIGHLIGHT);
                    VW_UpdateScreen ();
                }
            }

            ShootSnd ();

            name[7] = SlotChar (which);

            // the automatic name ("<3DS owner name> <day> <month> <hh:mm>"), then the keyboard to change it
            MakeSaveName (input);
            const bool named = AskName (input, "Name this save");
            DrawLoadSaveScreen (1);
            PrintLSEntry (row, HIGHLIGHT);

            fontnumber = 0;
            if (!SaveGamesAvail[which])
                ClearLSEntry (row);
            VW_UpdateScreen ();

            if (named)
            {
                SaveGamesAvail[which] = 1;
                strcpy (&SaveGameNames[which][0], input);
                strcpy (activeGameName, input);

                if(configdir[0])
                    snprintf(savepath, sizeof(savepath), "%s/%s", configdir, name);
                else
                    strcpy(savepath, name);

                unlink (savepath);
                file = fopen (savepath, "wb");
                char field[32];
                StampSave (which, input, field);
                fwrite (field, 32, 1, file);
                fseek (file, 32, SEEK_SET);

                DrawLSAction (1);
                SaveTheGame (file, LSA_X + 8, LSA_Y + 5);

                fclose (file);

#ifdef _arch_dreamcast
                DC_SaveToVMU(name, input);
#endif

                ShootSnd ();
                exit = 1;
            }
            else
            {
                ClearLSEntry (row);
                PrintLSEntry (row, HIGHLIGHT);
                VW_UpdateScreen ();
                SD_PlaySound (ESCPRESSEDSND);
                continue;
            }

            fontnumber = 1;
            break;
        }

    }
    while (which >= 0);

    MenuFadeOut ();

#ifdef SPEAR
    UnCacheLump (LOADSAVE_LUMP_START, LOADSAVE_LUMP_END);
    CacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
#endif

    return exit;
}

////////////////////////////////////////////////////////////////////
//
// DEFINE CONTROLS
//
////////////////////////////////////////////////////////////////////
// ---------------------------------------------------------------------------
// OUR OWN CONTROLS MENU: Return to default, Open, Fire, Strafe, Turn
// ---------------------------------------------------------------------------
CP_itemtype CtlMenu2[] = {
    {1, "Return to default", 0},
    {1, "Open", 0},
    {1, "Fire", 0},
    {1, "Strafe", 0},
    {1, "Turn", 0},
    {1, "Gyro (Hold)", 0},
    {1, "Gyro (On/Off)", 0}
};
CP_iteminfo CtlItems2 = { CTL_X, CTL_Y, 7, 0, 24 };

// top Controls list: Bindings sub menu, the sensitivities and speeds, and the two toggles
CP_itemtype CtlMenuT[] = {
    {1, "Bindings", 0},
    {1, "Gyro", 0},
    {1, "C-Stick Sensitivity", 0},
    {1, "Circle Pad", 0},
    {1, "Strafe Speed", 0},
    {1, "Turn Speed", 0},
    {1, "L/R Double-tap 180", 0}
};
CP_iteminfo CtlItemsT = { CTL_X, CTL_Y, 7, 0, 24 };
static CP_itemtype CtlShown[7];             // the rows on screen (an Old 3DS without a Circle Pad Pro has no C-Stick row)
static bool ctlStick = true;                // the list has its stick row (decided each time it is drawn)
static int CtlReal (int row) { return (!ctlStick && row >= 2) ? row + 1 : row; }    // screen row -> row of CtlMenuT
static int CtlRows (void) { return ctlStick ? 7 : 6; }
#define CTL_PAD     4                       // extra space between the rows of the Controls list
#define CTLT_H      (7 * (13 + CTL_PAD) + 10)

#define CTL2_VALX   (CTL_X + 150)
#define CTL2_H      (7 * 13 + 10)

static const struct { unsigned int key; const char *name; } padKeys[] = {
    { KEY_A, "A" }, { KEY_B, "B" }, { KEY_X, "X" }, { KEY_Y, "Y" },
    { KEY_L, "L" }, { KEY_R, "R" }, { KEY_ZL, "ZL" }, { KEY_ZR, "ZR" }
};
// pairs: a pressed button of a pair is automatically joined with its left/right partner
static const struct { unsigned int a, b; const char *name; } padPairs[] = {
    { KEY_L, KEY_R, "L / R" }, { KEY_ZL, KEY_ZR, "ZL / ZR" }, { KEY_DLEFT, KEY_DRIGHT, "D-Pad" }
};
static const char *actionNames[6] = { "Open", "Fire", "Strafe", "Turn", "Gyro (Hold)", "Gyro (On/Off)" };

static bool ActionIsPair (int act) { return act >= 2 && act < 4; }

static const char *BindingName (unsigned int a, unsigned int b)
{
    if (!a) return "---";
    for (int i = 0; i < 3; i++)
        if (padPairs[i].a == a && padPairs[i].b == b) return padPairs[i].name;
    for (int i = 0; i < 8; i++)
        if (padKeys[i].key == a) return padKeys[i].name;
    return "?";
}

// turn the old choice of one action into something the other action can use (or nothing)
static void ConvertBinding (int toAct, unsigned int a, unsigned int b, unsigned int *outA, unsigned int *outB)
{
    *outA = *outB = 0;
    if (!a) return;
    if (ActionIsPair (toAct))
    {
        for (int i = 0; i < 3; i++)
            if (padPairs[i].a == a || padPairs[i].b == a) { *outA = padPairs[i].a; *outB = padPairs[i].b; return; }
    }
    else
    {
        for (int i = 0; i < 8; i++)
            if (padKeys[i].key == a) { *outA = a; return; }
    }
    (void) b;
}

static void DrawCtl2 (void)
{
    ClearMScreen ();
    int top = BoxTopUnder (C_CONTROLPIC);
    if (top + CTL2_H + 36 > (int) screenHeight - 2)
        top = (int) screenHeight - 2 - CTL2_H - 36;
    CtlItems2.x = CTL_X;
    CtlItems2.y = top + 5;
    DrawStripes (10);
    VWB_DrawPic (PicCenterX (C_CONTROLPIC), 0, C_CONTROLPIC);
    DrawMenuPrompts (CTL_X - 8, top, CTL_W, CTL2_H);
    DrawWindow (CTL_X - 8, top, CTL_W, CTL2_H, BKGDCOLOR);

    fontnumber = 0;
    DrawMenu (&CtlItems2, &CtlMenu2[0]);

    static const char *const bd[7] = {
        "Put every button back to its default.",
        "Opens doors and pushes walls.",
        "Fires your weapon.",
        "Slides you left and right.",
        "Turns you left and right.",
        "Gyro aiming works while this is held.",
        "Press to switch gyro aiming on or off."
    };
    SetDescs (bd, 7, CTL_X - 8, top + CTL2_H + 4, CTL_W);

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    for (int act = 0; act < 6; act++)
    {
        PrintX = CTL2_VALX;
        PrintY = CtlItems2.y + (act + 1) * 13;
        US_Print (BindingName (bindings[act][0], bindings[act][1]));
    }
    DrawMenuGun (&CtlItems2);
    VW_UpdateScreen ();
}

static void DrawCtlTop (void)
{
    ClearMScreen ();
    rowPadNow = CTL_PAD;
    int top = pictable[C_CONTROLPIC - STARTPICS].height + 12;      // the real "Control" title picture at the top, room below it
    if (top + CTLT_H + 4 + 34 > 222)                                // the description box must stay on the screen
        top = 222 - CTLT_H - 4 - 34;
    CtlItemsT.x = CTL_X;
    CtlItemsT.y = top + 5;
    DrawStripes (10);
    VWB_DrawPic (PicCenterX (C_CONTROLPIC), 0, C_CONTROLPIC);
    DrawMenuPrompts (CTL_X - 8, top, CTL_W, CTLT_H);
    DrawWindow (CTL_X - 8, top, CTL_W, CTLT_H, BKGDCOLOR);

    fontnumber = 0;
    CppPoll ();
    ctlStick = isNew3DS || cppConnected;
    strcpy (CtlMenuT[2].string, isNew3DS ? "C-Stick Sensitivity" : "Pad Pro Sensitivity");
    CtlItemsT.amount = CtlRows ();
    if (CtlItemsT.curpos >= CtlItemsT.amount)
        CtlItemsT.curpos = 0;
    for (int i = 0; i < CtlRows (); i++)
        CtlShown[i] = CtlMenuT[CtlReal (i)];
    DrawMenu (&CtlItemsT, &CtlShown[0]);

    const char *const td[8] = {
        "Choose the button for each action.",
        "Sensitivity, standing still only,\nand Calibrate.",
        isNew3DS ? "How fast the C-Stick turns you." : "How fast the Circle Pad Pro's\nstick turns you.",
        "Circle pad left / right turns you\nor slides you sideways.",
        "How fast you slide sideways.",
        "How fast you turn.",
        "Double-tap L or R to turn around\ninstantly."
    };
    static const char *tdShown[7];
    for (int i = 0; i < CtlRows (); i++)
        tdShown[i] = td[CtlReal (i)];
    SetDescs (tdShown, CtlRows (), CTL_X - 8, top + CTLT_H + 4, CTL_W);

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    char sp[16];
    const char *vals[7];
    snprintf (sp, sizeof (sp), "%d%%", gyroPct[gyroSensIdx]);
    char v1[16], v2[16], v4[16], v5[16];
    snprintf (v1, sizeof (v1), "%s", sp);
    snprintf (v2, sizeof (v2), "%d%%", speedPct[cstickIdx]);
    snprintf (v4, sizeof (v4), "%d%%", speedPct[strafeSpeedIdx]);
    snprintf (v5, sizeof (v5), "%d%%", speedPct[turnSpeedIdx]);
    vals[0] = ">";
    vals[1] = ">";
    (void) v1;
    vals[2] = v2;
    vals[3] = circleTurn ? "Move + Turn" : "Move + Strafe";
    vals[4] = v4;
    vals[5] = v5;
    vals[6] = ">";
    for (int r = 0; r < CtlRows (); r++)
    {
        const int i = CtlReal (r);
        if (i == 6)                         // the switch: grey = Off, yellow = On
        {
            const int pic = turn180 ? C_SELECTEDPIC : C_NOTSELECTEDPIC;
            const int ph = pictable[pic - STARTPICS].height, pw = pictable[pic - STARTPICS].width;
            VWB_DrawPic (CTL_X - 8 + CTL_W - pw - 16, CtlItemsT.y + r * (13 + CTL_PAD) + (13 - ph) / 2, pic);
            continue;
        }
        PrintX = CTL2_VALX;
        PrintY = CtlItemsT.y + r * (13 + CTL_PAD);
        US_Print (vals[i]);
    }
    DrawMenuGun (&CtlItemsT);
    VW_UpdateScreen ();
}

// ---- Controls > Gyro: Sensitivity, Only When Still (a switch), Calibrate
static CP_itemtype GyroMenuRows[3] = {
    {1, "Sensitivity", 0},
    {1, "Only When Still", 0},
    {1, "Calibrate", 0}
};
static CP_iteminfo GyroItems = { CTL_X, 60, 3, 0, 24 };

static void DrawGyroMenu (void)
{
    ClearMScreen ();
    rowPadNow = LP_PAD;
    const int top = 40;
    GyroItems.x = SM_X - 6;
    GyroItems.indent = 28;
    GyroItems.y = top + 3;
    DrawWindow (SM_X - 8, top, SM_W, 3 * LP_PITCH + 6, BKGDCOLOR);
    fontnumber = 0;
    SETFONTCOLOR (READHCOLOR, BORDCOLOR);
    WindowX = 0;
    WindowW = screenWidth;
    PrintY = 12;
    US_CPrint ("Gyro");
    DrawMenu (&GyroItems, GyroMenuRows);
    static const char *const gd[3] = {
        "How strongly the gyro turns you.\nPress A to step through the levels.",
        "Gyro only works while you are\nstanding still.",
        "If the view drifts to one side,\nlay the 3DS flat and calibrate."
    };
    SetDescs (gd, 3, SM_X - 8, top + 3 * LP_PITCH + 10, SM_W);
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    char v[16];
    snprintf (v, sizeof (v), "%d%%", gyroPct[gyroSensIdx]);
    PrintRight (v, GyroItems.y);
    {
        const int pic = gyroStill ? C_SELECTEDPIC : C_NOTSELECTEDPIC;
        const int ph = pictable[pic - STARTPICS].height, pw = pictable[pic - STARTPICS].width;
        VWB_DrawPic (SM_X - 8 + SM_W - pw - 10, GyroItems.y + LP_PITCH + (13 - ph) / 2, pic);
    }
    PrintRight (">", GyroItems.y + 2 * LP_PITCH);
    DrawMenuGun (&GyroItems);
    VW_UpdateScreen ();
}

static void GyroPopup (const char *txt)
{
    DrawWindow (SM_X - 8, 86, SM_W, 66, BKGDCOLOR);
    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    WindowX = SM_X + 2;
    WindowW = SM_W - 24;
    PrintX = WindowX;
    PrintY = 94;
    US_Print (txt);
    VW_UpdateScreen ();
}

static bool GyroWaitAB (void)               // true = A, false = B
{
    ControlInfo ci;
    WaitPadRelease ();
    for (;;)
    {
        SDL_Delay (5);
        CheckPause ();
        ReadAnyControl (&ci);
        if (ci.button0 || Keyboard[sc_Enter])
        {
            WaitPadRelease ();
            return true;
        }
        if (ci.button1 && !Keyboard[sc_Alt])
        {
            WaitPadRelease ();
            return false;
        }
    }
}

static void RunGyroMenu (void)
{
    int which;
    DrawGyroMenu ();
    WaitKeyUp ();
    do
    {
        which = HandleMenu (&GyroItems, GyroMenuRows, DescRoutine);
        if (which == 0)
        {
            gyroSensIdx = (gyroSensIdx + 1) % NUMGYRO;
            WaitPadRelease ();
            DrawGyroMenu ();
        }
        else if (which == 1)
        {
            gyroStill = !gyroStill;
            ShootSnd ();
            WaitPadRelease ();
            DrawGyroMenu ();
        }
        else if (which == 2)
        {
            GyroPopup ("Calibrate the gyro\n\nLay the 3DS on a flat surface\nand do not touch it.\nA = start   B = cancel");
            if (GyroWaitAB ())
            {
                GyroPopup ("Calibrating...\n\nKeep the 3DS still.");
                const bool ok = GyroCalibrate ();
                GyroPopup (ok ? "Done.\n\nThe gyro should no longer drift.\nPress A." :
                                "The 3DS moved.\n\nLay it flat and try again.\nPress A.");
                GyroWaitAB ();
            }
            DrawGyroMenu ();
        }
    }
    while (which >= 0);
}

// wait for a button press while a "?" pulses; false = cancelled with START
static bool CaptureBinding (int act, unsigned int *nA, unsigned int *nB)
{
    const int px = CTL2_VALX, py = CtlItems2.y + (act + 1) * 13;
    const unsigned int watch = KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_ZL | KEY_ZR
                             | KEY_DLEFT | KEY_DRIGHT | KEY_START;

    // wait until every button has been let go
    do { SDL_Delay (10); hidScanInput (); CppPoll (); } while (PadHeld () & watch);
    SDL_JoystickUpdate ();      // the game's own button reader must see the release too

    unsigned int lastToggle = 0, prevHeld = 0;
    bool shown = false;
    for (;;)
    {
        // read the buttons ourselves (a new press = held now but not on the previous check)
        hidScanInput ();
        CppPoll ();
        const unsigned int held = PadHeld ();
        const unsigned int down = held & ~prevHeld;
        prevHeld = held;

        if (down & KEY_START)
            return false;

        if (ActionIsPair (act))
        {
            for (int i = 0; i < 3; i++)
                if (down & (padPairs[i].a | padPairs[i].b))
                {
                    *nA = padPairs[i].a;
                    *nB = padPairs[i].b;
                    return true;
                }
        }
        else
        {
            for (int i = 0; i < 8; i++)
                if (down & padKeys[i].key)
                {
                    *nA = padKeys[i].key;
                    *nB = 0;
                    return true;
                }
        }

        const unsigned int now = SDL_GetTicks ();
        if (now - lastToggle > 280)
        {
            lastToggle = now;
            shown = !shown;
            VWB_Bar (px, py, 90, 12, BKGDCOLOR);
            if (shown)
            {
                SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
                PrintX = px;
                PrintY = py;
                US_Print ("?");
            }
            VW_UpdateScreen ();
        }
        SDL_Delay (5);
    }
}

// wait until every button has been let go (so a held button isn't read again by the menu or a popup)
static void WaitPadRelease (void)
{
    const unsigned int watch = KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_ZL | KEY_ZR
                             | KEY_DLEFT | KEY_DRIGHT | KEY_DUP | KEY_DDOWN | KEY_START;
    do { CheckSystemClose (); SDL_Delay (10); hidScanInput (); CppPoll (); } while (PadHeld () & watch);
    // let the game's own button reader see the "released" now, before anything else scans the buttons
    // (otherwise it can think the button is still held down and repeat the action forever)
    SDL_JoystickUpdate ();
    SDL_Delay (60);
}

static void RebindInner (int act);

static void Rebind (int act)
{
    RebindInner (act);
    WaitPadRelease ();
}

static void RebindInner (int act)
{
    unsigned int nA = 0, nB = 0;
    if (!CaptureBinding (act, &nA, &nB))
        return;
    WaitPadRelease ();          // the pressed button must not answer the popup below

    const unsigned int newMask = nA | nB;
    int first = -1;
    for (int o = 0; o < 6; o++)
        if (o != act && (bindings[o][0] | bindings[o][1]) & newMask)
        {
            first = o;
            break;
        }

    if (first >= 0)
    {
        char msg[120];
        snprintf (msg, sizeof (msg), "%s is already used\nby %s. Switch them?",
                  BindingName (nA, nB), actionNames[first]);
        if (!Confirm (msg))
            return;

        const unsigned int oldA = bindings[act][0], oldB = bindings[act][1];
        // anything else that used these buttons loses them
        for (int o = 0; o < 6; o++)
            if (o != act && (bindings[o][0] | bindings[o][1]) & newMask)
                bindings[o][0] = bindings[o][1] = 0;
        // the first one takes over the old choice of this action
        ConvertBinding (first, oldA, oldB, &bindings[first][0], &bindings[first][1]);
    }
    bindings[act][0] = nA;
    bindings[act][1] = nB;
}

int
CP_Bindings (int)
{
    int which;

    DrawCtl2 ();
    WaitKeyUp ();

    do
    {
        which = HandleMenu (&CtlItems2, &CtlMenu2[0], DescRoutine);
        if (which == 0)
        {
            WaitPadRelease ();
            if (Confirm ("Return the controls\nto default?"))
                ResetBindings ();
            WaitPadRelease ();
            DrawCtl2 ();
        }
        else if (which >= 1 && which <= 6)
        {
            Rebind (which - 1);
            DrawCtl2 ();
        }
    }
    while (which >= 0);

    return 0;
}

int
CP_Control (int)
{
    int which;

    DrawCtlTop ();
    MenuFadeIn ();
    WaitKeyUp ();

    do
    {
        which = HandleMenu (&CtlItemsT, &CtlShown[0], DescRoutine);
        if (which >= 0)
            which = CtlReal (which);
        if (which == 0)
        {
            WaitPadRelease ();
            CP_Bindings (0);
            WaitPadRelease ();
            DrawCtlTop ();
        }
        else if (which == 3)
        {
            circleTurn = !circleTurn;
            WaitPadRelease ();
            DrawCtlTop ();
        }
        else if (which == 1)
        {
            WaitPadRelease ();
            RunGyroMenu ();
            WaitPadRelease ();
            DrawCtlTop ();
        }
        else if (which == 6)
        {
            turn180 = !turn180;
            ShootSnd ();
            WaitPadRelease ();
            DrawCtlTop ();
        }
        else if (which == 2 || which == 4 || which == 5)      // A steps through the speeds
        {
            int &idx = which == 2 ? cstickIdx : which == 4 ? strafeSpeedIdx : turnSpeedIdx;
            idx = (idx + 1) % NUMSPEEDS;
            WaitPadRelease ();
            DrawCtlTop ();
        }
    }
    while (which >= 0);

    MenuFadeOut ();
    return 0;
}

int
CP_ControlOld (int)
{
    int which;

#ifdef SPEAR
    UnCacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
    CacheLump (CONTROL_LUMP_START, CONTROL_LUMP_END);
#endif

    DrawCtlScreen ();
    MenuFadeIn ();
    WaitKeyUp ();

    do
    {
        which = HandleMenu (&CtlItems, CtlMenu, NULL);
        switch (which)
        {
            case CTL_MOUSEENABLE:
                mouseenabled ^= 1;
                if(IN_IsInputGrabbed())
                    IN_CenterMouse();
                DrawCtlScreen ();
                CusItems.curpos = -1;
                ShootSnd ();
                break;

            case CTL_JOYENABLE:
                joystickenabled ^= 1;
                DrawCtlScreen ();
                CusItems.curpos = -1;
                ShootSnd ();
                break;

            case CTL_MOUSESENS:
            case CTL_CUSTOMIZE:
                DrawCtlScreen ();
                MenuFadeIn ();
                WaitKeyUp ();
                break;
        }
    }
    while (which >= 0);

    MenuFadeOut ();

#ifdef SPEAR
    UnCacheLump (CONTROL_LUMP_START, CONTROL_LUMP_END);
    CacheLump (OPTIONS_LUMP_START, OPTIONS_LUMP_END);
#endif
    return 0;
}


////////////////////////////////
//
// DRAW MOUSE SENSITIVITY SCREEN
//
void
DrawMouseSens (void)
{
#ifdef JAPAN
    CA_CacheScreen (S_MOUSESENSPIC);
#else
    ClearMScreen ();
    DrawMenuPrompts (10, 80, 300, 30);
#ifdef SPANISH
    DrawWindow (10, 80, 300, 43, BKGDCOLOR);
#else
    DrawWindow (10, 80, 300, 30, BKGDCOLOR);
#endif

    WindowX = 0;
    WindowW = 320;
    PrintY = 82;
    SETFONTCOLOR (READCOLOR, BKGDCOLOR);
    US_CPrint (STR_MOUSEADJ);

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
#ifdef SPANISH
    PrintX = 14;
    PrintY = 95 + 13;
    US_Print (STR_SLOW);
    PrintX = 252;
    US_Print (STR_FAST);
#else
    PrintX = 14;
    PrintY = 95;
    US_Print (STR_SLOW);
    PrintX = 269;
    US_Print (STR_FAST);
#endif
#endif

    VWB_Bar (60, 97, 200, 10, TEXTCOLOR);
    DrawOutline (60, 97, 200, 10, 0, HIGHLIGHT);
    DrawOutline (60 + 20 * mouseadjustment, 97, 20, 10, 0, READCOLOR);
    VWB_Bar (61 + 20 * mouseadjustment, 98, 19, 9, READHCOLOR);

    VW_UpdateScreen ();
    MenuFadeIn ();
}


///////////////////////////
//
// ADJUST MOUSE SENSITIVITY
//
int
MouseSensitivity (int)
{
    ControlInfo ci;
    int exit = 0, oldMA;


    oldMA = mouseadjustment;
    DrawMouseSens ();
    do
    {
        SDL_Delay(5);
        ReadAnyControl (&ci);
        switch (ci.dir)
        {
            case dir_North:
            case dir_West:
                if (mouseadjustment)
                {
                    mouseadjustment--;
                    VWB_Bar (60, 97, 200, 10, TEXTCOLOR);
                    DrawOutline (60, 97, 200, 10, 0, HIGHLIGHT);
                    DrawOutline (60 + 20 * mouseadjustment, 97, 20, 10, 0, READCOLOR);
                    VWB_Bar (61 + 20 * mouseadjustment, 98, 19, 9, READHCOLOR);
                    VW_UpdateScreen ();
                    SD_PlaySound (MOVEGUN1SND);
                    TicDelay(20);
                }
                break;

            case dir_South:
            case dir_East:
                if (mouseadjustment < 9)
                {
                    mouseadjustment++;
                    VWB_Bar (60, 97, 200, 10, TEXTCOLOR);
                    DrawOutline (60, 97, 200, 10, 0, HIGHLIGHT);
                    DrawOutline (60 + 20 * mouseadjustment, 97, 20, 10, 0, READCOLOR);
                    VWB_Bar (61 + 20 * mouseadjustment, 98, 19, 9, READHCOLOR);
                    VW_UpdateScreen ();
                    SD_PlaySound (MOVEGUN1SND);
                    TicDelay(20);
                }
                break;
        }

        if (ci.button0 || Keyboard[sc_Space] || Keyboard[sc_Enter])
            exit = 1;
        else if (ci.button1)
            exit = 2;

    }
    while (!exit);

    if (exit == 2)
    {
        mouseadjustment = oldMA;
        SD_PlaySound (ESCPRESSEDSND);
    }
    else
        SD_PlaySound (SHOOTSND);

    WaitKeyUp ();
    MenuFadeOut ();

    return 0;
}


///////////////////////////
//
// DRAW CONTROL MENU SCREEN
//
void
DrawCtlScreen (void)
{
    int i, x, y;

#ifdef JAPAN
    CA_CacheScreen (S_CONTROLPIC);
#else
    ClearMScreen ();
    DrawStripes (10);
    VWB_DrawPic (CENTERX - (160 - 80), 0, C_CONTROLPIC);
    DrawMenuPrompts ((CTL_X) - 8, CTL_Y - 5, CTL_W, CTL_H);
    DrawWindow (CTL_X - 8, CTL_Y - 5, CTL_W, CTL_H, BKGDCOLOR);
#endif
    WindowX = 0;
    WindowW = 400;
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);

    if (IN_JoyPresent())
        CtlMenu[CTL_JOYENABLE].active = 1;

    if (MousePresent)
    {
        CtlMenu[CTL_MOUSESENS].active = CtlMenu[CTL_MOUSEENABLE].active = 1;
    }

    CtlMenu[CTL_MOUSESENS].active = mouseenabled;


    DrawMenu (&CtlItems, CtlMenu);


    x = CTL_X + CtlItems.indent - 24;
    y = CTL_Y + 3;
    if (mouseenabled)
        VWB_DrawPic (x, y, C_SELECTEDPIC);
    else
        VWB_DrawPic (x, y, C_NOTSELECTEDPIC);

    y = CTL_Y + 29;
    if (joystickenabled)
        VWB_DrawPic (x, y, C_SELECTEDPIC);
    else
        VWB_DrawPic (x, y, C_NOTSELECTEDPIC);

    //
    // PICK FIRST AVAILABLE SPOT
    //
    if (CtlItems.curpos < 0 || !CtlMenu[CtlItems.curpos].active)
    {
        for (i = 0; i < CtlItems.amount; i++)
        {
            if (CtlMenu[i].active)
            {
                CtlItems.curpos = i;
                break;
            }
        }
    }

    DrawMenuGun (&CtlItems);
    VW_UpdateScreen ();
}


////////////////////////////////////////////////////////////////////
//
// CUSTOMIZE CONTROLS
//
////////////////////////////////////////////////////////////////////
enum
{ FIRE, STRAFE, RUN, OPEN };
char mbarray[4][3] = { "b0", "b1", "b2", "b3" };
int8_t order[4] = { RUN, OPEN, FIRE, STRAFE };


int
CustomControls (int)
{
    int which;

    DrawCustomScreen ();
    do
    {
        which = HandleMenu (&CusItems, &CusMenu[0], FixupCustom);
        switch (which)
        {
            case 0:
                DefineMouseBtns ();
                DrawCustMouse (1);
                break;
            case 3:
                DefineJoyBtns ();
                DrawCustJoy (0);
                break;
            case 6:
                DefineKeyBtns ();
                DrawCustKeybd (0);
                break;
            case 8:
                DefineKeyMove ();
                DrawCustKeys (0);
        }
    }
    while (which >= 0);

    MenuFadeOut ();

    return 0;
}


////////////////////////
//
// DEFINE THE MOUSE BUTTONS
//
void
DefineMouseBtns (void)
{
    CustomCtrls mouseallowed = { 0, 1, 1, 1 };
    EnterCtrlData (2, &mouseallowed, DrawCustMouse, PrintCustMouse, MOUSE);
}


////////////////////////
//
// DEFINE THE JOYSTICK BUTTONS
//
void
DefineJoyBtns (void)
{
    CustomCtrls joyallowed = { 1, 1, 1, 1 };
    EnterCtrlData (5, &joyallowed, DrawCustJoy, PrintCustJoy, JOYSTICK);
}


////////////////////////
//
// DEFINE THE KEYBOARD BUTTONS
//
void
DefineKeyBtns (void)
{
    CustomCtrls keyallowed = { 1, 1, 1, 1 };
    EnterCtrlData (8, &keyallowed, DrawCustKeybd, PrintCustKeybd, KEYBOARDBTNS);
}


////////////////////////
//
// DEFINE THE KEYBOARD BUTTONS
//
void
DefineKeyMove (void)
{
    CustomCtrls keyallowed = { 1, 1, 1, 1 };
    EnterCtrlData (10, &keyallowed, DrawCustKeys, PrintCustKeys, KEYBOARDMOVE);
}


////////////////////////
//
// ENTER CONTROL DATA FOR ANY TYPE OF CONTROL
//
enum
{ FWRD, RIGHT, BKWD, LEFT };
int moveorder[4] = { LEFT, RIGHT, FWRD, BKWD };

void
EnterCtrlData (int index, CustomCtrls * cust, void (*DrawRtn) (int), void (*PrintRtn) (int),
               int type)
{
    int j, exit, tick, redraw, which, x, picked, lastFlashTime;
    ControlInfo ci;


    ShootSnd ();
    PrintY = CST_Y + 13 * index;
    IN_ClearKeysDown ();
    exit = 0;
    redraw = 1;
    //
    // FIND FIRST SPOT IN ALLOWED ARRAY
    //
    for (j = 0; j < 4; j++)
        if (cust->allowed[j])
        {
            which = j;
            break;
        }

    do
    {
        if (redraw)
        {
            x = CST_START + CST_SPC * which;
            DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);

            DrawRtn (1);
            DrawWindow (x - 2, PrintY, CST_SPC, 11, TEXTCOLOR);
            DrawOutline (x - 2, PrintY, CST_SPC, 11, 0, HIGHLIGHT);
            SETFONTCOLOR (0, TEXTCOLOR);
            PrintRtn (which);
            PrintX = x;
            SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
            VW_UpdateScreen ();
            WaitKeyUp ();
            redraw = 0;
        }

        SDL_Delay(5);
        ReadAnyControl (&ci);

        if (type == MOUSE || type == JOYSTICK)
            if (IN_KeyDown (sc_Enter) || IN_KeyDown (sc_Control) || IN_KeyDown (sc_Alt))
            {
                IN_ClearKeysDown ();
                ci.button0 = ci.button1 = false;
            }

        //
        // CHANGE BUTTON VALUE?
        //
        if ((type != KEYBOARDBTNS && type != KEYBOARDMOVE) && (ci.button0 | ci.button1 | ci.button2 | ci.button3) ||
            ((type == KEYBOARDBTNS || type == KEYBOARDMOVE) && LastScan == sc_Enter))
        {
            lastFlashTime = GetTimeCount();
            tick = picked = 0;
            SETFONTCOLOR (0, TEXTCOLOR);

            if (type == KEYBOARDBTNS || type == KEYBOARDMOVE)
                IN_ClearKeysDown ();

            while(1)
            {
                int button, result = 0;

                //
                // FLASH CURSOR
                //
                if (GetTimeCount() - lastFlashTime > 10)
                {
                    switch (tick)
                    {
                        case 0:
                            VWB_Bar (x, PrintY + 1, CST_SPC - 2, 10, TEXTCOLOR);
                            break;
                        case 1:
                            PrintX = x;
                            US_Print ("?");
                            SD_PlaySound (HITWALLSND);
                    }
                    tick ^= 1;
                    lastFlashTime = GetTimeCount();
                    VW_UpdateScreen ();
                }
                else SDL_Delay(5);

                //
                // WHICH TYPE OF INPUT DO WE PROCESS?
                //
                switch (type)
                {
                    case MOUSE:
                        button = IN_MouseButtons();
                        switch (button)
                        {
                            case 1:
                                result = 1;
                                break;
                            case 2:
                                result = 2;
                                break;
                            case 4:
                                result = 3;
                                break;
                        }

                        if (result)
                        {
                            for (int z = 0; z < 4; z++)
                                if (order[which] == buttonmouse[z])
                                {
                                    buttonmouse[z] = bt_nobutton;
                                    break;
                                }

                            buttonmouse[result - 1] = order[which];
                            picked = 1;
                            SD_PlaySound (SHOOTDOORSND);
                        }
                        break;

                    case JOYSTICK:
                        if (ci.button0)
                            result = 1;
                        else if (ci.button1)
                            result = 2;
                        else if (ci.button2)
                            result = 3;
                        else if (ci.button3)
                            result = 4;

                        if (result)
                        {
                            for (int z = 0; z < 4; z++)
                            {
                                if (order[which] == buttonjoy[z])
                                {
                                    buttonjoy[z] = bt_nobutton;
                                    break;
                                }
                            }

                            buttonjoy[result - 1] = order[which];
                            picked = 1;
                            SD_PlaySound (SHOOTDOORSND);
                        }
                        break;

                    case KEYBOARDBTNS:
                        if (LastScan && LastScan != sc_Escape)
                        {
                            buttonscan[order[which]] = LastScan;
                            picked = 1;
                            ShootSnd ();
                            IN_ClearKeysDown ();
                        }
                        break;

                    case KEYBOARDMOVE:
                        if (LastScan && LastScan != sc_Escape)
                        {
                            dirscan[moveorder[which]] = LastScan;
                            picked = 1;
                            ShootSnd ();
                            IN_ClearKeysDown ();
                        }
                        break;
                }

                //
                // EXIT INPUT?
                //
                if (IN_KeyDown (sc_Escape) || type != JOYSTICK && ci.button1)
                {
                    picked = 1;
                    SD_PlaySound (ESCPRESSEDSND);
                }

                if(picked) break;

                ReadAnyControl (&ci);
            }

            SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
            redraw = 1;
            WaitKeyUp ();
            continue;
        }

        if (ci.button1 || IN_KeyDown (sc_Escape))
            exit = 1;

        //
        // MOVE TO ANOTHER SPOT?
        //
        switch (ci.dir)
        {
            case dir_West:
                do
                {
                    which--;
                    if (which < 0)
                        which = 3;
                }
                while (!cust->allowed[which]);
                redraw = 1;
                SD_PlaySound (MOVEGUN1SND);
                while (ReadAnyControl (&ci), ci.dir != dir_None) SDL_Delay(5);
                IN_ClearKeysDown ();
                break;

            case dir_East:
                do
                {
                    which++;
                    if (which > 3)
                        which = 0;
                }
                while (!cust->allowed[which]);
                redraw = 1;
                SD_PlaySound (MOVEGUN1SND);
                while (ReadAnyControl (&ci), ci.dir != dir_None) SDL_Delay(5);
                IN_ClearKeysDown ();
                break;
            case dir_North:
            case dir_South:
                exit = 1;
        }
    }
    while (!exit);

    SD_PlaySound (ESCPRESSEDSND);
    WaitKeyUp ();
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
}


////////////////////////
//
// FIXUP GUN CURSOR OVERDRAW SHIT
//
void
FixupCustom (int w)
{
    static int lastwhich = -1;
    int y = CST_Y + 26 + w * 13;


    VWB_Hlin (7, 32, y - 1, DEACTIVE);
    VWB_Hlin (7, 32, y + 12, BORD2COLOR);
#ifndef SPEAR
    VWB_Hlin (7, 32, y - 2, BORDCOLOR);
    VWB_Hlin (7, 32, y + 13, BORDCOLOR);
#else
    VWB_Hlin (7, 32, y - 2, BORD2COLOR);
    VWB_Hlin (7, 32, y + 13, BORD2COLOR);
#endif

    switch (w)
    {
        case 0:
            DrawCustMouse (1);
            break;
        case 3:
            DrawCustJoy (1);
            break;
        case 6:
            DrawCustKeybd (1);
            break;
        case 8:
            DrawCustKeys (1);
    }


    if (lastwhich >= 0)
    {
        y = CST_Y + 26 + lastwhich * 13;
        VWB_Hlin (7, 32, y - 1, DEACTIVE);
        VWB_Hlin (7, 32, y + 12, BORD2COLOR);
#ifndef SPEAR
        VWB_Hlin (7, 32, y - 2, BORDCOLOR);
        VWB_Hlin (7, 32, y + 13, BORDCOLOR);
#else
        VWB_Hlin (7, 32, y - 2, BORD2COLOR);
        VWB_Hlin (7, 32, y + 13, BORD2COLOR);
#endif

        if (lastwhich != w)
            switch (lastwhich)
            {
                case 0:
                    DrawCustMouse (0);
                    break;
                case 3:
                    DrawCustJoy (0);
                    break;
                case 6:
                    DrawCustKeybd (0);
                    break;
                case 8:
                    DrawCustKeys (0);
            }
    }

    lastwhich = w;
}


////////////////////////
//
// DRAW CUSTOMIZE SCREEN
//
void
DrawCustomScreen (void)
{
    int i;


#ifdef JAPAN
    CA_CacheScreen (S_CUSTOMPIC);
    fontnumber = 1;

    PrintX = CST_START;
    PrintY = CST_Y + 26;
    DrawCustMouse (0);

    PrintX = CST_START;
    US_Print ("\n\n\n");
    DrawCustJoy (0);

    PrintX = CST_START;
    US_Print ("\n\n\n");
    DrawCustKeybd (0);

    PrintX = CST_START;
    US_Print ("\n\n\n");
    DrawCustKeys (0);
#else
    ClearMScreen ();
    WindowX = 0;
    WindowW = 320;
    DrawMenuPrompts (5, 168, 310, 10);
    DrawStripes (10);
    VWB_DrawPic (80, 0, C_CUSTOMIZEPIC);

    //
    // MOUSE
    //
    SETFONTCOLOR (READCOLOR, BKGDCOLOR);
    WindowX = 0;
    WindowW = 320;

#ifndef SPEAR
    PrintY = CST_Y;
    US_CPrint ("Mouse\n");
#else
    PrintY = CST_Y + 13;
    VWB_DrawPic (128, 48, C_MOUSEPIC);
#endif

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
#ifdef SPANISH
    PrintX = CST_START - 16;
    US_Print (STR_CRUN);
    PrintX = CST_START - 16 + CST_SPC * 1;
    US_Print (STR_COPEN);
    PrintX = CST_START - 16 + CST_SPC * 2;
    US_Print (STR_CFIRE);
    PrintX = CST_START - 16 + CST_SPC * 3;
    US_Print (STR_CSTRAFE "\n");
#else
    PrintX = CST_START;
    US_Print (STR_CRUN);
    PrintX = CST_START + CST_SPC * 1;
    US_Print (STR_COPEN);
    PrintX = CST_START + CST_SPC * 2;
    US_Print (STR_CFIRE);
    PrintX = CST_START + CST_SPC * 3;
    US_Print (STR_CSTRAFE "\n");
#endif

    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCustMouse (0);
    US_Print ("\n");


    //
    // JOYSTICK/PAD
    //
#ifndef SPEAR
    SETFONTCOLOR (READCOLOR, BKGDCOLOR);
    US_CPrint ("Joystick/Gravis GamePad\n");
#else
    PrintY += 13;
    VWB_DrawPic (40, 88, C_JOYSTICKPIC);
#endif

#ifdef SPEAR
    VWB_DrawPic (112, 120, C_KEYBOARDPIC);
#endif

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
#ifdef SPANISH
    PrintX = CST_START - 16;
    US_Print (STR_CRUN);
    PrintX = CST_START - 16 + CST_SPC * 1;
    US_Print (STR_COPEN);
    PrintX = CST_START - 16 + CST_SPC * 2;
    US_Print (STR_CFIRE);
    PrintX = CST_START - 16 + CST_SPC * 3;
    US_Print (STR_CSTRAFE "\n");
#else
    PrintX = CST_START;
    US_Print (STR_CRUN);
    PrintX = CST_START + CST_SPC * 1;
    US_Print (STR_COPEN);
    PrintX = CST_START + CST_SPC * 2;
    US_Print (STR_CFIRE);
    PrintX = CST_START + CST_SPC * 3;
    US_Print (STR_CSTRAFE "\n");
#endif
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCustJoy (0);
    US_Print ("\n");


    //
    // KEYBOARD
    //
#ifndef SPEAR
    SETFONTCOLOR (READCOLOR, BKGDCOLOR);
    US_CPrint ("Keyboard\n");
#else
    PrintY += 13;
#endif
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
#ifdef SPANISH
    PrintX = CST_START - 16;
    US_Print (STR_CRUN);
    PrintX = CST_START - 16 + CST_SPC * 1;
    US_Print (STR_COPEN);
    PrintX = CST_START - 16 + CST_SPC * 2;
    US_Print (STR_CFIRE);
    PrintX = CST_START - 16 + CST_SPC * 3;
    US_Print (STR_CSTRAFE "\n");
#else
    PrintX = CST_START;
    US_Print (STR_CRUN);
    PrintX = CST_START + CST_SPC * 1;
    US_Print (STR_COPEN);
    PrintX = CST_START + CST_SPC * 2;
    US_Print (STR_CFIRE);
    PrintX = CST_START + CST_SPC * 3;
    US_Print (STR_CSTRAFE "\n");
#endif
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCustKeybd (0);
    US_Print ("\n");


    //
    // KEYBOARD MOVE KEYS
    //
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
#ifdef SPANISH
    PrintX = 4;
    US_Print (STR_LEFT);
    US_Print ("/");
    US_Print (STR_RIGHT);
    US_Print ("/");
    US_Print (STR_FRWD);
    US_Print ("/");
    US_Print (STR_BKWD "\n");
#else
    PrintX = CST_START;
    US_Print (STR_LEFT);
    PrintX = CST_START + CST_SPC * 1;
    US_Print (STR_RIGHT);
    PrintX = CST_START + CST_SPC * 2;
    US_Print (STR_FRWD);
    PrintX = CST_START + CST_SPC * 3;
    US_Print (STR_BKWD "\n");
#endif
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCustKeys (0);
#endif
    //
    // PICK STARTING POINT IN MENU
    //
    if (CusItems.curpos < 0)
        for (i = 0; i < CusItems.amount; i++)
            if (CusMenu[i].active)
            {
                CusItems.curpos = i;
                break;
            }


    VW_UpdateScreen ();
    MenuFadeIn ();
}


void
PrintCustMouse (int i)
{
    int j;

    for (j = 0; j < 4; j++)
        if (order[i] == buttonmouse[j])
        {
            PrintX = CST_START + CST_SPC * i;
            US_Print (mbarray[j]);
            break;
        }
}

void
DrawCustMouse (int hilight)
{
    int i, color;


    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    if (!mouseenabled)
    {
        SETFONTCOLOR (DEACTIVE, BKGDCOLOR);
        CusMenu[0].active = 0;
    }
    else
        CusMenu[0].active = 1;

    PrintY = CST_Y + 13 * 2;
    for (i = 0; i < 4; i++)
        PrintCustMouse (i);
}

void
PrintCustJoy (int i)
{
    for (int j = 0; j < 4; j++)
    {
        if (order[i] == buttonjoy[j])
        {
            PrintX = CST_START + CST_SPC * i;
            US_Print (mbarray[j]);
            break;
        }
    }
}

void
DrawCustJoy (int hilight)
{
    int i, color;

    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    if (!joystickenabled)
    {
        SETFONTCOLOR (DEACTIVE, BKGDCOLOR);
        CusMenu[3].active = 0;
    }
    else
        CusMenu[3].active = 1;

    PrintY = CST_Y + 13 * 5;
    for (i = 0; i < 4; i++)
        PrintCustJoy (i);
}


void
PrintCustKeybd (int i)
{
    PrintX = CST_START + CST_SPC * i;
    US_Print ((const char *) IN_GetScanName (buttonscan[order[i]]));
}

void
DrawCustKeybd (int hilight)
{
    int i, color;


    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    PrintY = CST_Y + 13 * 8;
    for (i = 0; i < 4; i++)
        PrintCustKeybd (i);
}

void
PrintCustKeys (int i)
{
    PrintX = CST_START + CST_SPC * i;
    US_Print ((const char *) IN_GetScanName (dirscan[moveorder[i]]));
}

void
DrawCustKeys (int hilight)
{
    int i, color;


    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    PrintY = CST_Y + 13 * 10;
    for (i = 0; i < 4; i++)
        PrintCustKeys (i);
}


////////////////////////////////////////////////////////////////////
//
// CHANGE SCREEN VIEWING SIZE
//
////////////////////////////////////////////////////////////////////
int
CP_ChangeView (int)
{
    int exit = 0, oldview, newview;
    ControlInfo ci;

    WindowX = WindowY = 0;
    WindowW = 320;
    WindowH = 200;
    newview = oldview = viewsize;
    menuViewOnTop = true;                       // the top screen shows the game picture here, not the logo
    menuBottomPreview = (viewsize == 21);       // touch screen shows its preview at max fullscreen
    DrawChangeView (oldview);
    MenuFadeIn ();

    do
    {
        CheckPause ();
        SDL_Delay(5);
        ReadAnyControl (&ci);
        switch (ci.dir)
        {
            case dir_South:
            case dir_West:
                newview--;
                if (newview < 4)
                    newview = 4;
                if(newview >= 19) DrawChangeView(newview);
                else ShowViewSize (newview);
                menuBottomPreview = (newview == 21);
                VW_UpdateScreen ();
                SD_PlaySound (HITWALLSND);
                TicDelay (10);
                break;

            case dir_North:
            case dir_East:
                newview++;
                if (newview >= 21)
                {
                    newview = 21;
                    DrawChangeView(newview);
                }
                else ShowViewSize (newview);
                menuBottomPreview = (newview == 21);
                VW_UpdateScreen ();
                SD_PlaySound (HITWALLSND);
                TicDelay (10);
                break;
        }

        if (ci.button0 || Keyboard[sc_Enter])
            exit = 1;
        else if (ci.button1)
        {
            SD_PlaySound (ESCPRESSEDSND);
            menuBottomPreview = false;
            MenuFadeOut ();
            menuViewOnTop = false;
            if(screenHeight % 200 != 0)
                VL_ClearScreen(0);
            return 0;
        }
    }
    while (!exit);

    menuBottomPreview = false;
    if (oldview != newview)
    {
        SD_PlaySound (SHOOTSND);
        Message (STR_THINK "...");
        NewViewSize (newview);
    }

    ShootSnd ();
    MenuFadeOut ();
    menuViewOnTop = false;
    if(screenHeight % 200 != 0)
        VL_ClearScreen(0);

    return 0;
}


/////////////////////////////
//
// DRAW THE CHANGEVIEW SCREEN
//
void
DrawChangeView (int view)
{
    int rescaledHeight = screenHeight / scaleFactor;
    if(view != 21) VWB_Bar (0, rescaledHeight - 40, 320, 40, bordercol);

#ifdef JAPAN
    CA_CacheScreen (S_CHANGEPIC);

    ShowViewSize (view);
#else
    ShowViewSize (view);

    PrintY = (screenHeight / scaleFactor) - 39;
    WindowX = 0;
    WindowW = screenWidth;                          // centre the text on the whole 400 pixel wide screen
    WindowY = 320;                                  // TODO: Check this!
    SETFONTCOLOR (HIGHLIGHT, BKGDCOLOR);

    US_CPrint (STR_SIZE1 "\n");
    US_CPrint (STR_SIZE2 "\n");
    US_CPrint (STR_SIZE3);
#endif
    VW_UpdateScreen ();
}


////////////////////////////////////////////////////////////////////
//
// QUIT THIS INFERNAL GAME!
//
////////////////////////////////////////////////////////////////////
int
CP_Quit (int)
{
#ifdef JAPAN
    if (GetYorN (7, 11, C_QUITMSGPIC))
#else

#ifdef SPANISH
    if (Confirm (ENDGAMESTR))
#else
    if (Confirm (endStrings[US_RndT () & 0x7 + (US_RndT () & 1)]))
#endif

#endif
    {
        VW_UpdateScreen ();
        SD_MusicOff ();
        SD_StopSound ();
        MenuFadeOut ();
        Quit (NULL);
    }

    DrawMainMenu ();
    return 0;
}


////////////////////////////////////////////////////////////////////
//
// HANDLE INTRO SCREEN (SYSTEM CONFIG)
//
////////////////////////////////////////////////////////////////////
void
IntroScreen (void)
{
#ifdef SPEAR

#define MAINCOLOR       0x4f
#define EMSCOLOR        0x4f
#define XMSCOLOR        0x4f

#else

#define MAINCOLOR       0x6c
#define EMSCOLOR        0x6c    // 0x4f
#define XMSCOLOR        0x6c    // 0x7f

#endif
#define FILLCOLOR       14

//      long memory;
//      long emshere,xmshere;
    int i;
/*      int ems[10]={100,200,300,400,500,600,700,800,900,1000},
                xms[10]={100,200,300,400,500,600,700,800,900,1000};
        int main[10]={32,64,96,128,160,192,224,256,288,320};*/


    //
    // DRAW MAIN MEMORY
    //
#ifdef ABCAUS
    memory = (1023l + mminfo.nearheap + mminfo.farheap) / 1024l;
    for (i = 0; i < 10; i++)
        if (memory >= main[i])
            VWB_Bar (49, 163 - 8 * i, 6, 5, MAINCOLOR - i);

    //
    // DRAW EMS MEMORY
    //
    if (EMSPresent)
    {
        emshere = 4l * EMSPagesAvail;
        for (i = 0; i < 10; i++)
            if (emshere >= ems[i])
                VWB_Bar (89, 163 - 8 * i, 6, 5, EMSCOLOR - i);
    }

    //
    // DRAW XMS MEMORY
    //
    if (XMSPresent)
    {
        xmshere = 4l * XMSPagesAvail;
        for (i = 0; i < 10; i++)
            if (xmshere >= xms[i])
                VWB_Bar (129, 163 - 8 * i, 6, 5, XMSCOLOR - i);
    }
#else
    for (i = 0; i < 10; i++)
        VWB_Bar (49, 163 - 8 * i, 6, 5, MAINCOLOR - i);
    for (i = 0; i < 10; i++)
        VWB_Bar (89, 163 - 8 * i, 6, 5, EMSCOLOR - i);
    for (i = 0; i < 10; i++)
        VWB_Bar (129, 163 - 8 * i, 6, 5, XMSCOLOR - i);
#endif


    // (the five boxes on the right light up after loading: see FinishSignon)
}


////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////
//
// SUPPORT ROUTINES
//
////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////
//
// Clear Menu screens to dark red
//
////////////////////////////////////////////////////////////////////
void
ClearMScreen (void)
{
    if (rowFontNow)
        fontnumber = 0;
    rowPadNow = rowFontNow = 0;     // (the list screens switch their big, padded rows on again after this)
    menuTopScene = 2;               // a new menu screen: the top screen shows the logo again
    menuDepthForce = 0;             // stereo: the whole background is the back layer
#ifndef SPEAR
    VWB_Bar (0, 0, 400, 240, BORDCOLOR);
#else
    VWB_DrawPic (0, 0, C_BACKDROPPIC);
#endif
    menuDepthForce = -1;
    menuDepth = 2;                  // everything drawn after this pops out
}


////////////////////////////////////////////////////////////////////
//
// Button prompts under the menu list (they replace the old
// "arrows move / enter selects / esc back" picture on every menu screen)
//
////////////////////////////////////////////////////////////////////
void
DrawMenuPrompts (int wx, int wy, int ww, int wh)
{
    // the button prompts now live on the touch screen (see DrawBottomPrompts), nothing is drawn here
    if (true)
        return;

    // wx, wy, ww, wh = the red menu rectangle of this screen; the prompts go centred just below it
    const char *prompts = ingame ? "A Select  B Back  START Resume"
                                 : "A Select  B Back";
    byte oldfc = fontcolor, oldbc = backcolor;
    int oldfont = fontnumber;
    word oldx = PrintX, oldy = PrintY, w, h;

    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);
    VW_MeasurePropString (prompts, &w, &h);
    PrintX = wx + ww / 2 - w / 2;                   // centred under the rectangle
    PrintY = wy + wh + 6;                           // just below it
    VWB_DrawPropString (prompts);

    fontnumber = oldfont;
    fontcolor = oldfc;
    backcolor = oldbc;
    PrintX = oldx;
    PrintY = oldy;
}


// Draws the button prompts, as simple text, into a small 160x120 picture that is
// enlarged 2x onto the touch screen while a menu is open.
void
DrawBottomPrompts (SDL_Surface *ps)
{
    SDL_Surface *oldSurf = curSurface;
    unsigned oldPitch = curPitch;
    const bool oldStereo = menuStereo;
    const byte oldfc = fontcolor, oldbc = backcolor;
    const int oldfont = fontnumber;
    const word oldx = PrintX, oldy = PrintY;

    SDL_FillRect (ps, NULL, BORDCOLOR);
    curSurface = ps;
    curPitch = ps->pitch;
    menuStereo = false;                     // this picture is not part of the top screen's depth layers

    fontnumber = 0;
    SETFONTCOLOR (TEXTCOLOR, BORDCOLOR);

    const char *lines[3] = { "A   Select", "B   Back", ingame ? "START   Resume" : "" };
    const int count = ingame ? 3 : 2;
    int y = (120 - count * 24) / 2 + 4;
    for (int i = 0; i < count; i++, y += 24)
    {
        word w, h;
        VW_MeasurePropString (lines[i], &w, &h);
        PrintX = 80 - w / 2;
        PrintY = y;
        VWB_DrawPropString (lines[i]);
    }

    menuStereo = oldStereo;
    curSurface = oldSurf;
    curPitch = oldPitch;
    fontnumber = oldfont;
    fontcolor = oldfc;
    backcolor = oldbc;
    PrintX = oldx;
    PrintY = oldy;
}


////////////////////////////////////////////////////////////////////
//
// Un/Cache a LUMP of graphics
//
////////////////////////////////////////////////////////////////////
void
CacheLump (int lumpstart, int lumpend)
{
    int i;

    for (i = lumpstart; i <= lumpend; i++)
        CA_CacheGrChunk (i);
}


void
UnCacheLump (int lumpstart, int lumpend)
{
    int i;

    for (i = lumpstart; i <= lumpend; i++)
        if (grsegs[i])
            UNCACHEGRCHUNK (i);
}


////////////////////////////////////////////////////////////////////
//
// Draw a window for a menu
//
////////////////////////////////////////////////////////////////////
void
DrawWindow (int x, int y, int w, int h, int wcolor)
{
    menuDepthForce = 1;             // stereo: the red box is pushed in
    VWB_Bar (x, y, w, h, wcolor);
    DrawOutline (x, y, w, h, BORD2COLOR, DEACTIVE);
    menuDepthForce = -1;
}


void
DrawOutline (int x, int y, int w, int h, int color1, int color2)
{
    VWB_Hlin (x, x + w, y, color2);
    VWB_Vlin (y, y + h, x, color2);
    VWB_Hlin (x, x + w, y + h, color1);
    VWB_Vlin (y, y + h, x + w, color1);
}


////////////////////////////////////////////////////////////////////
//
// Setup Control Panel stuff - graphics, etc.
//
////////////////////////////////////////////////////////////////////
void
SetupControlPanel (void)
{
    //
    // CACHE GRAPHICS & SOUNDS
    //
    CA_CacheGrChunk (STARTFONT + 1);
#ifndef SPEAR
    CacheLump (CONTROLS_LUMP_START, CONTROLS_LUMP_END);
#else
    CacheLump (BACKDROP_LUMP_START, BACKDROP_LUMP_END);
#endif

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    fontnumber = 1;
    WindowH = 200;
    if(screenHeight % 200 != 0)
        VL_ClearScreen(0);

    if (!ingame)
        CA_LoadAllSounds ();

    //
    // CENTER MOUSE
    //
    if(IN_IsInputGrabbed())
        IN_CenterMouse();
}

////////////////////////////////////////////////////////////////////
//
// SEE WHICH SAVE GAME FILES ARE AVAILABLE & READ STRING IN
//
////////////////////////////////////////////////////////////////////
void SetupSaveGames()
{
    char name[13];
    char savepath[300];

    strcpy(name, SaveName);

    for(int i = 0; i < LS_MAX; i++)
    {
        name[7] = SlotChar (i);
#ifdef _arch_dreamcast
        // Try to unpack file
        if(DC_LoadFromVMU(name))
        {
#endif
            if(configdir[0])
                snprintf(savepath, sizeof(savepath), "%s/%s", configdir, name);
            else
                strcpy(savepath, name);

            const int handle = open(savepath, O_RDONLY | O_BINARY);
            if(handle >= 0)
            {
                char temp[32];

                SaveGamesAvail[i] = 1;
                memset(temp, 0, sizeof(temp));
                read(handle, temp, 32);
                snprintf(SaveGameNames[i], sizeof(SaveGameNames[i]), "%.31s", temp);
                SaveGameWhen[i] = TakeStamp(temp + 23);
                SaveGameEp[i] = SaveGameMap[i] = -1;
                if (SaveGameWhen[i])
                {
                    SaveGameEp[i] = temp[29];
                    SaveGameMap[i] = temp[30];
                }
                else
                {
                    // an older save: the episode and floor are in the game state that follows the name
                    gametype gs;
                    if (read(handle, &gs, sizeof(gs)) == (int) sizeof(gs)
                        && gs.episode >= 0 && gs.episode < 6 && gs.mapon >= 0 && gs.mapon < 10)
                    {
                        SaveGameEp[i] = gs.episode;
                        SaveGameMap[i] = gs.mapon;
                    }
                }
                close(handle);
            }
#ifdef _arch_dreamcast
            // Remove unpacked version of file
            fs_unlink(name);
        }
#endif
    }
    LSSort ();
}

////////////////////////////////////////////////////////////////////
//
// Clean up all the Control Panel stuff
//
////////////////////////////////////////////////////////////////////
void
CleanupControlPanel (void)
{
    menuStereo = false;             // back to the flat game view
    menuDepthForce = -1;
    ClearBottomScreen ();           // touch screen: logo away (the game draws its own bar again)
#ifndef SPEAR
    UnCacheLump (CONTROLS_LUMP_START, CONTROLS_LUMP_END);
#else
    UnCacheLump (BACKDROP_LUMP_START, BACKDROP_LUMP_END);
#endif

    fontnumber = 0;
}


////////////////////////////////////////////////////////////////////
//
// Handle moving gun around a menu
//
////////////////////////////////////////////////////////////////////
int
HandleMenu (CP_iteminfo * item_i, CP_itemtype * items, void (*routine) (int w))
{
    char key;
    static int redrawitem = 1, lastitem = -1;
    int i, x, y, basey, exit, which, shape;
    int32_t lastBlinkTime, timer;
    ControlInfo ci;


    which = item_i->curpos;
    x = item_i->x & -8;
    basey = item_i->y - 2;
    y = basey + which * 13 + RowGap (item_i, which);

    VWB_DrawPic (x, y, C_CURSOR1PIC);
    SetTextColor (items + which, 1);
    if (redrawitem)
    {
        PrintX = item_i->x + item_i->indent;
        if (rowFontNow) fontnumber = rowFontNow;
        PrintY = item_i->y + which * 13 + RowGap (item_i, which);
        US_Print ((items + which)->string);
    }
    //
    // CALL CUSTOM ROUTINE IF IT IS NEEDED
    //
    if (routine)
        routine (which);
    VW_UpdateScreen ();

    shape = C_CURSOR1PIC;
    timer = 8;
    exit = 0;
    lastBlinkTime = GetTimeCount ();
    IN_ClearKeysDown ();
    SD_StopSound ();                // a sound from the screen before must not run on into this one
    WaitPadRelease ();              // the button that opened or closed the last screen must not count again here
    IN_ProcessEvents ();            // (START also arrives as an Escape key press: read it now, then forget it)
    IN_ClearKeysDown ();
    int tHit = -1;                  // the row the finger is on
    bool tWas = false;              // the finger was down on the last round
    hidScanInput ();
    tWas = (hidKeysHeld () & KEY_TOUCH) != 0;       // a finger that is already down (from the screen before) chooses nothing


    do
    {
        //
        // CHANGE GUN SHAPE
        //
        if ((int32_t)GetTimeCount () - lastBlinkTime > timer)
        {
            lastBlinkTime = GetTimeCount ();
            if (shape == C_CURSOR1PIC)
            {
                shape = C_CURSOR2PIC;
                timer = 8;
            }
            else
            {
                shape = C_CURSOR1PIC;
                timer = 70;
            }
            VWB_DrawPic (x, y, shape);
            if (routine)
                routine (which);
            VW_UpdateScreen ();
        }
        else SDL_Delay(5);

        CheckPause ();

        //
        // SEE IF ANY KEYS ARE PRESSED FOR INITIAL CHAR FINDING
        //
        key = LastASCII;
        if (key)
        {
            int ok = 0;

            if (key >= 'a')
                key -= 'a' - 'A';

            for (i = which + 1; i < item_i->amount; i++)
                if ((items + i)->active && (items + i)->string[0] == key)
                {
                    EraseGun (item_i, items, x, y, which);
                    which = i;
                    DrawGun (item_i, items, x, &y, which, basey, routine);
                    ok = 1;
                    IN_ClearKeysDown ();
                    break;
                }

            //
            // DIDN'T FIND A MATCH FIRST TIME THRU. CHECK AGAIN.
            //
            if (!ok)
            {
                for (i = 0; i < which; i++)
                    if ((items + i)->active && (items + i)->string[0] == key)
                    {
                        EraseGun (item_i, items, x, y, which);
                        which = i;
                        DrawGun (item_i, items, x, &y, which, basey, routine);
                        IN_ClearKeysDown ();
                        break;
                    }
            }
        }

        //
        // GET INPUT
        //
        ReadAnyControl (&ci);
        if (item_i == &LSItems && (ci.dir == dir_North || ci.dir == dir_South))
        {
            // the save list: one long list of which four rows show
            const int at = (lsScroll + which + (ci.dir == dir_South ? 1 : LS_MAX - 1)) % LS_MAX;
            const int was = lsScroll;
            if (at < lsScroll) lsScroll = at;
            if (at > lsScroll + LS_SLOTS - 1) lsScroll = at - (LS_SLOTS - 1);
            EraseGun (item_i, items, x, y, which);
            which = at - lsScroll;
            if (lsScroll != was)
                LSRedrawRows (which);
            DrawGun (item_i, items, x, &y, which, basey, routine);
            TicDelay (20);
            ci.dir = dir_None;
        }
        switch (ci.dir)
        {
                ////////////////////////////////////////////////
                //
                // MOVE UP
                //
            case dir_North:

                EraseGun (item_i, items, x, y, which);

                //
                // ANIMATE HALF-STEP
                //
                if (which && (items + which - 1)->active)
                {
                    y -= 6;
                    DrawHalfStep (x, y);
                }

                //
                // MOVE TO NEXT AVAILABLE SPOT
                //
                do
                {
                    if (!which)
                        which = item_i->amount - 1;
                    else
                        which--;
                }
                while (!(items + which)->active);

                DrawGun (item_i, items, x, &y, which, basey, routine);
                //
                // WAIT FOR BUTTON-UP OR DELAY NEXT MOVE
                //
                TicDelay (20);
                break;

                ////////////////////////////////////////////////
                //
                // MOVE DOWN
                //
            case dir_South:

                EraseGun (item_i, items, x, y, which);
                //
                // ANIMATE HALF-STEP
                //
                if (which != item_i->amount - 1 && (items + which + 1)->active)
                {
                    y += 6;
                    DrawHalfStep (x, y);
                }

                do
                {
                    if (which == item_i->amount - 1)
                        which = 0;
                    else
                        which++;
                }
                while (!(items + which)->active);

                DrawGun (item_i, items, x, &y, which, basey, routine);

                //
                // WAIT FOR BUTTON-UP OR DELAY NEXT MOVE
                //
                TicDelay (20);
                break;
        }

        //
        // TOUCH SCREEN: the menu is on the touch screen, so touching a row moves the highlight onto it (like hovering)
        //
        if (menuStereo && !menuBottomPreview && !menuViewOnTop)
        {
            // touch: the row under the finger lights up; lifting the finger chooses it (the same on every screen)
            hidScanInput ();
            const bool tNow = (hidKeysHeld () & KEY_TOUCH) != 0;
            if (tNow)
            {
                touchPosition tp;
                hidTouchRead (&tp);
                int my = (int) tp.py - 14;                  // (the menu is drawn 14 pixels lower on the touch screen)
                if (item_i == &EpItems)
                    my += 6;                                // a thumbnail starts a little above its row
                if (item_i == &LSItems)
                    my += 6;                                // so does a save slot's rectangle
                int hit = -1;
                const bool onArrows = item_i == &LSItems && (int) tp.px + 40 >= LSM_X - 10 + LSM_W - LS_ARROWW;
                if (onArrows && !tWas)                  // one row per tap on an arrow
                {
                    const int to = lsScroll + (my < LS_TOP (LS_SLOTS / 2) ? -1 : 1);
                    if (to >= 0 && to <= LS_MAX - LS_SLOTS)
                    {
                        lsScroll = to;
                        LSRedrawRows (which);
                        SD_PlaySound (MOVEGUN2SND);
                    }
                }
                for (i = 0; !onArrows && i < item_i->amount; i++)
                {
                    const int ry = basey + i * 13 + RowGap (item_i, i);
                    if (my >= ry && my < ry + 13 + rowPadNow)
                        hit = i;
                }
                if (hit >= 0 && !(items + hit)->active)
                    hit = -1;
                tHit = hit;
                if (hit >= 0 && hit != which)
                {
                    EraseGun (item_i, items, x, y, which);
                    which = hit;
                    DrawGun (item_i, items, x, &y, which, basey, routine);
                }
            }
            else if (tWas && tHit >= 0 && tHit == which)
                exit = 1;
            tWas = tNow;
        }

        if (ci.button0 || Keyboard[sc_Space] || Keyboard[sc_Enter])
            exit = 1;

        if (ci.button1 && !Keyboard[sc_Alt])
            exit = 2;

        // More Options: SELECT on "Secret Hint: Visual" opens the wall picture preview
        if (item_i == &CustItems && which == 0 && (hidKeysHeld () & KEY_SELECT))
            exit = 3;

    }
    while (!exit);


    IN_ClearKeysDown ();

    //
    // ERASE EVERYTHING
    //
    if (lastitem != which)
    {
        VWB_Bar (x - 1, y, 25, 16, BKGDCOLOR);
        PrintX = item_i->x + item_i->indent;
        if (rowFontNow) fontnumber = rowFontNow;
        PrintY = item_i->y + which * 13 + RowGap (item_i, which);
        US_Print ((items + which)->string);
        redrawitem = 1;
    }
    else
        redrawitem = 0;

    if (routine)
        routine (which);
    VW_UpdateScreen ();

    item_i->curpos = which;

    lastitem = which;
    switch (exit)
    {
        case 1:
            //
            // CALL THE ROUTINE
            //
            if ((items + which)->routine != NULL)
            {
                ShootSnd ();
                MenuFadeOut ();
                (items + which)->routine (0);
            }
            return which;

        case 2:
            SD_PlaySound (ESCPRESSEDSND);
            return -1;

        case 3:
            return 100;         // More Options: show the wall picture preview
    }

    return 0;                   // JUST TO SHUT UP THE ERROR MESSAGES!
}


//
// ERASE GUN & DE-HIGHLIGHT STRING
//
void
EraseGun (CP_iteminfo * item_i, CP_itemtype * items, int x, int y, int which)
{
    VWB_Bar (x - 1, y, 25, 16, BKGDCOLOR);
    SetTextColor (items + which, 0);

    PrintX = item_i->x + item_i->indent;
    if (rowFontNow) fontnumber = rowFontNow;
        PrintY = item_i->y + which * 13 + RowGap (item_i, which);
    US_Print ((items + which)->string);
    VW_UpdateScreen ();
}


//
// DRAW HALF STEP OF GUN TO NEXT POSITION
//
void
DrawHalfStep (int x, int y)
{
    VWB_DrawPic (x, y, C_CURSOR1PIC);
    VW_UpdateScreen ();
    SD_PlaySound (MOVEGUN1SND);
    SDL_Delay (8 * 100 / 7);
}


//
// DRAW GUN AT NEW POSITION
//
void
DrawGun (CP_iteminfo * item_i, CP_itemtype * items, int x, int *y, int which, int basey,
         void (*routine) (int w))
{
    VWB_Bar (x - 1, *y, 25, 16, BKGDCOLOR);
    *y = basey + which * 13 + RowGap (item_i, which);
    VWB_DrawPic (x, *y, C_CURSOR1PIC);
    SetTextColor (items + which, 1);

    PrintX = item_i->x + item_i->indent;
    if (rowFontNow) fontnumber = rowFontNow;
        PrintY = item_i->y + which * 13 + RowGap (item_i, which);
    US_Print ((items + which)->string);

    //
    // CALL CUSTOM ROUTINE IF IT IS NEEDED
    //
    if (routine)
        routine (which);
    VW_UpdateScreen ();
    SD_PlaySound (MOVEGUN2SND);
}

////////////////////////////////////////////////////////////////////
//
// DELAY FOR AN AMOUNT OF TICS OR UNTIL CONTROLS ARE INACTIVE
//
////////////////////////////////////////////////////////////////////
void
TicDelay (int count)
{
    ControlInfo ci;

    int32_t startTime = GetTimeCount ();
    do
    {
        SDL_Delay(5);
        ReadAnyControl (&ci);
    }
    while ((int32_t) GetTimeCount () - startTime < count && ci.dir != dir_None);
}


////////////////////////////////////////////////////////////////////
//
// Draw a menu
//
////////////////////////////////////////////////////////////////////
void
DrawMenu (CP_iteminfo * item_i, CP_itemtype * items)
{
    int i, which = item_i->curpos;


    WindowX = PrintX = item_i->x + item_i->indent;
    WindowY = PrintY = item_i->y;
    WindowW = 400;
    WindowH = 240;

    for (i = 0; i < item_i->amount; i++)
    {
        SetTextColor (items + i, which == i);

        if (rowFontNow) fontnumber = rowFontNow;
        PrintY = item_i->y + i * 13 + RowGap (item_i, i);
        if ((items + i)->active)
            US_Print ((items + i)->string);
        else
        {
            SETFONTCOLOR (DEACTIVE, BKGDCOLOR);
            US_Print ((items + i)->string);
            SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
        }

        US_Print ("\n");
    }
}


////////////////////////////////////////////////////////////////////
//
// SET TEXT COLOR (HIGHLIGHT OR NO)
//
////////////////////////////////////////////////////////////////////
void
SetTextColor (CP_itemtype * items, int hlight)
{
    // in a game the top rows of the main menu (Back to Game, Hints, Map, Save Game, End Game) are tinted yellow, full yellow when highlighted
    const bool newVersion = items->routine == CP_Update && updateAvailable;    // "Update Available" is yellow too
    if (newVersion || (ingame && items >= MainShown && items < MainShown + 5 && items->active))
    {
        static int tint = -1;
        if (tint < 0)
            tint = NearPal ((gamepal[TEXTCOLOR].r + gamepal[READHCOLOR].r * 2) / 3,
                            (gamepal[TEXTCOLOR].g + gamepal[READHCOLOR].g * 2) / 3,
                            (gamepal[TEXTCOLOR].b + gamepal[READHCOLOR].b * 2) / 3);
        SETFONTCOLOR (hlight ? READHCOLOR : tint, BKGDCOLOR);
        return;
    }
    if (hlight)
    {
        SETFONTCOLOR (color_hlite[items->active], BKGDCOLOR);
    }
    else
    {
        SETFONTCOLOR (color_norml[items->active], BKGDCOLOR);
    }
}


////////////////////////////////////////////////////////////////////
//
// WAIT FOR CTRLKEY-UP OR BUTTON-UP
//
////////////////////////////////////////////////////////////////////
void
WaitKeyUp (void)
{
    ControlInfo ci;
    while (ReadAnyControl (&ci), ci.button0 |
           ci.button1 |
           ci.button2 | ci.button3 | Keyboard[sc_Space] | Keyboard[sc_Enter] | Keyboard[sc_Escape])
    {
        IN_WaitAndProcessEvents();
    }
}


////////////////////////////////////////////////////////////////////
//
// READ KEYBOARD, JOYSTICK AND MOUSE FOR INPUT
//
////////////////////////////////////////////////////////////////////
void
ReadAnyControl (ControlInfo * ci)
{
    int mouseactive = 0;

    IN_ReadControl (0, ci);

    if (mouseenabled && IN_IsInputGrabbed())
    {
        int mousex, mousey, buttons;
        buttons = SDL_GetMouseState(&mousex, &mousey);
        int middlePressed = buttons & SDL_BUTTON(SDL_BUTTON_MIDDLE);
        int rightPressed = buttons & SDL_BUTTON(SDL_BUTTON_RIGHT);
        buttons &= ~(SDL_BUTTON(SDL_BUTTON_MIDDLE) | SDL_BUTTON(SDL_BUTTON_RIGHT));
        if(middlePressed) buttons |= 1 << 2;
        if(rightPressed) buttons |= 1 << 1;

        if(mousey - CENTERY < -SENSITIVE)
        {
            ci->dir = dir_North;
            mouseactive = 1;
        }
        else if(mousey - CENTERY > SENSITIVE)
        {
            ci->dir = dir_South;
            mouseactive = 1;
        }

        if(mousex - CENTERX < -SENSITIVE)
        {
            ci->dir = dir_West;
            mouseactive = 1;
        }
        else if(mousex - CENTERX > SENSITIVE)
        {
            ci->dir = dir_East;
            mouseactive = 1;
        }

        if(mouseactive)
            IN_CenterMouse();

        if (buttons)
        {
            ci->button0 = buttons & 1;
            ci->button1 = buttons & 2;
            ci->button2 = buttons & 4;
            ci->button3 = false;
            mouseactive = 1;
        }
    }

    if (joystickenabled && !mouseactive)
    {

        int jx, jy, jb;
        jb = IN_JoyButtons ();
        if (jb)
        {
            // 3DS buttons (bit 0 = START is never used here): A = confirm, B = back, X, Y
            ci->button0 = jb & 2;   // A
            ci->button1 = jb & 4;   // B
            ci->button2 = jb & 8;   // X
            ci->button3 = jb & 16;  // Y
        }
    }

    hidScanInput();

    // A / B / X / Y as they are held right now, straight from the 3DS. The other button reader can miss a release and
    // keep a button "held" (B from a sub menu then also answered the next menu, after the next press of anything).
    {
        CppPoll ();                     // (keeps the Circle Pad Pro connected in the menus too)
        const u32 held = hidKeysHeld ();
        ci->button0 = (held & KEY_A) != 0;
        ci->button1 = (held & KEY_B) != 0;
        ci->button2 = (held & KEY_X) != 0;
        ci->button3 = (held & KEY_Y) != 0;
    }

    // a touch on the screen can also show up as a mouse click = the A button. That "blind A" chose rows and flipped
    // switches a second time, so a click that comes from a touch is ignored (the menus read the touch themselves).
    {
        static unsigned int lastTouchMs = 0;
        const unsigned int tnow = SDL_GetTicks();
        if (hidKeysHeld () & KEY_TOUCH)
            lastTouchMs = tnow ? tnow : 1;
        if (lastTouchMs && tnow - lastTouchMs < 300)
            ci->button0 = false;
    }

    u32 kDown = keysDown();
    u32 kHeld = keysHeld();
    if((kHeld & KEY_DOWN) || (kDown & KEY_DOWN))
        ci->dir = dir_South;
    
    if((kHeld & KEY_UP) || (kDown & KEY_UP))
        ci->dir = dir_North;

    if((kHeld & KEY_LEFT) || (kDown & KEY_LEFT))
        ci->dir = dir_West;

    if((kHeld & KEY_RIGHT) || (kDown & KEY_RIGHT))
        ci->dir = dir_East;

    // START while a game is running: close the menu and go straight back to the game,
    // from any sub-menu (it presses "back" every 120 ms until the menu is gone).
    // With no game running (main menu at start-up) START does nothing here.
    // The press that opened the menu is ignored until START has been let go.
    static unsigned int lastCall = 0, lastPulse = 0;
    static bool startArmed = false, startClosing = false;
    unsigned int now = SDL_GetTicks();
    if(now - lastCall > 300 || now - menuEnterTime < 600)
    {
        // just opened (or a long pause): the START press that opened the menu must not close it
        startArmed = false;
        startClosing = false;
    }
    lastCall = now;

    // holding START for 4 seconds in any menu quits the app completely
    static unsigned int holdBegin = 0;
    if(kHeld & KEY_START)
    {
        if(!holdBegin)
            holdBegin = now;
        else if(now - holdBegin >= 4000)
            Quit (NULL);
    }
    else
        holdBegin = 0;

    if(now - menuEnterTime < 600)
        ;
    else if(!(kHeld & KEY_START))
        startArmed = true;
    else if(startArmed && ingame)
    {
        startClosing = true;
        startArmed = false;
        lastPulse = 0;
    }
    if(startClosing && now - lastPulse >= 120)
    {
        ci->button1 = true;
        lastPulse = now;
    }

}


////////////////////////////////////////////////////////////////////
//
// DRAW DIALOG AND CONFIRM YES OR NO TO QUESTION
//
////////////////////////////////////////////////////////////////////
int
Confirm (const char *string)
{
    int xit = 0, x, y, tick = 0, lastBlinkTime;
    int whichsnd[2] = { ESCPRESSEDSND, SHOOTSND };
    ControlInfo ci;

    Message (string);
    IN_ClearKeysDown ();
    WaitKeyUp ();

    //
    // BLINK CURSOR
    //
    x = PrintX;
    y = PrintY;
    lastBlinkTime = GetTimeCount();

    do
    {
        ReadAnyControl(&ci);

        if (GetTimeCount() - lastBlinkTime >= 10)
        {
            switch (tick)
            {
                case 0:
                    VWB_Bar (x, y, 8, 13, TEXTCOLOR);
                    break;
                case 1:
                    PrintX = x;
                    PrintY = y;
                    US_Print ("_");
            }
            VW_UpdateScreen ();
            tick ^= 1;
            lastBlinkTime = GetTimeCount();
        }
        else SDL_Delay(5);

#ifdef SPANISH
    }
    while (!Keyboard[sc_S] && !Keyboard[sc_N] && !Keyboard[sc_Escape]);
#else
    }
    while (!Keyboard[sc_Y] && !Keyboard[sc_N] && !Keyboard[sc_Escape] && !ci.button0 && !ci.button1);
#endif

#ifdef SPANISH
    if (Keyboard[sc_S] || ci.button0)
    {
        xit = 1;
        ShootSnd ();
    }
#else
    if (Keyboard[sc_Y] || ci.button0)
    {
        xit = 1;
        ShootSnd ();
    }
#endif

    IN_ClearKeysDown ();
    WaitKeyUp ();

    SD_PlaySound ((soundnames) whichsnd[xit]);

    return xit;
}

#ifdef JAPAN
////////////////////////////////////////////////////////////////////
//
// DRAW MESSAGE & GET Y OR N
//
////////////////////////////////////////////////////////////////////
int
GetYorN (int x, int y, int pic)
{
    int xit = 0;
    soundnames whichsnd[2] = { ESCPRESSEDSND, SHOOTSND };


    CA_CacheGrChunk (pic);
    VWB_DrawPic (x * 8, y * 8, pic);
    UNCACHEGRCHUNK (pic);
    VW_UpdateScreen ();
    IN_ClearKeysDown ();

    do
    {
        IN_WaitAndProcessEvents();
    }
#ifdef SPANISH
    while (!Keyboard[sc_S] && !Keyboard[sc_N] && !Keyboard[sc_Escape]);
#else
    while (!Keyboard[sc_Y] && !Keyboard[sc_N] && !Keyboard[sc_Escape]);
#endif

#ifdef SPANISH
    if (Keyboard[sc_S])
    {
        xit = 1;
        ShootSnd ();
    }

    while (Keyboard[sc_S] || Keyboard[sc_N] || Keyboard[sc_Escape])
        IN_WaitAndProcessEvents();

#else

    if (Keyboard[sc_Y])
    {
        xit = 1;
        ShootSnd ();
    }

    while (Keyboard[sc_Y] || Keyboard[sc_N] || Keyboard[sc_Escape])
        IN_WaitAndProcessEvents();
#endif

    IN_ClearKeysDown ();
    SD_PlaySound (whichsnd[xit]);
    return xit;
}
#endif


////////////////////////////////////////////////////////////////////
//
// PRINT A MESSAGE IN A WINDOW
//
////////////////////////////////////////////////////////////////////
void
Message (const char *string)
{
    int h = 0, w = 0, mw = 0, i, len = (int) strlen(string);
    fontstruct *font;


    CA_CacheGrChunk (STARTFONT + 1);
    fontnumber = 1;
    font = (fontstruct *) grsegs[STARTFONT + fontnumber];
    h = font->height;
    for (i = 0; i < len; i++)
    {
        if (string[i] == '\n')
        {
            if (w > mw)
                mw = w;
            w = 0;
            h += font->height;
        }
        else
            w += font->width[string[i]];
    }

    if (w + 10 > mw)
        mw = w + 10;

    PrintY = (WindowH / 2) - h / 2;
    PrintX = WindowX = 200 - mw / 2;

    DrawWindow (WindowX - 5, PrintY - 5, mw + 10, h + 10, TEXTCOLOR);
    DrawOutline (WindowX - 5, PrintY - 5, mw + 10, h + 10, 0, HIGHLIGHT);
    SETFONTCOLOR (0, TEXTCOLOR);
    US_Print (string);
    VW_UpdateScreen ();
}

////////////////////////////////////////////////////////////////////
//
// THIS MAY BE FIXED A LITTLE LATER...
//
////////////////////////////////////////////////////////////////////
static int lastmusic;

int
StartCPMusic (int song)
{
    int lastoffs;

    lastmusic = song;
    lastoffs = SD_MusicOff ();
    UNCACHEAUDIOCHUNK (STARTMUSIC + lastmusic);

    SD_StartMusic(STARTMUSIC + song);
    return lastoffs;
}

void
FreeMusic (void)
{
    UNCACHEAUDIOCHUNK (STARTMUSIC + lastmusic);
}


///////////////////////////////////////////////////////////////////////////
//
//      IN_GetScanName() - Returns a string containing the name of the
//              specified scan code
//
///////////////////////////////////////////////////////////////////////////
const char *
IN_GetScanName (ScanCode scan)
{
/*    const char **p;
    ScanCode *s;

    for (s = ExtScanCodes, p = ExtScanNames; *s; p++, s++)
        if (*s == scan)
            return (*p);*/

    return (ScanNames[scan]);
}


///////////////////////////////////////////////////////////////////////////
//
// CHECK FOR PAUSE KEY (FOR MUSIC ONLY)
//
///////////////////////////////////////////////////////////////////////////
void
CheckPause (void)
{
    if (Paused)
    {
        switch (SoundStatus)
        {
            case 0:
                SD_MusicOn ();
                break;
            case 1:
                SD_MusicOff ();
                break;
        }

        SoundStatus ^= 1;
        VW_WaitVBL (3);
        IN_ClearKeysDown ();
        Paused = false;
    }
}


///////////////////////////////////////////////////////////////////////////
//
// DRAW GUN CURSOR AT CORRECT POSITION IN MENU
//
///////////////////////////////////////////////////////////////////////////
void
DrawMenuGun (CP_iteminfo * iteminfo)
{
    int x, y;


    x = iteminfo->x;
    y = iteminfo->y + iteminfo->curpos * 13 - 2 + RowGap (iteminfo, iteminfo->curpos);
    menuDepth = 3;                  // stereo: the gun pops out the most
    VWB_DrawPic (x, y, C_CURSOR1PIC);
    menuDepth = 2;
}


///////////////////////////////////////////////////////////////////////////
//
// DRAW SCREEN TITLE STRIPES
//
///////////////////////////////////////////////////////////////////////////
void
DrawStripes (int y)
{
    menuDepthForce = 0;
#ifndef SPEAR
    VWB_Bar (0, y, 400, 24, 0);
    VWB_Hlin (0, 400 - 1, y + 22, STRIPE);
#else
    VWB_Bar (0, y, 400, 22, 0);
    VWB_Hlin (0, 400 - 1, y + 23, 0);
#endif
    menuDepthForce = -1;
}

void
ShootSnd (void)
{
    SD_PlaySound (SHOOTSND);
}


///////////////////////////////////////////////////////////////////////////
//
// GAME FILES MISSING: a plain, friendly message on the top screen
//
///////////////////////////////////////////////////////////////////////////
// the app carries the free shareware (Episode 1) inside it: copy those files to the SD card, unchanged
static bool CopyShareware (void)
{
    // VSWAP is last: it is the file the game looks for, so it only appears when everything else is there
    static const char *names[8] = { "AUDIOHED", "AUDIOT", "GAMEMAPS", "MAPHEAD", "VGADICT", "VGAGRAPH", "VGAHEAD", "VSWAP" };
    static byte chunk[0x8000];

    mkdir ("/3ds", 0755);
    mkdir ("/3ds/wolf4sdl", 0755);
    mkdir ("/3ds/wolf4sdl/wolf3d", 0755);
    if (R_FAILED (romfsInit ()))
        return false;

    bool ok = true;
    for (int i = 0; i < 8 && ok; i++)
    {
        char from[64], tmp[96], to[96];
        snprintf (from, sizeof (from), "romfs:/%s.WL1", names[i]);
        snprintf (tmp, sizeof (tmp), DATADIR "%s.tmp", names[i]);
        snprintf (to, sizeof (to), DATADIR "%s.wl1", names[i]);

        FILE *in = fopen (from, "rb");
        FILE *out = in ? fopen (tmp, "wb") : NULL;
        ok = out != NULL;
        size_t n;
        while (ok && (n = fread (chunk, 1, sizeof (chunk), in)) > 0)
            ok = fwrite (chunk, 1, n, out) == n;
        if (in)
        {
            ok = ok && !ferror (in);
            fclose (in);
        }
        if (out && fclose (out) != 0)
            ok = false;
        if (ok)
        {
            remove (to);
            ok = rename (tmp, to) == 0;
        }
        if (!ok)
            remove (tmp);
    }
    romfsExit ();
    return ok;
}

// only if the copy fails (SD card full or locked): say so, then close
static void
CannotCopyScreen (void)
{
    gfxInitDefault ();
    hidInit ();
    static PrintConsole top;
    consoleInit (GFX_TOP, &top);

    printf ("\n   WOLF 3D could not write to the SD card.\n\n");
    printf ("   Make some free space and check that the\n");
    printf ("   card is not locked, then start again.\n\n");
    printf ("   Press A to close this message.\n");

    while (aptMainLoop ())
    {
        hidScanInput ();
        if (hidKeysDown () & (KEY_A | KEY_START))
            break;
        gfxFlushBuffers ();
        gfxSwapBuffers ();
        gspWaitForVBlank ();
    }
    hidExit ();
    gfxExit ();
    exit (0);
}

///////////////////////////////////////////////////////////////////////////
//
// CHECK FOR EPISODES
//
///////////////////////////////////////////////////////////////////////////
void
CheckForEpisodes (void)
{
    struct stat statbuf;

    // On Linux like systems, the configdir defaults to $HOME/.wolf4sdl
#if !defined(_WIN32) && !defined(_arch_dreamcast)
    if(configdir[0] == 0)
    {
        // Set config location to home directory for multi-user support
        char *homedir = getenv("HOME");
        if(homedir == NULL)
        {
            Quit("Your $HOME directory is not defined. You must set this before playing.");
        }
        #define WOLFDIR "/.wolf4sdl"
        if(strlen(homedir) + sizeof(WOLFDIR) > sizeof(configdir))
        {
            Quit("Your $HOME directory path is too long. It cannot be used for saving games.");
        }
        snprintf(configdir, sizeof(configdir), "%s" WOLFDIR, homedir);
    }
#endif

    if(configdir[0] != 0)
    {
        // Ensure the config directory exists, one folder at a time: on a new SD card "3ds/wolf4sdl" is not there
        // either, and quitting this early crashed the app instead of showing how to add the game files
        char part[sizeof(configdir)];
        strcpy (part, configdir);
        for (char *p = part + 1; *p; p++)
            if (*p == '/')
            {
                *p = 0;
                if (stat (part, &statbuf) != 0)
                    mkdir (part, 0755);
                *p = '/';
            }
        if (stat (configdir, &statbuf) != 0)
            mkdir (configdir, 0755);
    }

//
// JAPANESE VERSION
//
#ifdef JAPAN
#ifdef JAPDEMO
    if(!stat(DATADIR "vswap.wj1", &statbuf))
    {
        strcpy (extension, "wj1");
        numEpisodesMissing = 5;
#else
    if(!stat(DATADIR "vswap.wj6", &statbuf))
    {
        strcpy (extension, "wj6");
#endif
        strcat (configname, extension);
        strcat (SaveName, extension);
        strcat (demoname, extension);
        EpisodeSelect[1] =
            EpisodeSelect[2] = EpisodeSelect[3] = EpisodeSelect[4] = EpisodeSelect[5] = 1;
    }
    else
        Quit ("NO JAPANESE WOLFENSTEIN 3-D DATA FILES to be found!");
    strcpy (graphext, extension);
    strcpy (audioext, extension);
#else

//
// ENGLISH
//
#ifdef UPLOAD
    if(!stat(DATADIR "vswap.wl1", &statbuf))
    {
        strcpy (extension, "wl1");
        numEpisodesMissing = 5;
    }
    else
        Quit ("NO WOLFENSTEIN 3-D DATA FILES to be found!");
#else
#ifndef SPEAR
    if(!stat(DATADIR "vswap.wl6", &statbuf))
    {
        strcpy (extension, "wl6");
        NewEmenu[2].active =
            NewEmenu[4].active =
            NewEmenu[6].active =
            NewEmenu[8].active =
            NewEmenu[10].active =
            EpisodeSelect[1] =
            EpisodeSelect[2] = EpisodeSelect[3] = EpisodeSelect[4] = EpisodeSelect[5] = 1;
    }
    else
    {
        if(!stat(DATADIR "vswap.wl3", &statbuf))
        {
            strcpy (extension, "wl3");
            numEpisodesMissing = 3;
            NewEmenu[2].active = NewEmenu[4].active = EpisodeSelect[1] = EpisodeSelect[2] = 1;
        }
        else
        {
            if(!stat(DATADIR "vswap.wl1", &statbuf))
            {
                strcpy (extension, "wl1");
                numEpisodesMissing = 5;
            }
            else
            {
                if (!CopyShareware ())      // no game files at all: set up the free Episode 1
                    CannotCopyScreen ();
                strcpy (extension, "wl1");
                numEpisodesMissing = 5;
            }
        }
    }
#endif
#endif


#ifdef SPEAR
#ifndef SPEARDEMO
    if(param_mission == 0)
    {
        if(!stat(DATADIR "vswap.sod", &statbuf))
            strcpy (extension, "sod");
        else
            Quit ("NO SPEAR OF DESTINY DATA FILES TO BE FOUND!");
    }
    else if(param_mission == 1)
    {
        if(!stat(DATADIR "vswap.sd1", &statbuf))
            strcpy (extension, "sd1");
        else
            Quit ("NO SPEAR OF DESTINY DATA FILES TO BE FOUND!");
    }
    else if(param_mission == 2)
    {
        if(!stat(DATADIR "vswap.sd2", &statbuf))
            strcpy (extension, "sd2");
        else
            Quit ("NO SPEAR OF DESTINY DATA FILES TO BE FOUND!");
    }
    else if(param_mission == 3)
    {
        if(!stat(DATADIR "vswap.sd3", &statbuf))
            strcpy (extension, "sd3");
        else
            Quit ("NO SPEAR OF DESTINY DATA FILES TO BE FOUND!");
    }
    else
        Quit ("UNSUPPORTED MISSION!");
    strcpy (graphext, "sod");
    strcpy (audioext, "sod");
#else
    if(!stat(DATADIR "vswap.sdm", &statbuf))
    {
        strcpy (extension, "sdm");
    }
    else
        Quit ("NO SPEAR OF DESTINY DEMO DATA FILES TO BE FOUND!");
    strcpy (graphext, "sdm");
    strcpy (audioext, "sdm");
#endif
#else
    strcpy (graphext, extension);
    strcpy (audioext, extension);
#endif

    strcat (configname, extension);
    strcat (SaveName, extension);
    strcat (demoname, extension);

#ifndef SPEAR
#ifndef GOODTIMES
    strcat (helpfilename, extension);
#endif
    strcat (endfilename, extension);
#endif
#endif
}
