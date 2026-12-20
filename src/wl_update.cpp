// WL_UPDATE.CPP
//
// "Check for Updates": asks GitHub for the newest release of this app, and if it is newer
// than the version we are running, downloads Wolf3D.cia and installs it over the old one.

#include "wl_def.h"
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define UPDATE_API_URL  "https://api.github.com/repos/fuu90/wolf4sdl-3ds/releases/latest"
#define MAX_CIA_SIZE    (12 * 1024 * 1024)

// Download one web address into memory (follows redirects). Returns a malloc'ed buffer or NULL.
static u8 *HttpGet (const char *firstUrl, u32 *outSize, u32 maxSize)
{
    static char url[4096], loc[4096];
    strncpy (url, firstUrl, sizeof (url) - 1);
    url[sizeof (url) - 1] = 0;

    for (int hop = 0; hop < 8; hop++)
    {
        httpcContext ctx;
        if (R_FAILED (httpcOpenContext (&ctx, HTTPC_METHOD_GET, url, 1)))
            return NULL;
        httpcSetSSLOpt (&ctx, SSLCOPT_DisableVerify);
        httpcSetKeepAlive (&ctx, HTTPC_KEEPALIVE_ENABLED);
        httpcAddRequestHeaderField (&ctx, "User-Agent", "Wolf3D-3DS-updater");
        httpcAddRequestHeaderField (&ctx, "Accept", "*/*");

        if (R_FAILED (httpcBeginRequest (&ctx)))
        {
            httpcCloseContext (&ctx);
            return NULL;
        }

        u32 status = 0;
        if (R_FAILED (httpcGetResponseStatusCode (&ctx, &status)))
        {
            httpcCloseContext (&ctx);
            return NULL;
        }

        if (status >= 300 && status < 400)          // redirected: go to the new address
        {
            memset (loc, 0, sizeof (loc));
            const Result r = httpcGetResponseHeader (&ctx, "Location", loc, sizeof (loc) - 1);
            httpcCloseContext (&ctx);
            if (R_FAILED (r) || !loc[0])
                return NULL;
            strcpy (url, loc);
            continue;
        }
        if (status != 200)
        {
            httpcCloseContext (&ctx);
            return NULL;
        }

        u32 cap = 0x10000, pos = 0;
        u8 *buf = (u8 *) malloc (cap);
        if (!buf)
        {
            httpcCloseContext (&ctx);
            return NULL;
        }

        Result r;
        do
        {
            if (cap - pos < 0x8000)
            {
                if (cap >= maxSize) { r = -1; break; }
                cap *= 2;
                u8 *nb = (u8 *) realloc (buf, cap);
                if (!nb) { r = -1; break; }
                buf = nb;
            }
            u32 got = 0;
            r = httpcDownloadData (&ctx, buf + pos, cap - pos > 0x8000 ? 0x8000 : cap - pos, &got);
            pos += got;
        }
        while (r == (Result) HTTPC_RESULTCODE_DOWNLOADPENDING);

        httpcCloseContext (&ctx);
        if (R_FAILED (r) || pos == 0)
        {
            free (buf);
            return NULL;
        }
        *outSize = pos;
        return buf;
    }
    return NULL;
}

// "v1.2.3" or "1.2.3" -> 10000 * major + 100 * minor + micro
static int VersionNumber (const char *s)
{
    if (*s == 'v' || *s == 'V') s++;
    int p[3] = { 0, 0, 0 };
    for (int i = 0; i < 3 && *s; i++)
    {
        p[i] = atoi (s);
        while (*s && *s != '.') s++;
        if (*s == '.') s++;
    }
    return p[0] * 10000 + p[1] * 100 + p[2];
}

