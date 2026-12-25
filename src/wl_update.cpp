// WL_UPDATE.CPP
//
// "Check for Updates": asks GitHub for the newest release of this app, and if it is newer
// than the version we are running, downloads Wolf3D.cia and installs it over the old one.
//
// The internet part uses curl + mbedTLS with a built-in list of trusted websites
// (the same recipe other working 3DS apps use), not the 3DS's own web service.

#include "wl_def.h"
#include <3ds.h>
#include <curl/curl.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const char updateCaPem[];        // wl_updateca.cpp

#define UPDATE_API_URL  "https://api.github.com/repos/fuu90/WOLF-3-DS/releases/latest"
#define MAX_CIA_SIZE    (12 * 1024 * 1024)

static char lastError[96];              // what went wrong, in words, for the message box

// ---------------------------------------------------------------------------
// network services
// ---------------------------------------------------------------------------
static void *socBuffer = NULL;
static bool acUp = false, socUp = false, sslUp = false, curlUp = false;

static void NetDown (void)
{
    if (curlUp) curl_global_cleanup ();
    if (sslUp) sslcExit ();
    if (socUp) socExit ();
    free (socBuffer);
    if (acUp) acExit ();
    curlUp = sslUp = socUp = acUp = false;
    socBuffer = NULL;
}

static bool NetUp (void)
{
    lastError[0] = 0;
    if (R_FAILED (acInit ()))
    {
        snprintf (lastError, sizeof (lastError), "Wi-Fi service failed");
        return false;
    }
    acUp = true;

    u32 wifi = 0;
    if (R_FAILED (ACU_GetWifiStatus (&wifi)) || !wifi)
    {
        snprintf (lastError, sizeof (lastError), "No Wi-Fi connection");
        NetDown ();
        return false;
    }

    socBuffer = memalign (0x1000, 0x100000);
    if (!socBuffer || R_FAILED (socInit ((u32 *) socBuffer, 0x100000)))
    {
        snprintf (lastError, sizeof (lastError), "Network start failed");
        NetDown ();
        return false;
    }
    socUp = true;

    // the secure-connection code gets its random numbers from this service
    if (R_FAILED (sslcInit (0)))
    {
        snprintf (lastError, sizeof (lastError), "Secure service failed");
        NetDown ();
        return false;
    }
    sslUp = true;

    if (curl_global_init (CURL_GLOBAL_DEFAULT) != CURLE_OK)
    {
        snprintf (lastError, sizeof (lastError), "Web code failed to start");
        NetDown ();
        return false;
    }
    curlUp = true;
    return true;
}

// ---------------------------------------------------------------------------
// downloading
// ---------------------------------------------------------------------------
struct Buf { u8 *data; size_t size, cap, max; };

static size_t WriteCb (void *ptr, size_t a, size_t b, void *user)
{
    Buf *buf = (Buf *) user;
    const size_t n = a * b;
    if (buf->size + n > buf->max)
        return 0;
    if (buf->size + n + 1 > buf->cap)
    {
        size_t cap = buf->cap ? buf->cap : 0x10000;
        while (cap < buf->size + n + 1) cap *= 2;
        u8 *nd = (u8 *) realloc (buf->data, cap);
        if (!nd) return 0;
        buf->data = nd;
        buf->cap = cap;
    }
    memcpy (buf->data + buf->size, ptr, n);
    buf->size += n;
    buf->data[buf->size] = 0;
    return n;
}

