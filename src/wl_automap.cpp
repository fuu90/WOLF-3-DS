////////////////////////////////////////////////////////////////////
//
// WL_AUTOMAP.CPP
//
// Optional extras (all switched in More Options):
//   - a very faint colour tint on secret walls (some a little warmer, some a little cooler)
//   - a very faint sound near secret walls
//   - a self-revealing map on the touch screen
//
////////////////////////////////////////////////////////////////////

#include "wl_def.h"
#pragma hdrstop

bool secretVisual = true;        // Customise Hints: secret walls look different
int  hintPreset   = 7;           // 0 I'm a Dumbass, 1 Obvious, 2 Just Listen, 3 Listen Closely, 4 Just Look, 5 OG, 6 Custom, 7 Look Closely Listen Later (default)
// the Custom settings (edited in Customise Hints; never lost when another preset is picked)
bool cVisual = true, cOn = true;
int  cWhen = 0, cVol = 1, cFreq = 1, cReach = 0;
bool customInit = false;
bool audioOn      = true;        // Customise Hints: audio hint on / off
int  audioWhen    = 2;           // 0 Same Room, 1 Vague, 2 Very Vague
int  srVol        = 1;           // Same Room: volume 0 low, 1 medium, 2 high
int  srFreq       = 1;           // Same Room: how often 0 slow, 1 normal, 2 fast
int  srReach      = 0;           // Same Room: 0 whole room, 1 within 5 tiles
bool autoMapOn    = true; 
bool mapZoom      = true;                   // Touch Screen Map: only the area around the player, always facing up
bool mapShown     = false;

static byte     seen[MAPSIZE][MAPSIZE];     // 1 = the player has seen this tile
static byte     looked[MAPSIZE][MAPSIZE];   // 1 = seen by the player and the walls next to it noted: nothing left to do
static byte     mark[MAPSIZE][MAPSIZE];     // 1 = wall the player tried to use, 2 = secret that was found
static byte     hinted[MAPSIZE][MAPSIZE];   // how often the secret-wall sound played for this wall
static byte     statSeen[MAXSTATS];         // 1 = the player has seen this item
static byte     scanZone[MAPSIZE][MAPSIZE]; // tiles the last sound scan could reach (at most 2 rooms away)
static byte     pingZone[MAPSIZE][MAPSIZE]; // the same, kept for the map while a ping is shown
static byte     beenIn[MAPSIZE][MAPSIZE];   // 1 = floor of a room the player has been inside
static unsigned pingZoneUntil = 0;          // time when the ping highlight on the map ends (0 = none)
static unsigned pingLength = 3600;          // how long that highlight stays (ms)
static unsigned mapVersion = 1;             // goes up whenever the map picture has to be drawn again
static unsigned frameNo = 0;
bool AutoMapPinging (void)                  // a ping is being shown on the map right now
{
    return pingZoneUntil != 0;
}

static bool ZoneOn (void)                   // the ping highlight flashes 3 times: on, off, on, off, on, off (0.6 s each)
{
    if (!pingZoneUntil)
        return false;
    if (pingLength > 3600)      // Slow Map: no blinking (a redraw could miss it), lit for three map pictures
        return true;
    const int t = (int) (SDL_GetTicks () - (pingZoneUntil - 3600));
    const int phase = t / 600;
    return t >= 0 && phase < 6 && !(phase & 1);
}
static unsigned lastHintTime = 0;
// Look Closely, Listen Later: walking away before the ping makes the next wait shorter
static word     firstWait[MAPSIZE][MAPSIZE];    // the wait (ms) picked the first time for this secret
static byte     walkedAway[MAPSIZE][MAPSIZE];   // 1 = the player left before it pinged
int hintDelay = 0;                              // "Desperate Search" (sound): 0 off, 1 after 5 s, 2 after 1 min, 3 after 2 min (counted from entering the secret's room), 4 once the exit elevator has been reached
static bool endReached = false;
static unsigned nearT[MAPSIZE][MAPSIZE];        // when the player first came near this secret (0 = not yet)
static bool sndOnce = true;                      // the ping plays only once per secret wall
static bool sndDir = false;                      // sound comes from the direction of the wall
int secretTotal = 0, secretHitsShown = 0;
static int secretHitsNow = 0;

void AutoMapNewLevel (void)
{
    memset (seen, 0, sizeof (seen));
    memset (looked, 0, sizeof (looked));
    memset (beenIn, 0, sizeof (beenIn));
    memset (mark, 0, sizeof (mark));
    memset (hinted, 0, sizeof (hinted));
    memset (firstWait, 0, sizeof (firstWait));
    memset (walkedAway, 0, sizeof (walkedAway));
    memset (nearT, 0, sizeof (nearT));
    endReached = false;
    memset (statSeen, 0, sizeof (statSeen));
    secretTotal = 0;
    for (int y = 0; y < MAPSIZE; y++)
        for (int x = 0; x < MAPSIZE; x++)
            if (MAPSPOT (x, y, 1) == PUSHABLETILE)
                secretTotal++;
    mapShown = false;
    lastHintTime = 0;
    memset (pingZone, 0, sizeof (pingZone));
    memset (scanZone, 0, sizeof (scanZone));
    pingZoneUntil = 0;
    mapVersion++;
}

void AutoMapChecked (int x, int y)
{
    if (x < 0 || y < 0 || x >= MAPSIZE || y >= MAPSIZE || mark[x][y])
        return;
    mark[x][y] = 1;
    seen[x][y] = 1;
    mapVersion++;
}

void AutoMapSecretFound (int x, int y)
{
    if (x < 0 || y < 0 || x >= MAPSIZE || y >= MAPSIZE)
        return;
    mark[x][y] = 2;
    seen[x][y] = 1;
    mapVersion++;
}

////////////////////////////////////////////////////////////////////
//
// SECRET WALL: VISUAL HINT
// The 3D drawing asks if a wall is a secret one, and draws it with a
// slightly warmer or cooler colour.
//
////////////////////////////////////////////////////////////////////

// 0 = not a secret wall (or the hint is off); otherwise a number that is the same every time for this wall.
// It decides which hue the small patch gets, and where on the wall picture the patch sits.
// nearT = when the player first stood in the same room as this secret
static bool DelayOK (int x, int y)
{
    return true;                // Desperate Search is switched off for now (the code below is kept for later)
    static const unsigned ms[4] = { 0, 5000, 60000, 120000 };
    int d = hintDelay;
    if (hintPreset == 7 && d < 2)
        d = 2;                  // Look Closely, Listen Later: always at least a minute
    if (d == 0)
        return true;
    if (d >= 4)
        return endReached;
    return nearT[x][y] && SDL_GetTicks () - nearT[x][y] >= ms[d];
}

// sound: the harder presets (not I'm a Dumbass / Obvious) stay silent until the player has entered the secret's room
static bool AudioOK (int x, int y)
{
    if (hintPreset >= 1 && !nearT[x][y])
        return false;
    return DelayOK (x, y);
}

