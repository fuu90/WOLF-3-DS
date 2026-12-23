//
// WL_MENU.H
//
#ifdef SPEAR

#define BORDCOLOR       0x99
#define BORD2COLOR      0x93
#define DEACTIVE        0x9b
#define BKGDCOLOR       0x9d
//#define STRIPE                0x9c

#define MenuFadeOut()   VL_FadeOut(0,255,0,0,51,10)

#else

#define BORDCOLOR       0x29
#define BORD2COLOR      0x23
#define DEACTIVE        0x2b
#define BKGDCOLOR       0x2d
#define STRIPE          0x2c

#define MenuFadeOut()   VL_FadeOut(0,255,43,0,0,10)

#endif

#define READCOLOR       0x4a
#define READHCOLOR      0x47
#define VIEWCOLOR       0x7f
#define TEXTCOLOR       0x17
#define HIGHLIGHT       0x13
#define MenuFadeIn()    VL_FadeIn(0,255,gamepal,10)


#define MENUSONG        WONDERIN_MUS

#ifndef SPEAR
#define INTROSONG       NAZI_NOR_MUS
#else
#define INTROSONG       XTOWER2_MUS
#endif

void DrawMenuPrompts (int wx, int wy, int ww, int wh);

#define SENSITIVE       60
#define CENTERX         ((int) screenWidth / 2)
#define CENTERY         ((int) screenHeight / 2)

#define MENU_X  (CENTERX - 81)
#define MENU_Y  55
#define MENU_W  178
#ifndef SPEAR
#ifndef GOODTIMES
#define MENU_H  13*12+6
#else
#define MENU_H  13*10+6      // Load/Save/End Game are in the Game menu, Change View in More Options
#endif
#else
#define MENU_H  13*10+6
#endif

#define SM_X    (CENTERX - 117)
#define SM_W    250

#define SM_Y1   20
#define SM_H1   4*13-7
#define SM_Y2   SM_Y1+5*13
#define SM_H2   4*13-7
#define SM_Y3   SM_Y2+5*13
#define SM_H3   3*13-7

#define CTL_X   CENTERX - (160 - 24)
#ifdef JAPAN
#define CTL_Y   70
#else
#define CTL_Y   86
#endif
#define CTL_W   284
#define CTL_H   60

#define LSM_X   (CENTERX - 140)
#define LSM_Y   lsmY
extern int lsmY;            // top row of the Load/Save list (set when the screen is drawn)
#define LSM_W   300
#define LS_SLOTS 4                  // save slots on the screen at once
#define LS_MAX   12                 // save slots in all (the list scrolls)
#define LS_ARROWW 30                // room at the right of the list for the scroll arrows
#define LS_PITCH 34                 // from one slot to the next
#define LS_RECT  26                 // height of a slot's rectangle (the rest is the space between them)
#define LS_TOP(w) (LSM_Y - 6 + (w) * LS_PITCH)      // top of slot w's rectangle
#define LS_PAD   10                 // space inside the red box, above the first slot and below the last
#define LSM_TOP  (LS_TOP (0) - LS_PAD)
#define LSM_H   ((LS_SLOTS - 1) * LS_PITCH + LS_RECT + 2 * LS_PAD)

#define LP_PAD  8                       // extra space between the rows of the list screens (difficulty, hints, map)
#define LP_PITCH (13 + LP_PAD)
#define NM_X    (CENTERX - 135)
#define NM_Y    26
#define NM_W    280
#define NM_H    (LP_PITCH*4+15)

#define NE_X    64                  // as wide as the other big lists, in the middle of the touch screen
#define NE_Y    36
#define NE_W    272
#define NE_H    154

#define CST_X           20
#define CST_Y           48
#define CST_START       60
#define CST_SPC 60



//
// TYPEDEFS
//
typedef struct {
                short x,y,amount,curpos,indent;
                } CP_iteminfo;

#pragma pack(0)
typedef struct {
                short active;
                char string[36];
                int (* routine)(int temp1);
                } CP_itemtype;
#pragma pack(1)

typedef struct {
                short allowed[4];
                } CustomCtrls;

extern CP_itemtype MainMenu[];
extern CP_iteminfo MainItems;

//
// FUNCTION PROTOTYPES
//

void US_ControlPanel(ScanCode);

void EnableEndGameMenuItem();

void SetupControlPanel(void);
void SetupSaveGames();
void CleanupControlPanel(void);

void DrawMenu(CP_iteminfo *item_i,CP_itemtype *items);
int  HandleMenu(CP_iteminfo *item_i,
                CP_itemtype *items,
                void (*routine)(int w));