// Download one web address into memory (follows redirects). Returns a malloc'ed buffer or NULL.
static u8 *HttpGet (const char *url, u32 *outSize, u32 maxSize, long timeoutSeconds)
{
    CURL *c = curl_easy_init ();
    if (!c)
    {
        snprintf (lastError, sizeof (lastError), "Out of memory");
        return NULL;
    }

    Buf buf = { NULL, 0, 0, maxSize };
    char err[CURL_ERROR_SIZE] = { 0 };
    curl_blob ca;
    ca.data = (void *) updateCaPem;
    ca.len = strlen (updateCaPem);
    ca.flags = CURL_BLOB_NOCOPY;

    curl_easy_setopt (c, CURLOPT_ERRORBUFFER, err);
    curl_easy_setopt (c, CURLOPT_URL, url);
    curl_easy_setopt (c, CURLOPT_USERAGENT, "Wolf3D-3DS-updater/" APP_VERSION);
    curl_easy_setopt (c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt (c, CURLOPT_MAXREDIRS, 8L);
    curl_easy_setopt (c, CURLOPT_PROTOCOLS_STR, "https");
    curl_easy_setopt (c, CURLOPT_REDIR_PROTOCOLS_STR, "https");
    curl_easy_setopt (c, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt (c, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt (c, CURLOPT_CAINFO_BLOB, &ca);
    curl_easy_setopt (c, CURLOPT_HTTP_VERSION, (long) CURL_HTTP_VERSION_1_1);
    curl_easy_setopt (c, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt (c, CURLOPT_CONNECTTIMEOUT, 30L);
    curl_easy_setopt (c, CURLOPT_TIMEOUT, timeoutSeconds);
    curl_easy_setopt (c, CURLOPT_LOW_SPEED_LIMIT, 128L);
    curl_easy_setopt (c, CURLOPT_LOW_SPEED_TIME, 20L);
    curl_easy_setopt (c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt (c, CURLOPT_WRITEFUNCTION, WriteCb);
    curl_easy_setopt (c, CURLOPT_WRITEDATA, &buf);

    const CURLcode code = curl_easy_perform (c);
    long http = 0;
    curl_easy_getinfo (c, CURLINFO_RESPONSE_CODE, &http);
    curl_easy_cleanup (c);

    if (code != CURLE_OK || buf.size == 0)
    {
        const char *why = "Connection failed";
        switch (code)
        {
            case CURLE_COULDNT_RESOLVE_HOST: why = "Could not find the server"; break;
            case CURLE_COULDNT_CONNECT:      why = "Server refused the connection"; break;
            case CURLE_OPERATION_TIMEDOUT:   why = "Connection timed out"; break;
            case CURLE_SSL_CONNECT_ERROR:    why = "Secure connection failed"; break;
            case CURLE_PEER_FAILED_VERIFICATION:
                                             why = "Certificate rejected (is the 3DS date right?)"; break;
            case CURLE_HTTP_RETURNED_ERROR:  why = "GitHub said no"; break;
            default: break;
        }
        if (code == CURLE_HTTP_RETURNED_ERROR && http > 0)
            snprintf (lastError, sizeof (lastError), "%s (code %ld)", why, http);
        else
            snprintf (lastError, sizeof (lastError), "%s (%d)", why, (int) code);
        free (buf.data);
        return NULL;
    }
    *outSize = (u32) buf.size;
    return buf.data;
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

// text between  "key": "  and the next quote (GitHub may or may not put spaces around the colon)
static bool JsonString (const char *json, const char *key, char *out, int outSize, const char *mustEndWith)
{
    char pat[64];
    snprintf (pat, sizeof (pat), "\"%s\"", key);
    const char *p = json;
    while ((p = strstr (p, pat)) != NULL)
    {
        p += strlen (pat);
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p != ':') continue;
        p++;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p != '"') continue;
        p++;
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

static u32 BE32 (const u8 *p) { return ((u32) p[0] << 24) | ((u32) p[1] << 16) | ((u32) p[2] << 8) | p[3]; }

// the title id and title version written in the .cia's TMD (for the error message)
static bool CiaTmd (const u8 *d, u32 size, u32 *version, u64 *tid)
{
    u32 certSize, tickSize;
    memcpy (&certSize, d + 8, 4);
    memcpy (&tickSize, d + 12, 4);
    u32 tmd = (0x2020 + 63) & ~63u;
    tmd = (tmd + certSize + 63) & ~63u;
    tmd = (tmd + tickSize + 63) & ~63u;
    if (tmd + 8 > size)
        return false;
    u32 sigLen;
    switch (BE32 (d + tmd))
    {
        case 0x010000: case 0x010003: sigLen = 0x200 + 0x3C; break;
        case 0x010001: case 0x010004: sigLen = 0x100 + 0x3C; break;
        case 0x010002: case 0x010005: sigLen = 0x3C + 0x40;  break;
        default: return false;
    }
    const u32 hdr = tmd + 4 + sigLen;
    if (hdr + 0xA0 > size)
        return false;
    *version = ((u32) d[hdr + 0x9C] << 8) | d[hdr + 0x9D];
    *tid = ((u64) BE32 (d + hdr + 0x4C) << 32) | BE32 (d + hdr + 0x50);
    return true;
}

static bool InstallCia (const u8 *data, u32 size)
{
    lastError[0] = 0;
    if (size < 0x2020 || *(const u32 *) data != 0x2020)     // not a .cia file
    { snprintf (lastError, sizeof (lastError), "not a valid .cia file"); return false; }

    Result rc = amInit ();
    if (R_FAILED (rc))
    {
        snprintf (lastError, sizeof (lastError), "am service, code %08lX", (unsigned long) rc);
        return false;
    }

    Handle cia;
    rc = AM_StartCiaInstall (MEDIATYPE_SD, &cia);
    if (R_FAILED (rc))
    {
        snprintf (lastError, sizeof (lastError), "start step, code %08lX", (unsigned long) rc);
        amExit ();
        return false;
    }

    bool ok = true;
    u32 off = 0;
    while (off < size)
    {
        const u32 n = size - off > 0x10000 ? 0x10000 : size - off;
        u32 written = 0;
        rc = FSFILE_Write (cia, &written, off, data + off, n, 0);
        if (R_FAILED (rc) || written != n)
        {
            u32 newVer = 0, oldVer = 0;
            u64 tid = 0;
            if (CiaTmd (data, size, &newVer, &tid))
            {
                AM_TitleEntry info;
                if (R_SUCCEEDED (AM_GetTitleInfo (MEDIATYPE_SD, 1, &tid, &info)))
                    oldVer = info.version;
            }
            snprintf (lastError, sizeof (lastError), "write at %lu of %lu, code %08lX\nnew v%lu, installed v%lu",
                      (unsigned long) off, (unsigned long) size, (unsigned long) rc,
                      (unsigned long) newVer, (unsigned long) oldVer);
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
    rc = AM_FinishCiaInstall (cia);
    const bool done = R_SUCCEEDED (rc);
    if (!done) snprintf (lastError, sizeof (lastError), "finish step, code %08lX", (unsigned long) rc);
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

static void ShowError (const char *first)
{
    char msg[220];
    snprintf (msg, sizeof (msg), "%s\n%s", first, lastError[0] ? lastError : "Unknown problem");
    ShowAndWait (msg);
}

// ---------------------------------------------------------------------------
// the quiet check when the app starts (More Options). It runs beside the game, so starting is not slowed down,
// and only notes that there is a newer version: the main menu then says so.
// ---------------------------------------------------------------------------
bool checkOnBoot = false;
volatile bool updateAvailable = false;
static Thread bootThread = NULL;

static void BootCheck (void *)
{
    if (!NetUp ())
        return;
    u32 size = 0;
    u8 *json = HttpGet (UPDATE_API_URL, &size, 1024 * 1024, 12);
    if (json)
    {
        char tag[64];
        if (JsonString ((char *) json, "tag_name", tag, sizeof (tag), NULL)
            && VersionNumber (tag) > VersionNumber (APP_VERSION))
            updateAvailable = true;
        free (json);
    }
    NetDown ();
}

static void UpdateBootWait (void)       // before using the network again, and before the app closes
{
    if (!bootThread) return;
    threadJoin (bootThread, U64_MAX);
    threadFree (bootThread);
    bootThread = NULL;
}

void UpdateBootCheck (void)
{
    if (!checkOnBoot || bootThread) return;
    s32 prio = 0x30;
    svcGetThreadPriority (&prio, CUR_THREAD_HANDLE);
    bootThread = threadCreate (BootCheck, NULL, 128 * 1024, prio + 1, -2, false);
    if (bootThread)
        atexit (UpdateBootWait);
}

int
CP_Update (int)
{
    char msg[200];

    UpdateBootWait ();

    // the menu has faded out when this item was chosen: bring the screen back so messages can be seen
    DrawMainMenu ();
    MenuFadeIn ();

    Message ("Checking for updates...");
    if (!NetUp ())
    {
        ShowError ("Could not go online.");
        DrawMainMenu ();
        return 0;
    }

    u32 size = 0;
    u8 *json = HttpGet (UPDATE_API_URL, &size, 1024 * 1024, 90);
    if (!json)
    {
        NetDown ();
        ShowError ("Could not reach GitHub.");
        DrawMainMenu ();
        return 0;
    }

    char *text = (char *) json;     // the download is always followed by a 0 byte
    char tag[64], url[1024];
    const bool found = JsonString (text, "tag_name", tag, sizeof (tag), NULL)
                    && JsonString (text, "browser_download_url", url, sizeof (url), ".cia");
    free (json);

    if (!found)
    {
        NetDown ();
        ShowAndWait ("No update file was found\n"
                     "on GitHub.");
        DrawMainMenu ();
        return 0;
    }

    if (VersionNumber (tag) <= VersionNumber (APP_VERSION))
    {
        NetDown ();
        snprintf (msg, sizeof (msg), "You have the newest version\n(%s).", APP_VERSION);
        ShowAndWait (msg);
        DrawMainMenu ();
        return 0;
    }

    snprintf (msg, sizeof (msg), "New version %s found!\nYou have %s.\nUpdate now?", tag, APP_VERSION);
    if (!Confirm (msg))
    {
        NetDown ();
        DrawMainMenu ();
        return 0;
    }

    Message ("Downloading...\nPlease wait.");
    u32 ciaSize = 0;
    u8 *cia = HttpGet (url, &ciaSize, MAX_CIA_SIZE, 600);
    NetDown ();
    if (!cia)
    {
        ShowError ("The download failed.");
        DrawMainMenu ();
        return 0;
    }

    Message ("Installing...\nDo not turn off\nyour 3DS.");
    const bool ok = InstallCia (cia, ciaSize);
    free (cia);

    if (!ok)
    {
        char em[160];
        snprintf (em, sizeof (em), "The install failed.\nNothing was changed.\n%s", lastError[0] ? lastError : "");
        ShowAndWait (em);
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