int SecretWallAt (int x, int y)
{
    if (!secretVisual || x < 0 || y < 0 || x >= MAPSIZE || y >= MAPSIZE)
        return 0;
    if (pwallstate && tilemap[x][y] == BIT_WALL)        // the wall that is sliding: quick back and forth, then the real picture
    {
        if (pwallstate >= 56 || ((pwallstate / 14) & 1))      // only 4 quick switches at the start (alt, real, alt, real), then the real picture
            return 0;
        secretHitsNow++;
        unsigned h = (unsigned) (pwallx * 73856093) ^ (unsigned) (pwally * 19349663);
        h ^= h >> 13;
        h *= 0x5bd1e995u;
        h ^= h >> 15;
        return 1 + (int) (h & 0xFFFFF);
    }
    if (MAPSPOT (x, y, 1) != PUSHABLETILE || tilemap[x][y] == 0)
        return 0;

    secretHitsNow++;
    unsigned h = (unsigned) (x * 73856093) ^ (unsigned) (y * 19349663);
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return 1 + (int) (h & 0xFFFFF);
}

// The one alt for every secret wall picture: the hue of every colour turned by 20% of the colour wheel
// (72 degrees), same brightness. Grey colours get a little saturation first so they turn too.
// Each colour then becomes the closest palette colour.
static byte hintTable[256];
static bool hintReady = false;

static void RgbToHsv (float r, float g, float b, float &h, float &s, float &v)
{
    const float mx = fmaxf (r, fmaxf (g, b)), mn = fminf (r, fminf (g, b)), d = mx - mn;
    v = mx;
    s = mx > 0 ? d / mx : 0;
    if (d <= 0) { h = 0; return; }
    if (mx == r)      h = fmodf ((g - b) / d, 6.0f);
    else if (mx == g) h = (b - r) / d + 2.0f;
    else              h = (r - g) / d + 4.0f;
    h *= 60.0f;
    if (h < 0) h += 360.0f;
}

static void HsvToRgb (float h, float s, float v, float &r, float &g, float &b)
{
    const float c = v * s, x = c * (1.0f - fabsf (fmodf (h / 60.0f, 2.0f) - 1.0f)), m = v - c;
    float rr = 0, gg = 0, bb = 0;
    if (h < 60)       { rr = c; gg = x; }
    else if (h < 120) { rr = x; gg = c; }
    else if (h < 180) { gg = c; bb = x; }
    else if (h < 240) { gg = x; bb = c; }
    else if (h < 300) { rr = x; bb = c; }
    else              { rr = c; bb = x; }
    r = rr + m; g = gg + m; b = bb + m;
}

byte HintPixel (byte col, int, int, int)
{
    if (!hintReady)
    {
        for (int i = 0; i < 256; i++)
        {
            float h, s, v, r, g, b;
            RgbToHsv (gamepal[i].r / 255.0f, gamepal[i].g / 255.0f, gamepal[i].b / 255.0f, h, s, v);
            if (s < 0.25f)
                s = 0.25f;
            h = fmodf (h + 72.0f, 360.0f);
            HsvToRgb (h, s, v, r, g, b);
            const int tr = (int) (r * 255), tg = (int) (g * 255), tb = (int) (b * 255);
            int best = i, bestDist = 1 << 30;
            for (int j = 0; j < 256; j++)
            {
                const int dr = gamepal[j].r - tr, dg = gamepal[j].g - tg, db = gamepal[j].b - tb;
                const int d = dr * dr + dg * dg + db * db;
                if (d < bestDist) { bestDist = d; best = j; }
            }
            hintTable[i] = (byte) best;
        }
        hintReady = true;
    }
    return hintTable[col];
}

////////////////////////////////////////////////////////////////////
//
// SECRET WALL: SOUND HINT (More Options: Off / Obvious / Subtle)
// A tick sound, from the direction of the wall, when a secret wall is in the
// room the player is in (doors close a room).
//   Obvious: anywhere in the room. The bigger the room, the louder and the
//            more often (small rooms: softer and less often).
//   Subtle:  only within 5 tiles of the wall, every few seconds, softer than
//            Obvious, the same in every room.
//
////////////////////////////////////////////////////////////////////

// Presets, easiest to hardest. Sounds: Same Room / Vague (about 7x7 tiles) / Very Vague (about 15x15 tiles).
//   0 I'm a Dumbass: picture + Same Room (volume 100, ping every 4.5 s, 12 pings per wall)
//   1 Obvious:       picture + Vague (volume 80, first ping after 2-5 s, then every 5 s)
//   2 Just Listen:   no picture + Same Room (volume 90, every 5 s, 10 pings per wall)
//   3 Listen Closely:no picture + Very Vague (volume 70, first ping after 5-9 s, then every 8 s)
//   4 Just Look:     picture only, silent        5 OG: nothing        6 Custom: Picture On/Off + one of the sounds
int sndVol = 64, sndCap = 12, sndRadius = 7;         // (start values = preset 7)
unsigned sndGap = 15000, sndFirstMin = 10000, sndFirstMax = 20000;

static void SetSound (int mode, int vol, unsigned gap, unsigned f1, unsigned f2, int cap)
{
    sndOnce = false;
    sndDir = mode <= 1 && !(mode == 1 && vol < 80);     // only Same Room and Obvious have direction
    audioOn = mode >= 0;
    audioWhen = mode < 0 ? 0 : mode;
    sndVol = vol; sndGap = gap; sndFirstMin = f1; sndFirstMax = f2; sndCap = cap;
}

void ApplyHintPreset (int p)
{
    if (p == 2 || p == 0)
        p = 1;                  // the old Just Listen and I'm a Dumbass became I'm a Moron (was Obvious)
    hintPreset = p;
    switch (p)
    {
        case 0: secretVisual = true;  SetSound (0, 100, 4500, 0, 0, 12); break;
        case 1: secretVisual = true;  SetSound (1, 80, 5000, 2000, 5000, 12); break;
        case 2: secretVisual = false; SetSound (2, 50, 8000, 3000, 6000, 12); sndDir = false; break;
        case 3: secretVisual = false; SetSound (2, 20, 15000, 6000, 9000, 12); sndDir = false; break;
        case 4: secretVisual = true;  SetSound (-1, 100, 4500, 0, 0, 12); break;
        case 5: secretVisual = false; SetSound (-1, 100, 4500, 0, 0, 12); break;
        case 7: secretVisual = true;  SetSound (2, 64, 15000, 10000, 20000, 12); sndDir = false; sndOnce = true; break;     // Look Closely, Listen Later
        default:                        // Custom: Picture On/Off and one sound (the Dumbass / Obvious / Listen Closely sounds)
            hintPreset = 6;
            secretVisual = cVisual;
            if (!cOn)            SetSound (-1, 100, 4500, 0, 0, 12);
            else if (cWhen == 0) SetSound (0, 100, 4500, 0, 0, 12);
            else if (cWhen == 1) SetSound (1, 80, 5000, 2000, 5000, 12);
            else               { SetSound (2, 20, 15000, 6000, 9000, 12); sndDir = false; }
            break;
    }
}

void CustomFromActive (void)
{
    cVisual = secretVisual; cOn = audioOn; cWhen = audioWhen;
    customInit = true;
}