void ClearMScreen(void);
void DrawWindow(int x,int y,int w,int h,int wcolor);
void DrawOutline(int x,int y,int w,int h,int color1,int color2);
void WaitKeyUp(void);
void ReadAnyControl(ControlInfo *ci);
void TicDelay(int count);
void CacheLump(int lumpstart,int lumpend);
void UnCacheLump(int lumpstart,int lumpend);
int StartCPMusic(int song);
int  Confirm(const char *string);
void Message(const char *string);
void CheckPause(void);
void ShootSnd(void);
void CheckSecretMissions(void);
void BossKey(void);

void DrawGun(CP_iteminfo *item_i,CP_itemtype *items,int x,int *y,int which,int basey,void (*routine)(int w));
void DrawHalfStep(int x,int y);
void EraseGun(CP_iteminfo *item_i,CP_itemtype *items,int x,int y,int which);
void SetTextColor(CP_itemtype *items,int hlight);
void DrawMenuGun(CP_iteminfo *iteminfo);
void DrawStripes(int y);

void DefineMouseBtns(void);
void DefineJoyBtns(void);
void DefineKeyBtns(void);
void DefineKeyMove(void);
void EnterCtrlData(int index,CustomCtrls *cust,void (*DrawRtn)(int),void (*PrintRtn)(int),int type);

void DrawMainMenu(void);
void DrawSoundMenu(void);
void DrawLoadSaveScreen(int loadsave);
void DrawNewEpisode(void);
void DrawNewGame(void);
void DrawChangeView(int view);
void DrawMouseSens(void);
void DrawCtlScreen(void);
void DrawCustomScreen(void);
void DrawLSAction(int which);
void DrawCustMouse(int hilight);
void DrawCustJoy(int hilight);
void DrawCustKeybd(int hilight);
void DrawCustKeys(int hilight);
void PrintCustMouse(int i);
void PrintCustJoy(int i);
void PrintCustKeybd(int i);
void PrintCustKeys(int i);

void PrintLSEntry(int w,int color);
void TrackWhichGame(int w);
void DrawNewGameDiff(int w);
void FixupCustom(int w);

int CP_NewGame(int);
int CP_Sound(int);
int CP_WallPress(int);
int CP_GameMenu(int);
int CP_Hints(int);
int CP_MapMenu(int);
void MakeSaveName(char *out);
// the time of a save or high score, kept in the unused end of its name field
void MakeStamp (uint32_t when, char *out);              // "9.46PM 12 Dec 26" ("" for 0)
void SetScoreStamp (char *name);                        // name: a HighScore name, stamped with now
uint32_t GetScoreStamp (const char *name);
void FitText (const char *in, int maxW, char *out, int size);   // cut to fit a column (small font set)
bool AskName(char *name, const char *title);   // on-screen keyboard; false = cancelled
void DrawWallMenu(void);
int  CP_LoadGame(int quick);
int  CP_SaveGame(int quick);
int CP_Control(int);
int CP_ChangeView(int);
int CP_ExitOptions(int);
int CP_Quit(int);
int CP_Update(int);
int CP_ViewScores(int);
int  CP_EndGame(int);
int  CP_CheckQuick(ScanCode scancode);
int CustomControls(int);
int MouseSensitivity(int);

void CheckForEpisodes(void);

void FreeMusic(void);


enum {MOUSE,JOYSTICK,KEYBOARDBTNS,KEYBOARDMOVE};        // FOR INPUT TYPES

enum menuitems
{
        backtodemo,         // "Back to Game": only shown while a game is running
        hintsmenu,          // "Hints": only shown while a game is running
        mapmenu,            // "Map": only shown while a game is running
        newgame,            // becomes "Save Game" while a game is running
        endgamemenu,        // "End Game": only shown while a game is running
        newingame,          // "New Game" while a game is running
        gamemenu,           // "Load Game"
        soundmenu,
        control,
        wallpress,          // "More Options"
        viewscores,         // "High Scores"
        updatemenu,         // "Check for Updates"

#ifndef GOODTIMES
#ifndef SPEAR
        readthis,
#endif
#endif

        quit
};

extern int MainMenuFirst;   // 0 while a game is running (Back to Game, Hints and Map are shown), otherwise 3

//
// WL_INTER
//
typedef struct {
                int kill,secret,treasure;
                int32_t time;
                } LRstruct;

extern LRstruct LevelRatios[];

void Write (int x,int y,const char *string);
void NonShareware(void);
int GetYorN(int x,int y,int pic);
