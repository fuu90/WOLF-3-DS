// At start: if Luma saved a crash file from this game since last time, say so and show where to report it.
// Nothing is sent from the console: the player attaches the file on GitHub if they want to.
#include <dirent.h>
#include "wl_def.h"
#include "version.h"

#define DUMPDIR     "sdmc:/luma/dumps/arm11"
#define QR_N        37
#define QR_PX       5

// https://github.com/fuu90/WOLF-3-DS/issues/new  (bit x of a row = column x)
static const unsigned long long qrRows[QR_N] = { 0x1fc525e87fULL, 0x1041c05141ULL, 0x1749088e5dULL, 0x1744f1e85dULL, 0x174da5ab5dULL, 0x104acba641ULL, 0x1fd555557fULL, 0x169f7e00ULL, 0x90d054655ULL, 0x108dadcf38ULL, 0x1be3a3b5dcULL, 0xacf6f3b00ULL, 0x1c7293f4eaULL, 0x1060384033ULL, 0x1cb24237feULL, 0x160f842a5ULL, 0x1b30d84c60ULL, 0x1538d8e191ULL, 0x18183c40e8ULL, 0xd16f69e16ULL, 0x47e1a0bfcULL, 0x1ad2071b9bULL, 0x1cc42464c3ULL, 0x191f87ae9cULL, 0xbc50540feULL, 0x1a8d8ff318ULL, 0x1fe387fef9ULL, 0x2af2f333aULL, 0xff283a151ULL, 0x1b11256b00ULL, 0x1b5a427c7fULL, 0x1311f9ee41ULL, 0xbf058475dULL, 0x1d8afada5dULL, 0x11023e795dULL, 0xdcab68e41ULL, 0x1c0a7a637fULL };

// does the dump come from this game? (the end of the file holds the program's title id)
static bool OurDump (const char *path)
{
    static const byte titleId[8] = { 0x00, 0x01, 0x4a, 0x0f, 0x00, 0x00, 0x04, 0x00 };
    byte tail[64];
    FILE *f = fopen (path, "rb");
    if (!f) return false;
    size_t n = 0;
    if (!fseek (f, -(long) sizeof (tail), SEEK_END))
        n = fread (tail, 1, sizeof (tail), f);
    fclose (f);
    for (size_t i = 0; i + 8 <= n; i++)
        if (!memcmp (tail + i, titleId, 8))
            return true;
    return false;
}

void CrashNotice (void)
{
    // Luma numbers its files upwards, so the newest one has the highest name
    DIR *dir = opendir (DUMPDIR);
    if (!dir) return;
    char newest[64] = "";
    while (struct dirent *e = readdir (dir))
    {
        const size_t len = strlen (e->d_name);
        if (len < 5 || len >= sizeof (newest) || strcmp (e->d_name + len - 4, ".dmp") || strcmp (e->d_name, newest) <= 0)
            continue;
        char path[320];
        snprintf (path, sizeof (path), DUMPDIR "/%s", e->d_name);
        if (OurDump (path))
            strcpy (newest, e->d_name);
    }
    closedir (dir);
    if (!newest[0]) return;

    char seenPath[320], seen[64] = "";
    snprintf (seenPath, sizeof (seenPath), "%s/crashseen.txt", configdir);
    FILE *f = fopen (seenPath, "r");
    if (f)
    {
        if (!fgets (seen, sizeof (seen), f)) seen[0] = 0;
        fclose (f);
    }
    if (!strcmp (seen, newest)) return;         // already told

    VW_FadeOut ();
    VWB_Bar (0, 0, screenWidth, screenHeight, 0);
    const int side = (QR_N + 8) * QR_PX, qx = 4, qy = (screenHeight - side) / 2;
    VWB_Bar (qx, qy, side, side, 15);
    for (int y = 0; y < QR_N; y++)
        for (int x = 0; x < QR_N; x++)
            if ((qrRows[y] >> x) & 1)
                VWB_Bar (qx + (x + 4) * QR_PX, qy + (y + 4) * QR_PX, QR_PX, QR_PX, 0);

    char name[64];
    snprintf (name, sizeof (name), "%s", newest);
    const char *const text[] = { "The game crashed", "last time.", "", "To report it, scan",
        "the code and attach", "this file from your", "SD card:", "", "luma/dumps/arm11/", name, "", "Press A." };
    fontnumber = 0;
    SETFONTCOLOR (15, 0);
    for (int i = 0; i < (int) (sizeof (text) / sizeof (text[0])); i++)
    {
        PrintX = qx + side + 8;
        PrintY = 40 + i * 13;
        US_Print (text[i]);
    }
    VW_UpdateScreen ();
    VW_FadeIn ();
    IN_ClearKeysDown ();
    IN_Ack ();
    VW_FadeOut ();

    f = fopen (seenPath, "w");
    if (f)
    {
        fputs (newest, f);
        fclose (f);
    }
}

// Once after an update: what is new. (A first install has no settings file yet, and is told nothing.)
void ChangelogNotice (void)
{
    char verPath[320], cfgPath[320], seen[32] = "";
    snprintf (verPath, sizeof (verPath), "%s/version.txt", configdir);
    snprintf (cfgPath, sizeof (cfgPath), "%s/%s", configdir, configname);
    FILE *f = fopen (verPath, "r");
    if (f)
    {
        if (!fgets (seen, sizeof (seen), f)) seen[0] = 0;
        fclose (f);
    }
    if (!strcmp (seen, APP_VERSION))
        return;

    bool updated = seen[0] != 0;
    if (!updated && (f = fopen (cfgPath, "rb")) != NULL)    // versions before this one left no note
    {
        updated = true;
        fclose (f);
    }

    if (updated)
    {
        // (change these lines with every release)
        static const char *const text[] = {
            "Faster on the old 3DS.",
            "Old 3DS: Slow Map is on, and redraws",
            "the map every 3 seconds.",
            "Slow Map: secret hints stay lit longer.",
            "This popup, after every update." };
        VW_FadeOut ();
        VWB_Bar (0, 0, screenWidth, screenHeight, 0);
        fontnumber = 0;
        SETFONTCOLOR (15, 0);
        PrintX = 24; PrintY = 30;
        US_Print ("What's new in " APP_VERSION);
        for (int i = 0; i < (int) (sizeof (text) / sizeof (text[0])); i++)
        {
            PrintX = 24;
            PrintY = 60 + i * 16;
            US_Print (text[i]);
        }
        PrintX = 24; PrintY = 200;
        US_Print ("Press A.");
        VW_UpdateScreen ();
        VW_FadeIn ();
        IN_ClearKeysDown ();
        IN_Ack ();
        VW_FadeOut ();
    }

    f = fopen (verPath, "w");
    if (f)
    {
        fputs (APP_VERSION, f);
        fclose (f);
    }
}