void ApplyHintFromOldAudio (int oldAudio)      // config files before the hint presets: 0 off, 1 obvious, 2 subtle
{
    if (oldAudio == 0)
    {
        audioOn = false;
        return;
    }
    audioOn = true;
    audioWhen = 0;
}

static byte roomSeen[MAPSIZE][MAPSIZE];
extern int leftchannel, rightchannel;
void SetSoundLoc (fixed gx, fixed gy);

static void HintPing (int tx, int ty, int vol)
{
    hintVolume = vol;
    // the ping comes from the direction of the wall (left / right volume like the game's own sounds)
    SetSoundLoc (((fixed) tx << TILESHIFT) + (TILEGLOBAL / 2), ((fixed) ty << TILESHIFT) + (TILEGLOBAL / 2));
    if (sndDir)
        SD_PlayHintTone (leftchannel, rightchannel, hintVolume);
    else
    {
        // centred: no direction. Look Closely, Listen Later is not made quieter a second time by the distance.
        const int mid = hintPreset == 7 ? 0 : (leftchannel + rightchannel) / 2;
        SD_PlayHintTone (mid, mid, hintVolume);
    }
}

// a wall tile that is still a secret (pushwall not yet pushed)
static bool IsSecretWall (int x, int y)
{
    return tilemap[x][y] && !(tilemap[x][y] & BIT_DOOR) && MAPSPOT (x, y, 1) == PUSHABLETILE;
}

// The nearest secret wall that is at most 2 rooms away (rooms are closed by doors; walking through a door = one room further)
// and inside the square of radius R around the player. Walls do not count: only places you can walk to.
static bool FindNearbySecret (int px, int py, int R, int &bestX, int &bestY, int &bestLevel)
{
    static byte seenT[MAPSIZE][MAPSIZE];
    static short qa[MAPSIZE * MAPSIZE], qb[MAPSIZE * MAPSIZE];      // x,y packed: x * 256 + y
    memset (seenT, 0, sizeof (seenT));
    short *cur = qa, *nxt = qb;
    int curN = 0, nxtN = 0;
    cur[curN++] = (short) (px * 256 + py);
    seenT[px][py] = 1;
    bestX = bestY = -1;
    bestLevel = 0;
    float bestDist = 1e9f;
    static const int dx4[4] = { 1, -1, 0, 0 }, dy4[4] = { 0, 0, 1, -1 };
    for (int level = 0; level <= 2; level++)
    {
        for (int head = 0; head < curN; head++)
        {
            const int x = cur[head] / 256, y = cur[head] & 255;
            for (int k = 0; k < 4; k++)
            {
                const int nx = x + dx4[k], ny = y + dy4[k];
                if (nx < 1 || ny < 1 || nx >= MAPSIZE - 1 || ny >= MAPSIZE - 1)
                    continue;
                if (nx < px - R || nx > px + R || ny < py - R || ny > py + R)
                    continue;
                if (tilemap[nx][ny])
                {
                    if (tilemap[nx][ny] & BIT_DOOR)
                    {
                        if (level < 2 && !seenT[nx][ny])        // a door leads to the next room
                        {
                            seenT[nx][ny] = 1;
                            nxt[nxtN++] = (short) (nx * 256 + ny);
                        }
                    }
                    else if (IsSecretWall (nx, ny) && AudioOK (nx, ny) && !(sndOnce && hinted[nx][ny]))
                    {
                        const float d = (float) ((nx - px) * (nx - px) + (ny - py) * (ny - py));
                        if (d < bestDist) { bestDist = d; bestX = nx; bestY = ny; bestLevel = level; }
                    }
                    continue;
                }
                if (!seenT[nx][ny])
                {
                    seenT[nx][ny] = 1;
                    if (curN < MAPSIZE * MAPSIZE - 1)
                        cur[curN++] = (short) (nx * 256 + ny);
                }
            }
        }
        short *t = cur; cur = nxt; nxt = t;         // next room
        curN = nxtN; nxtN = 0;
    }
    memcpy (scanZone, seenT, sizeof (scanZone));
    return bestX >= 0;
}

static void SecretAudio (void)
{
    static bool vagueIn = false;
    static unsigned vagueNext = 0;
    static unsigned lastPing = 0;
    static int waitX = -1, waitY = -1;  // the secret whose wait is running
    const unsigned PAIRGAP = 7000;      // Look Closely, Listen Later: a second secret nearby follows the first this soon

    if (playstate != ex_stillplaying || gamestate.health <= 0)
        return;
    if (DigiMode == sds_Off)
        return;

    const unsigned now = SDL_GetTicks ();
    const int px = player->tilex, py = player->tiley;
    if (px < 1 || py < 1 || px >= MAPSIZE - 1 || py >= MAPSIZE - 1)
        return;

    if (audioWhen != 0)
    {
        // VAGUE / VERY VAGUE: a secret wall at most 2 rooms away (and inside a square around the player).
        // The first ping comes after a random wait, then it repeats at a steady beat (or only once).
        const int R = audioWhen == 1 ? 7 : 15;
        static unsigned lastScan = 0;
        static int cacheX = -1, cacheY = -1, cacheLevel = 0;
        if (now - lastScan >= 300)
        {
            lastScan = now;
            FindNearbySecret (px, py, R, cacheX, cacheY, cacheLevel);
        }
        int bestX = cacheX, bestY = cacheY;
        if (bestX >= 0 && (!IsSecretWall (bestX, bestY) || (sndOnce && hinted[bestX][bestY])))
            bestX = bestY = -1;
        if (bestX < 0)
        {
            if (hintPreset == 7 && vagueIn && waitX >= 0 && !hinted[waitX][waitY])
                walkedAway[waitX][waitY] = 1;       // left the area before the ping
            waitX = waitY = -1;
            vagueIn = false;
            return;
        }
        if (!vagueIn)
        {
            vagueIn = true;
            unsigned wait = sndFirstMin + (unsigned) (rand () % (int) (sndFirstMax - sndFirstMin + 1));
            if (hintPreset == 7)
            {
                waitX = bestX;
                waitY = bestY;
                if (!firstWait[bestX][bestY])
                    firstWait[bestX][bestY] = (word) wait;
                // every return after leaving waits half of the first wait
                wait = firstWait[bestX][bestY] / (walkedAway[bestX][bestY] ? 2 : 1);
            }
            vagueNext = now + wait;
            if (hintPreset == 7 && lastPing && now - lastPing < PAIRGAP * 4     // just pinged here: no long wait again
                && (int) (lastPing + PAIRGAP - vagueNext) < 0)
                vagueNext = lastPing + PAIRGAP;
        }
        if ((int) (now - vagueNext) < 0)
            return;
        vagueNext = now + (hintPreset == 7 ? PAIRGAP : sndGap);
        lastPing = now ? now : 1;
        waitX = waitY = -1;
        hinted[bestX][bestY]++;
        // quieter with distance: 100% in your room, 60% one room away, 30% two rooms away.
        // Look Closely, Listen Later stays easy to hear: 50%, 40% and 30% of full volume.
        // A secret very far away inside a huge room counts as one or two rooms further.
        const float fdx = (float) (bestX - px), fdy = (float) (bestY - py);
        const float fd = sqrtf (fdx * fdx + fdy * fdy);
        int step = cacheLevel;
        const int farStep = fd >= 16.0f ? 2 : fd >= 10.0f ? 1 : 0;
        if (farStep > step) step = farStep;
        static const int stepPct[3] = { 100, 60, 30 };
        static const int clearPct[3] = { 100, 80, 60 };
        HintPing (bestX, bestY, sndVol * (hintPreset == 7 ? clearPct[step] : stepPct[step]) / 100);
        if (hintPreset == 7)        // default preset: show on the map every tile the secret could be near
        {
            for (int x = 0; x < MAPSIZE; x++)         // only rooms the player has been in
                for (int y = 0; y < MAPSIZE; y++)
                    pingZone[x][y] = scanZone[x][y] && beenIn[x][y];
            pingLength = perfSlowMap ? 9000 : 3600;     // Slow Map: three redraws, 3 s apart
            pingZoneUntil = now + pingLength;
            if (!pingZoneUntil) pingZoneUntil = 1;
            mapVersion++;
        }
        return;
    }

    // SAME ROOM: a secret wall in the room the player is in (doors close a room)
    vagueIn = false;
    if (now - lastHintTime < sndGap)
        return;
    if (tilemap[px][py])
        return;

    static short qx[MAPSIZE * MAPSIZE], qy[MAPSIZE * MAPSIZE];
    memset (roomSeen, 0, sizeof (roomSeen));
    int head = 0, tail = 0, area = 0;
    qx[tail] = (short) px; qy[tail++] = (short) py;
    roomSeen[px][py] = 1;
    int bestX = -1, bestY = -1;
    float bestDist = 1e9f;
    const int cap = sndCap;
    while (head < tail && area < 700)
    {
        const int x = qx[head], y = qy[head++];
        area++;
        static const int dx4[4] = { 1, -1, 0, 0 }, dy4[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++)
        {
            const int nx = x + dx4[k], ny = y + dy4[k];
            if (nx < 1 || ny < 1 || nx >= MAPSIZE - 1 || ny >= MAPSIZE - 1)
                continue;
            if (tilemap[nx][ny])
            {
                if (IsSecretWall (nx, ny) && hinted[nx][ny] < cap && AudioOK (nx, ny))
                {
                    const float ddx = (float) (nx - px), ddy = (float) (ny - py);
                    const float d = sqrtf (ddx * ddx + ddy * ddy);
                    if (d < bestDist)
                    {
                        bestDist = d;
                        bestX = nx;
                        bestY = ny;
                    }
                }
                continue;
            }
            if (!roomSeen[nx][ny])
            {
                roomSeen[nx][ny] = 1;
                qx[tail] = (short) nx; qy[tail++] = (short) ny;
            }
        }
    }
    if (bestX < 0)
        return;

    lastHintTime = now;
    hinted[bestX][bestY]++;
    HintPing (bestX, bestY, sndVol);
}