// text between  "key":"  and the next quote
static bool JsonString (const char *json, const char *key, char *out, int outSize, const char *mustEndWith)
{
    char pat[64];
    snprintf (pat, sizeof (pat), "\"%s\":\"", key);
    const char *p = json;
    while ((p = strstr (p, pat)) != NULL)
    {
        p += strlen (pat);
        const char *e = strchr (p, '"');
        if (!e) return false;
        const int len = (int) (e - p);
        if (len > 0 && len < outSize)
        {
            if (mustEndWith)
            {
                const int ml = (int) strlen (mustEndWith);
                if (len < ml || strncmp (p + len - ml, mustEndWith, ml) != 0)
                    continue;
            }
            memcpy (out, p, len);
            out[len] = 0;
            return true;
        }
    }
    return false;
}

static bool InstallCia (const u8 *data, u32 size)
{
    if (size < 0x2020 || *(const u32 *) data != 0x2020)     // not a .cia file
        return false;

    if (R_FAILED (amInit ()))
        return false;

    Handle cia;
    if (R_FAILED (AM_StartCiaInstall (MEDIATYPE_SD, &cia)))
    {
        amExit ();
        return false;
    }

    bool ok = true;
    u32 off = 0;
    while (off < size)
    {
        const u32 n = size - off > 0x10000 ? 0x10000 : size - off;
        u32 written = 0;
        if (R_FAILED (FSFILE_Write (cia, &written, off, data + off, n, 0)) || written != n)
        {
            ok = false;
            break;
        }
        off += n;
    }

    if (!ok)
    {
        AM_CancelCIAInstall (cia);
        amExit ();
        return false;
    }
    const bool done = R_SUCCEEDED (AM_FinishCiaInstall (cia));
    amExit ();
    return done;
}

static void ShowAndWait (const char *text)
{
    Message (text);
    IN_ClearKeysDown ();
    WaitKeyUp ();
    IN_Ack ();
}

int
CP_Update (int)
{
    char msg[200];

    // the menu has faded out when this item was chosen: bring the screen back so messages can be seen
    DrawMainMenu ();
    MenuFadeIn ();

    Message ("Checking for updates...");
    httpcInit (0);

    u32 size = 0;
    u8 *json = HttpGet (UPDATE_API_URL, &size, 1024 * 1024);
    if (!json)
    {
        httpcExit ();
        ShowAndWait ("Could not reach GitHub.\n"
                     "Check that Wi-Fi is on\n"
                     "and try again.");
        DrawMainMenu ();
        return 0;
    }

    char *text = (char *) realloc (json, size + 1);
    if (!text) text = (char *) json;
    text[size] = 0;

    char tag[64], url[1024];
    const bool found = JsonString (text, "tag_name", tag, sizeof (tag), NULL)
                    && JsonString (text, "browser_download_url", url, sizeof (url), ".cia");
    free (text);

    if (!found)
    {
        httpcExit ();
        ShowAndWait ("No update file was found\n"
                     "on GitHub.");
        DrawMainMenu ();
        return 0;
    }

    if (VersionNumber (tag) <= VersionNumber (APP_VERSION))
    {
        httpcExit ();
        snprintf (msg, sizeof (msg), "You have the newest version\n(%s).", APP_VERSION);
        ShowAndWait (msg);
        DrawMainMenu ();
        return 0;
    }

    snprintf (msg, sizeof (msg), "New version %s found!\nYou have %s.\nUpdate now?", tag, APP_VERSION);
    if (!Confirm (msg))
    {
        httpcExit ();
        DrawMainMenu ();
        return 0;
    }

    Message ("Downloading...\nPlease wait.");
    u32 ciaSize = 0;
    u8 *cia = HttpGet (url, &ciaSize, MAX_CIA_SIZE);
    httpcExit ();
    if (!cia)
    {
        ShowAndWait ("The download failed.\n"
                     "Please try again.");
        DrawMainMenu ();
        return 0;
    }

    Message ("Installing...\nDo not turn off\nyour 3DS.");
    const bool ok = InstallCia (cia, ciaSize);
    free (cia);

    if (!ok)
    {
        ShowAndWait ("The install failed.\n"
                     "Nothing was changed.");
        DrawMainMenu ();
        return 0;
    }

    ShowAndWait ("Updated! The game\n"
                 "will now close.\n"
                 "Start it again\n"
                 "from the Home Menu.");
    Quit (NULL);
    return 0;
}