////////////////////////////////////////////////////////////////////
//
// AUTO MAP: finding out what the player has seen
//
////////////////////////////////////////////////////////////////////

static const int MAPSIGHT = 8;              // the map only fills in this many tiles around the player

static bool InSight (int x, int y)
{
    const int dx = x - player->tilex, dy = y - player->tiley;
    return dx * dx + dy * dy <= MAPSIGHT * MAPSIGHT;
}

static void UpdateExplored (void)
{
    bool changed = false;

    // items: remember each one the first time it is in view, forget it once it is picked up
    for (statobj_t *s = &statobjlist[0]; s < laststatobj; s++)
    {
        const int i = (int) (s - &statobjlist[0]);
        if (s->shapenum == -1)
        {
            if (statSeen[i]) { statSeen[i] = 0; changed = true; }
            continue;
        }
        if (!statSeen[i] && (s->flags & FL_BONUS) && *s->visspot && InSight (s->tilex, s->tiley))
        {
            statSeen[i] = 1;
            changed = true;
        }
    }

    // dead enemies
    for (objtype *ob = player->next; ob; ob = ob->next)
    {
        if (!(ob->flags & FL_MAPSEEN) && (ob->flags & FL_VISABLE) && (ob->flags & FL_NONMARK)
            && !(ob->flags & FL_SHOOTABLE) && ob->obclass >= guardobj && InSight (ob->tilex, ob->tiley))
        {
            ob->flags |= FL_MAPSEEN;
            changed = true;
        }
    }

    // floor and walls: everything the 3D view looked at, and the walls next to it
    if ((frameNo++ % 3) == 0)
    {
        for (int x = 1; x < MAPSIZE - 1; x++)
            for (int y = 1; y < MAPSIZE - 1; y++)
            {
                // (checking the line of sight is slow: each tile needs it only until it has been seen once)
                if (!spotvis[x][y] || looked[x][y] || !InSight (x, y))
                    continue;
                looked[x][y] = 1;
                if (!seen[x][y])
                {
                    seen[x][y] = 1;
                    changed = true;
                }
                for (int dx = -1; dx <= 1; dx++)
                    for (int dy = -1; dy <= 1; dy++)
                        if (!seen[x + dx][y + dy] && tilemap[x + dx][y + dy])
                        {
                            seen[x + dx][y + dy] = 1;
                            changed = true;
                        }
            }
    }

    if (changed)
        mapVersion++;
}

// the player stepped into a room for the first time: remember all of its floor (doors close a room)
static void MarkRoom (void)
{
    static short q[MAPSIZE * MAPSIZE];                  // x,y packed: x * 256 + y
    const int px = player->tilex, py = player->tiley;
    if (px < 1 || py < 1 || px >= MAPSIZE - 1 || py >= MAPSIZE - 1 || tilemap[px][py] || beenIn[px][py])
        return;
    int head = 0, tail = 0;
    q[tail++] = (short) (px * 256 + py);
    beenIn[px][py] = 1;
    while (head < tail)
    {
        const int x = q[head] / 256, y = q[head++] & 255;
        static const int dx4[4] = { 1, -1, 0, 0 }, dy4[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++)
        {
            const int nx = x + dx4[k], ny = y + dy4[k];
            if (nx < 1 || ny < 1 || nx >= MAPSIZE - 1 || ny >= MAPSIZE - 1 || tilemap[nx][ny] || beenIn[nx][ny])
                continue;
            beenIn[nx][ny] = 1;
            q[tail++] = (short) (nx * 256 + ny);
        }
    }
}

void AutoMapFrame (void)
{
    if (pingZoneUntil && (int) (SDL_GetTicks () - pingZoneUntil) >= 0)
    {
        pingZoneUntil = 0;          // the ping highlight is over
        mapVersion++;
    }
    {
        static bool zoneWasOn = false;
        const bool on = ZoneOn ();
        if (on != zoneWasOn)
        {
            zoneWasOn = on;
            mapVersion++;           // a flash starts or ends: draw the map again
        }
    }
    secretHitsShown = secretHitsNow;
    secretHitsNow = 0;
    if (!ingame || !player)
        return;
    MarkRoom ();
    if (autoMapOn)
        UpdateExplored ();
    if (hintDelay >= 4 && !endReached)                      // Desperate Search: the player got to the exit elevator
    {
        static unsigned lastEnd = 0;
        const unsigned t = SDL_GetTicks ();
        if (t - lastEnd > 500)
        {
            lastEnd = t;
            for (int y = player->tiley - 3; y <= player->tiley + 3; y++)
                for (int x = player->tilex - 3; x <= player->tilex + 3; x++)
                    if (x >= 0 && y >= 0 && x < MAPSIZE && y < MAPSIZE && tilemap[x][y] == ELEVATORTILE)
                        endReached = true;
        }
    }
    if ((hintPreset >= 1 || (hintDelay >= 1 && hintDelay <= 3)) && audioOn)    // note when the player first enters a secret's room
    {
        static unsigned lastRoomCheck = 0;
        const unsigned t = SDL_GetTicks () | 1;
        const int px = player->tilex, py = player->tiley;
        if (t - lastRoomCheck > 400 && px >= 1 && py >= 1 && px < MAPSIZE - 1 && py < MAPSIZE - 1 && !tilemap[px][py])
        {
            lastRoomCheck = t;
            static short qx[MAPSIZE * MAPSIZE], qy[MAPSIZE * MAPSIZE];
            memset (roomSeen, 0, sizeof (roomSeen));
            int head = 0, tail = 0;
            qx[tail] = (short) px; qy[tail++] = (short) py;
            roomSeen[px][py] = 1;
            while (head < tail && tail < 700)
            {
                const int x = qx[head], y = qy[head++];
                static const int dx4[4] = { 1, -1, 0, 0 }, dy4[4] = { 0, 0, 1, -1 };
                for (int k = 0; k < 4; k++)
                {
                    const int nx = x + dx4[k], ny = y + dy4[k];
                    if (nx < 1 || ny < 1 || nx >= MAPSIZE - 1 || ny >= MAPSIZE - 1)
                        continue;
                    if (tilemap[nx][ny])
                    {
                        if (!nearT[nx][ny] && IsSecretWall (nx, ny))
                            nearT[nx][ny] = t;
                        continue;
                    }
                    if (!roomSeen[nx][ny])
                    {
                        roomSeen[nx][ny] = 1;
                        qx[tail] = (short) nx; qy[tail++] = (short) ny;
                    }
                }
            }
        }
    }
    if (audioOn)
        SecretAudio ();
}

////////////////////////////////////////////////////////////////////
//
// AUTO MAP: drawing it on the touch screen
// Every tile is 5x5 pixels. The map is 64 tiles wide, so it fills
// the 320 pixel wide touch screen; 48 rows fit, and the view follows
// the player up and down.
//
////////////////////////////////////////////////////////////////////

enum
{
    M_BLACK, M_FLOOR, M_WALL, M_DOOR, M_GOLD, M_SILVER, M_ELEV, M_PLAYER, M_NOSE,
    M_DEAD, M_AMMO, M_FOOD, M_TREASURE, M_GUN, M_SECRET, M_ONEUP, M_CHECK, M_ZONE, M_PLAYERDIM,
    M_DOORHALF, M_GOLDHALF, M_SILVERHALF, M_ELEVHALF, M_KEY2, M_AID, M_CROWN, M_COUNT
};

static const u8 mapRgb[M_COUNT][3] =
{
    {   0,   0,   0 },      // not seen yet
    {  58,  66, 104 },      // floor (a little lighter, same hue as the walls)
    {  40,  46,  78 },      // wall (a little darker, same hue as the floor)
    {   0, 190, 180 },      // door (teal)
    { 255, 215,   0 },      // gold key / gold door
    { 205, 212, 225 },      // silver key / silver door
    {   0, 225, 190 },      // elevator
    { 255, 255, 255 },      // player
    { 255,  90,  60 },      // player: the way he looks
    { 235,  45,  45 },      // dead enemy
    {   0, 134, 134 },      // ammo (teal)
    { 190, 121,  73 },      // food (brown)
    { 255, 235,  40 },      // treasure (yellow)
    { 170, 170, 170 },      // weapon (grey)
    { 200,  90, 255 },      // secret that was found
    {   0, 150, 255 },      // extra life (blue)
    { 255,  70, 170 },      // wall that was checked
    { 150, 100,  30 },      // ping: tiles the secret could be near
    { 110, 110, 140 },      // player triangle, dim half of the flash
    {  29, 128, 142 },      // moving door, 50% (mixed with the floor): door
    { 156, 140,  52 },      // gold door
    { 132, 139, 164 },      // silver door
    {  29, 145, 147 },      // elevator door
    {  32, 178, 178 },      // second key (teal, like the game's picture)
    { 239, 239, 239 },      // first aid kit (white)
    { 190,  20,  20 },      // crown (red)
};

typedef const char *const Icon[5];
static Icon iconDead  = { "XXXXX", "X.X.X", "XXXXX", ".XXX.", ".X.X." };
static Icon iconAmmo  = { ".XXX.", ".XXX.", ".XXX.", ".XXX.", ".XXX." };
static Icon iconFood  = { ".XXX.", ".XXX.", "XXXXX", ".XXX.", ".XXX." };
static Icon iconTreas = { "..X..", ".XXX.", "XXXXX", ".XXX.", "..X.." };
static Icon iconKey   = { ".XXX.", "XX.XX", ".XXX.", "..XX.", "..XXX" };
static Icon iconGun   = { "XXXXX", "XXXXX", "XXXXX", ".XXX.", ".XX.." };
static Icon iconFound = { "XX.XX", "XXXXX", ".XXX.", "XXXXX", "XX.XX" };
static Icon iconCheck = { "XX.XX", ".XXX.", "..X..", ".XXX.", "XX.XX" };

static u8 canvas[240][320] __attribute__((aligned(4)));

static void PutIcon (int x, int y, Icon icon, u8 col)
{
    for (int r = 0; r < 5; r++)
        for (int c = 0; c < 5; c++)
            if (icon[r][c] == 'X')
                canvas[y + r][x + c] = col;
}

static void FillCell (int x, int y, u8 col)
{
    for (int r = 0; r < 5; r++)
        memset (&canvas[y + r][x], col, 5);
}

static void PutBar (int x, int y, bool vertical, int thick, u8 col)
{
    const int from = 2 - thick / 2;
    for (int i = 0; i < 5; i++)
        for (int t = 0; t < thick; t++)
            canvas[y + (vertical ? i : from + t)][x + (vertical ? from + t : i)] = col;
}

static bool DoorMoving (const doorobj_t &d)
{
    return d.action == dr_opening || d.action == dr_closing;
}

// the colour of a door on the map; while it opens or closes it flashes between full and 50%
static u8 DoorColour (const doorobj_t &d, bool half)
{
    // flashes while moving; an open door stays faded until it has closed again
    half = d.action == dr_open || (half && DoorMoving (d));
    switch (d.lock)
    {
        case dr_lock1: case dr_lock3: return half ? M_GOLDHALF   : M_GOLD;
        case dr_lock2: case dr_lock4: return half ? M_SILVERHALF : M_SILVER;
        case dr_elevator:             return half ? M_ELEVHALF   : M_ELEV;
        default:                      return half ? M_DOORHALF   : M_DOOR;
    }
}

// 0 = no door on the map is moving; otherwise which half of the flash it is
static int DoorFlash (void)
{
    for (const doorobj_t *d = &doorobjlist[0]; d < lastdoorobj; d++)
        if (DoorMoving (*d) && seen[d->tilex][d->tiley])
            return 1 + (int) ((SDL_GetTicks () / 150) & 1);
    return 0;
}

// one pixel of the touch screen, in whatever picture format it has
static inline u32 ScreenPixel (int r, int g, int b, int bpp)
{
    if (bpp == 4) return 255u | ((u32) b << 8) | ((u32) g << 16) | ((u32) r << 24);
    if (bpp == 3) return (u32) b | ((u32) g << 8) | ((u32) r << 16);
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

// what the touch screen shows now: only the pixels that changed are written again
static u8 shown[240][320];
static bool shownValid = false;
void AutoMapInvalidate (void)               // something else drew on the touch screen
{
    shownValid = false;
}

static void CanvasToScreen (u8 *fb, int bpp, bool force)
{
    // to the touch screen (it is turned sideways: 240 wide x 320 tall)
    u8 pal[M_COUNT][3];
    for (int i = 0; i < M_COUNT; i++)
        for (int k = 0; k < 3; k++)
            pal[i][k] = (u8) (mapRgb[i][k] * TouchDimNow () / 100);

    // each map colour as one screen pixel, ready to copy
    u32 pix[M_COUNT];
    for (int i = 0; i < M_COUNT; i++)
        pix[i] = ScreenPixel (pal[i][0], pal[i][1], pal[i][2], bpp);
    // "face on the map": face top left, ammo top right. Every pixel is written only once: the touch screen is shown
    // while it is being drawn, so painting the map first and the face on top of it made the face flicker.
    const byte *hud = NULL;
    int hp = 0;
    byte fbg = 0, nbg = 0;
    if (!faceOnTop && viewsize == 21)
        hud = HudPicture (&hp, &fbg, &nbg);
    const SDL_Color *gp = screenBuffer->format->palette->colors;
    const int dim = TouchDimNow ();
    // everything is written again when the screen holds something else, or the brightness changed (and every
    // two seconds, in case the system drew over it)
    static int lastDim = -1;
    static unsigned lastFull = 0;
    const bool full = force || !shownValid || dim != lastDim || SDL_GetTicks () - lastFull > 2000;
    if (full)
        lastFull = SDL_GetTicks ();
    lastDim = dim;
    shownValid = true;

    // the touch screen is stored column by column, bottom pixel first: filling it in that order is much faster
    for (int x = 0; x < 320; x++)
    {
        u8 *p = fb + bpp * 240 * x;
        const bool faceCol = hud && x >= 4 && x < 52, ammoCol = hud && x >= 320 - 36 && x < 320 - 4;
        for (int y = 239; y >= 0; y--, p += bpp)
        {
            int c = -1;                             // a colour of the face or ammo here, if any
            if (faceCol && y >= 4 && y < 60)
            {
                c = hud[(4 + (y - 4) / 2) * hp + (x - 4) / 2];
                if (c == fbg) c = -1;
            }
            else if (ammoCol && y >= 4 && y < 36)
            {
                c = hud[((y - 4) / 2) * hp + 32 + (x - (320 - 36)) / 2];
                if (c == nbg) c = -1;
            }
            u32 v;
            if (c < 0)
            {
                const u8 m = canvas[y][x];
                if (!full && shown[y][x] == m)
                    continue;                       // (nearly every pixel: nothing to do)
                shown[y][x] = m;
                v = pix[m];
            }
            else
            {
                shown[y][x] = 255;                  // the face is here: write the map again once it has gone
                v = ScreenPixel (gp[c].r * dim / 100, gp[c].g * dim / 100, gp[c].b * dim / 100, bpp);
            }
            if (bpp == 4)      *(u32 *) p = v;
            else if (bpp == 3) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; }
            else               *(u16 *) p = (u16) v;
        }
    }
}

// ---- the zoomed in map: the player is always in the middle and always looks up
static void ZoomDot (float sx, float sy, int r, u8 col)
{
    const int cx = (int) floorf (sx), cy = (int) floorf (sy);
    for (int y = cy - r; y <= cy + r; y++)
        for (int x = cx - r; x <= cx + r; x++)
            if (x >= 0 && y >= 0 && x < 320 && y < 240)
                canvas[y][x] = col;
}

static void DrawZoomedCanvas (bool flashOn, bool zoneOn)
{
    const float Z = 14.0f;                                  // pixels per tile
    const float ang = player->angle * 3.14159265f / 180.0f;
    const float ca = cosf (ang), sa = sinf (ang);
    const float px = player->x * (1.0f / 65536.0f), py = player->y * (1.0f / 65536.0f);

    static u8 col[MAPSIZE][MAPSIZE];
    for (int tx = 0; tx < MAPSIZE; tx++)
        for (int ty = 0; ty < MAPSIZE; ty++)
        {
            u8 c = M_BLACK;
            const tiletype t = tilemap[tx][ty];
            if (seen[tx][ty])
            {
                if (!t)
                    c = M_FLOOR;
                else if (t & BIT_DOOR)
                    c = M_FLOOR;            // the door itself is drawn on top, as a slim bar
                else if (t == ELEVATORTILE || t == ELEVATORTILE + 1)
                    c = M_ELEV;
                else
                    c = M_WALL;
                if (mark[tx][ty] == 1)
                    c = M_CHECK;
                else if (mark[tx][ty] == 2)
                    c = M_SECRET;
            }
            if (zoneOn && pingZone[tx][ty] && !t && (c == M_FLOOR || c == M_BLACK))
                c = M_ZONE;
            col[tx][ty] = c;
        }

    // every pixel looks up the tile it shows (the picture is turned so the player looks up).
    // Positions are in 1/65536 of a tile: whole-number steps are much quicker than decimals on the Old 3DS
    // Each 2x2 block of pixels is worked out once: a quarter of the work, and hard to tell apart
    const int stepX = (int) (2 * sa / Z * 65536.0f), stepY = (int) (2 * ca / Z * 65536.0f);
    for (int y = 0; y < 240; y += 2)
    {
        const float dyp = (y + 1.0f - 120.0f) / Z;
        const float dx0 = (1.0f - 160.0f) / Z;
        int wx = (int) ((px + dx0 * sa - dyp * ca) * 65536.0f);
        int wy = (int) ((py + dx0 * ca + dyp * sa) * 65536.0f);
        u16 *out = (u16 *) canvas[y];
        for (int x = 0; x < 160; x++)
        {
            const unsigned ix = (unsigned) (wx >> 16), iy = (unsigned) (wy >> 16);   // (off the map = huge)
            out[x] = (u16) ((ix < MAPSIZE && iy < MAPSIZE ? col[ix][iy] : M_BLACK) * 0x0101);
            wx += stepX;
            wy += stepY;
        }
        memcpy (canvas[y + 1], canvas[y], 320);
    }

    // doors: a slim bar across the doorway
    const bool half = DoorFlash () == 2;
    for (const doorobj_t *d = &doorobjlist[0]; d < lastdoorobj; d++)
    {
        if (!seen[d->tilex][d->tiley] || mark[d->tilex][d->tiley])
            continue;
        const u8 c = DoorColour (*d, half);
        for (int i = 1; i < (int) Z * 2; i++)
        {
            const float along = i / (Z * 2);
            const float u = d->tilex + (d->vertical ? 0.5f : along) - px, v = d->tiley + (d->vertical ? along : 0.5f) - py;
            ZoomDot (160.0f + Z * (u * sa + v * ca), 120.0f + Z * (v * sa - u * ca), 1, c);
        }
    }

    // items the player has seen, and dead enemies
    for (statobj_t *s = &statobjlist[0]; s < laststatobj; s++)
    {
        const int i = (int) (s - &statobjlist[0]);
        if (!statSeen[i] || s->shapenum == -1)
            continue;
        u8 c;
        switch (s->itemnumber)
        {
            case bo_food: case bo_alpo:                    c = M_FOOD; break;
            case bo_firstaid:                              c = M_AID; break;
            case bo_crown:                                 c = M_CROWN; break;
            case bo_fullheal:                              c = M_ONEUP; break;
            case bo_clip: case bo_clip2: case bo_25clip:   c = M_AMMO; break;
            case bo_machinegun: case bo_chaingun:          c = M_GUN; break;
            case bo_cross: case bo_chalice: case bo_bible: case bo_spear: c = M_TREASURE; break;
            case bo_key1: case bo_key3:                    c = M_GOLD; break;
            case bo_key2: case bo_key4:                    c = M_KEY2; break;
            default: continue;
        }
        const float u = s->tilex + 0.5f - px, v = s->tiley + 0.5f - py;
        ZoomDot (160.0f + Z * (u * sa + v * ca), 120.0f + Z * (v * sa - u * ca), 3, c);
    }
    for (objtype *ob = player->next; ob; ob = ob->next)
        if ((ob->flags & FL_MAPSEEN) && ob->tilex < MAPSIZE)
        {
            const float u = ob->tilex + 0.5f - px, v = ob->tiley + 0.5f - py;
            ZoomDot (160.0f + Z * (u * sa + v * ca), 120.0f + Z * (v * sa - u * ca), 3, M_DEAD);
        }

    // the player: a bright white triangle in the middle, looking up, flashing
    {
        const float tx = 160.0f, ty = 120.0f - 8.0f, bx = 160.0f - 5.0f, by = 120.0f + 5.0f, rx = 160.0f + 5.0f, ry = 120.0f + 5.0f;
        const u8 c = flashOn ? M_PLAYER : M_PLAYERDIM;
        for (int y = 110; y <= 126; y++)
            for (int x = 154; x <= 166; x++)
            {
                const float qx = x + 0.5f, qy = y + 0.5f;
                const float s1 = (bx - tx) * (qy - ty) - (by - ty) * (qx - tx);
                const float s2 = (rx - bx) * (qy - by) - (ry - by) * (qx - bx);
                const float s3 = (tx - rx) * (qy - ry) - (ty - ry) * (qx - rx);
                if ((s1 >= 0 && s2 >= 0 && s3 >= 0) || (s1 <= 0 && s2 <= 0 && s3 <= 0))
                    canvas[y][x] = c;
            }
    }
}

bool AutoMapDraw (u8 *fb, int bpp, bool force)
{
    static unsigned lastSig = 0;
    static unsigned lastDrawn = 0;

    // drawing the map costs time the game needs: at most 10 pictures a second (Old 3DS), 20 (New 3DS)
    if (!force && SDL_GetTicks () - lastDrawn < (perfSlowMap ? 3000u : isNew3DS ? 66u : 100u))
        return false;

    const bool flashOn = ((SDL_GetTicks () / 250) & 1) != 0;       // the player triangle flashes
    unsigned sig = mapVersion * 2654435761u;
    sig += (unsigned) (player->x >> 12) * 40503u + (unsigned) (player->y >> 12) * 65537u;
    sig += (unsigned) player->angle * 7919u + (unsigned) TouchDimNow () * 131u + (ZoneOn () ? 977u : 0u) + (flashOn ? 131071u : 0u) + (mapZoom ? 55555u : 0u) + 1u;
    sig += (unsigned) DoorFlash () * 2000003u;
    if (!faceOnTop)                             // the face on the map moves and the ammo counts
        sig += (unsigned) (HudTint (0) * 3 + HudTint (1)) * 3000017u + (unsigned) (gamestate.faceframe + 1) * 7u + (unsigned) gamestate.health * 101u + (unsigned) gamestate.ammo * 10007u + 3u;
    if (!force && sig == lastSig)
        return false;                           // nothing new to show
    lastSig = sig;
    lastDrawn = SDL_GetTicks ();

    if (mapZoom)
    {
        DrawZoomedCanvas (flashOn, ZoneOn ());
        CanvasToScreen (fb, bpp, force);
        return true;
    }

    int top = player->tiley - 24;
    if (top < 0) top = 0;
    if (top > MAPSIZE - 48) top = MAPSIZE - 48;

    const bool zoneOn = ZoneOn ();
    // floor, walls, doors
    for (int ty = 0; ty < 48; ty++)
        for (int tx = 0; tx < MAPSIZE; tx++)
        {
            const int my = top + ty;
            u8 c = M_BLACK;
            if (seen[tx][my])
            {
                const tiletype t = tilemap[tx][my];
                if (!t || (t & BIT_DOOR))
                    c = M_FLOOR;
                else if (t == ELEVATORTILE || t == ELEVATORTILE + 1)
                    c = M_ELEV;
                else
                    c = M_WALL;
            }
            if (zoneOn && pingZone[tx][my] && (c == M_FLOOR || c == M_BLACK) && !tilemap[tx][my])
                c = M_ZONE;                 // ping: tiles the secret could be near
            FillCell (tx * 5, ty * 5, c);

            if (!seen[tx][my])
                continue;

            const tiletype t = tilemap[tx][my];
            if (t & BIT_DOOR)
            {
                const doorobj_t &d = doorobjlist[t & LAST_DOORNUM];
                PutBar (tx * 5, ty * 5, d.vertical != 0, 1, DoorColour (d, DoorFlash () == 2));
            }
            if (mark[tx][my] == 1)
                PutIcon (tx * 5, ty * 5, iconCheck, M_CHECK);
            else if (mark[tx][my] == 2)
                PutIcon (tx * 5, ty * 5, iconFound, M_SECRET);
        }

    // items the player has seen
    for (statobj_t *s = &statobjlist[0]; s < laststatobj; s++)
    {
        const int i = (int) (s - &statobjlist[0]);
        const int ty = s->tiley - top;
        if (!statSeen[i] || s->shapenum == -1 || ty < 0 || ty >= 48)
            continue;
        const int x = s->tilex * 5, y = ty * 5;
        switch (s->itemnumber)
        {
            case bo_food: case bo_alpo:
                PutIcon (x, y, iconFood, M_FOOD);
                break;
            case bo_firstaid:
                PutIcon (x, y, iconFood, M_AID);
                break;
            case bo_crown:
                PutIcon (x, y, iconTreas, M_CROWN);
                break;
            case bo_fullheal:
                PutIcon (x, y, iconFood, M_ONEUP);
                break;
            case bo_clip: case bo_clip2: case bo_25clip:
                PutIcon (x, y, iconAmmo, M_AMMO);
                break;
            case bo_machinegun: case bo_chaingun:
                PutIcon (x, y, iconGun, M_GUN);
                break;
            case bo_cross: case bo_chalice: case bo_bible: case bo_spear:
                PutIcon (x, y, iconTreas, M_TREASURE);
                break;
            case bo_key1: case bo_key3:
                PutIcon (x, y, iconKey, M_GOLD);
                break;
            case bo_key2: case bo_key4:
                PutIcon (x, y, iconKey, M_KEY2);
                break;
            default:
                break;
        }
    }

    // dead enemies
    for (objtype *ob = player->next; ob; ob = ob->next)
    {
        const int ty = ob->tiley - top;
        if ((ob->flags & FL_MAPSEEN) && ty >= 0 && ty < 48 && ob->tilex < MAPSIZE)
            PutIcon (ob->tilex * 5, ty * 5, iconDead, M_DEAD);
    }

    // the player: a bright white triangle pointing exactly the way he looks, moving smoothly and flashing
    {
        const float ang = player->angle * 3.14159265f / 180.0f;
        const float dx = cosf (ang), dy = -sinf (ang);
        const float cx = player->x * (5.0f / 65536.0f), cy = player->y * (5.0f / 65536.0f) - top * 5;
        const float tx = cx + dx * 7.0f, ty = cy + dy * 7.0f;                       // tip
        const float bx = cx - dx * 4.5f, by = cy - dy * 4.5f;                       // middle of the back
        const float lx = bx - dy * 4.5f, ly = by + dx * 4.5f;                       // back corners
        const float rx = bx + dy * 4.5f, ry = by - dx * 4.5f;
        const u8 col = flashOn ? M_PLAYER : M_PLAYERDIM;
        int x0 = (int) floorf (fminf (tx, fminf (lx, rx))), x1 = (int) ceilf (fmaxf (tx, fmaxf (lx, rx)));
        int y0 = (int) floorf (fminf (ty, fminf (ly, ry))), y1 = (int) ceilf (fmaxf (ty, fmaxf (ly, ry)));
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > 319) x1 = 319;
        if (y1 > 239) y1 = 239;
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++)
            {
                const float px = x + 0.5f, py = y + 0.5f;
                const float s1 = (lx - tx) * (py - ty) - (ly - ty) * (px - tx);
                const float s2 = (rx - lx) * (py - ly) - (ry - ly) * (px - lx);
                const float s3 = (tx - rx) * (py - ry) - (ty - ry) * (px - rx);
                if ((s1 >= 0 && s2 >= 0 && s3 >= 0) || (s1 <= 0 && s2 <= 0 && s3 <= 0))
                    canvas[y][x] = col;
            }
    }

    CanvasToScreen (fb, bpp, force);
    return true;
}

////////////////////////////////////////////////////////////////////
//
// TINT GALLERY (test screen)
// In More Options, SELECT on Secret Hint: Visual shows every wall picture three
// times side by side: normal, warmer, cooler. D-Pad (or L/R) turns
// the page, A / B / START / SELECT closes it.
//
////////////////////////////////////////////////////////////////////

void TintGallery (void)
{
    const int T = TEXTURESIZE;
    static int list[512], count = -1;                   // the wall pictures that can be a secret wall
    if (count < 0)
    {
        static bool used[512];
        CA_SecretWallPages (used, PMSpriteStart < 512 ? PMSpriteStart : 512);
        count = 0;
        for (int i = 0; i < 512; i++)
            if (used[i])
                list[count++] = i;
    }
    const int pages = count;
    const int rows = ((int) screenHeight - 24) / (T + 6);
    const unsigned int closeKeys = KEY_A | KEY_B | KEY_START | KEY_SELECT;
    const unsigned int watch = closeKeys | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_DLEFT | KEY_DRIGHT | KEY_DUP | KEY_DDOWN;
    int first = 0;
    bool redraw = true;

    do { SDL_Delay (10); hidScanInput (); } while (hidKeysHeld () & KEY_SELECT);

    for (;;)
    {
        if (redraw)
        {
            redraw = false;
            byte *buf = VL_LockSurface (screenBuffer);
            if (!buf)
                break;
            for (unsigned y = 0; y < screenHeight; y++)
                memset (buf + y * bufferPitch, 0, screenWidth);

            const int gap = 10;
            const int x0 = ((int) screenWidth - (2 * T + gap)) / 2;
            for (int r = 0; r < rows && first + r < pages; r++)
            {
                const byte *tex = PM_GetTexture (list[first + r]);
                const byte *altTex = AltWallPage (list[first + r]);
                const int y0 = 16 + r * (T + 6);
                for (int v = 0; v < 2; v++)
                {
                    const int ox = x0 + v * (T + gap);
                    for (int x = 0; x < T; x++)
                        for (int y = 0; y < T; y++)
                        {
                            byte col = tex[x * T + y];
                            if (v > 0)
                                col = altTex ? altTex[x * T + y] : HintPixel (col, 1, x, y);
                            buf[(y0 + y) * bufferPitch + ox + x] = col;
                        }
                }
            }
            VL_UnlockSurface (screenBuffer);

            int white = 0, best = -1;
            for (int i = 0; i < 256; i++)
            {
                const int sum = gamepal[i].r + gamepal[i].g + gamepal[i].b;
                if (sum > best) { best = sum; white = i; }
            }
            char line[96];
            snprintf (line, sizeof (line), "Secret-capable walls %d-%d of %d: normal, alt   (D-Pad: page, A: close)",
                      first + 1, first + rows < pages ? first + rows : pages, pages);
            const byte ofc = fontcolor, obc = backcolor;
            const int ofont = fontnumber;
            const word ox = PrintX, oy = PrintY;
            fontnumber = 0;
            SETFONTCOLOR (white, white);
            PrintX = 4;
            PrintY = 3;
            VWB_DrawPropString (line);
            fontnumber = ofont;
            fontcolor = ofc;
            backcolor = obc;
            PrintX = ox;
            PrintY = oy;


            VW_UpdateScreen ();
        }

        SDL_Delay (20);
        if (!aptMainLoop ())
            break;
        hidScanInput ();
        const u32 down = hidKeysDown ();
        if ((down & (KEY_DRIGHT | KEY_R)) && first + rows < pages) { first += rows; redraw = true; }
        if ((down & (KEY_DLEFT | KEY_L)) && first > 0) { first -= rows; if (first < 0) first = 0; redraw = true; }
        if (down & closeKeys)
            break;
    }

    do { SDL_Delay (10); hidScanInput (); } while (hidKeysHeld () & watch);
    SDL_JoystickUpdate ();
    SDL_Delay (60);
}
