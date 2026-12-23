// The touch screen in menus: red background with the Wolfenstein 3-DS logo.
#include "wl_def.h"
#pragma hdrstop

extern const unsigned char bottomLogoPal[768];
extern const unsigned char bottomLogoPix[320*240];

bool menuMapPreviewOn = false;     // the "Do you want a map?" picture is on the touch screen (the logo must not be drawn over it)

void DrawBottomLogo (void)
{
    VL_BottomSingleBuffer ();
    u8 *fb = gfxGetFramebuffer (GFX_BOTTOM, GFX_LEFT, NULL, NULL);
    AutoMapInvalidate ();
    if (!fb) return;

    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_BOTTOM);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    const int dim = TouchDimNow ();         // touch screen dimming applies here too

    u8 pix[256][4];
    for (int i = 0; i < 256; i++)
    {
        const int r = bottomLogoPal[i * 3] * dim / 100;
        const int g = bottomLogoPal[i * 3 + 1] * dim / 100;
        const int b = bottomLogoPal[i * 3 + 2] * dim / 100;
        if (bpp == 4)      { pix[i][0] = 255; pix[i][1] = b; pix[i][2] = g; pix[i][3] = r; }
        else if (bpp == 3) { pix[i][0] = b; pix[i][1] = g; pix[i][2] = r; }
        else
        {
            const u16 v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
            pix[i][0] = v & 255; pix[i][1] = v >> 8;
        }
    }
    // the touch screen is 240 wide x 320 tall, turned sideways
    for (int bx = 0; bx < 320; bx++)
        for (int by = 0; by < 240; by++)
            memcpy (fb + bpp * (240 * bx + (239 - by)), pix[bottomLogoPix[by * 320 + bx]], bpp);
    // version number, lower right corner (a tiny 5x7 font, drawn double size)
    {
        static const char *const glyph[12][7] = {
            {"01110","10001","10011","10101","11001","10001","01110"},
            {"00100","01100","00100","00100","00100","00100","01110"},
            {"01110","10001","00001","00010","00100","01000","11111"},
            {"11110","00001","00001","01110","00001","00001","11110"},
            {"00010","00110","01010","10010","11111","00010","00010"},
            {"11111","10000","11110","00001","00001","10001","01110"},
            {"00110","01000","10000","11110","10001","10001","01110"},
            {"11111","00001","00010","00100","01000","01000","01000"},
            {"01110","10001","10001","01110","10001","10001","01110"},
            {"01110","10001","10001","01111","00001","00010","01100"},
            {"00000","00000","00000","00000","00000","00000","00100"},
            {"00000","00000","10001","10001","01010","01010","00100"}
        };
        char ver[16];
        snprintf (ver, sizeof (ver), "v%s", APP_VERSION);
        const int n = (int) strlen (ver);
        const int S = 2;
        int x0 = 320 - 4 - n * 6 * S + S;
        const int y0 = 240 - 4 - 7 * S;
        const int c = 230 * dim / 100;
        u8 col[4];
        if (bpp == 4)      { col[0] = 255; col[1] = c; col[2] = c; col[3] = c; }
        else if (bpp == 3) { col[0] = c; col[1] = c; col[2] = c; }
        else { const u16 v = ((c >> 3) << 11) | ((c >> 2) << 5) | (c >> 3); col[0] = v & 255; col[1] = v >> 8; }
        for (int i = 0; i < n; i++)
        {
            const int g = ver[i] == 'v' ? 11 : ver[i] == '.' ? 10 : ver[i] - '0';
            if (g < 0 || g > 11) continue;
            for (int gy = 0; gy < 7; gy++)
                for (int gx = 0; gx < 5; gx++)
                    if (glyph[g][gy][gx] == '1')
                        for (int dy = 0; dy < S; dy++)
                            for (int dx = 0; dx < S; dx++)
                            {
                                const int px = x0 + i * 6 * S + gx * S + dx, py = y0 + gy * S + dy;
                                memcpy (fb + bpp * (240 * px + (239 - py)), col, bpp);
                            }
        }
    }
    gfxFlushBuffers ();
    bottomDirty = false;            // the menus own the touch screen now (nothing to wipe behind them)
}

// leaving the menus: touch screen back to black (the game draws its own bar again)
void ClearBottomScreen (void)
{
    menuMapPreviewOn = false;
    VL_BottomSingleBuffer ();
    u8 *fb = gfxGetFramebuffer (GFX_BOTTOM, GFX_LEFT, NULL, NULL);
    AutoMapInvalidate ();
    if (!fb) return;
    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_BOTTOM);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    memset (fb, 0, 240 * 320 * bpp);
    gfxFlushBuffers ();
    bottomDirty = false;
}

////////////////////////////////////////////////////////////////////
//
// MENUS ON THE TOUCH SCREEN
// While a menu is open, the menu itself (title, black line, red box with the rows) is shown on the touch screen,
// centred. The top screen shows the logo (it pops out in 3D with the 3D slider) and the version number.
// On the "Do you want a map?" screen the top screen shows a picture of the map instead of the logo.
//
////////////////////////////////////////////////////////////////////

extern const unsigned char mapPrevPal[19 * 3];
extern const unsigned char mapPrevFull[320 * 240];
extern const unsigned char mapPrevZoom[320 * 240];

int menuTopScene = 2;               // top screen in menus: 0 = full map picture, 1 = zoomed in map picture, 2 = the logo

static u8 sceneL[240][400][3];      // the top screen picture for the left eye
static u8 sceneR[240][400][3];      // ... and for the right eye
static u32 topL32[240 * 400];       // the left eye, in the screen's own pixel format
static u8 *topRfb = NULL;           // the right eye, already in the 3DS picture layout
static u8 *topLfb = NULL;           // the left eye in the same layout (to write both eyes ourselves after the screen update)
bool menuStereoLogoOn = false;      // the last menu picture was the logo with a 3D shift
static int topRbpp = 0;
static int topBuiltKey = -1;

static void SceneRect (u8 img[240][400][3], int x, int y, int w, int h, const u8 *c)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
        {
            const int xx = x + i, yy = y + j;
            if (xx < 0 || yy < 0 || xx >= 400 || yy >= 240) continue;
            img[yy][xx][0] = c[0]; img[yy][xx][1] = c[1]; img[yy][xx][2] = c[2];
        }
}

static void BuildTopScene (int scene, int shift)
{
    const u8 bgi = bottomLogoPix[0];
    const u8 bg[3] = { bottomLogoPal[bgi * 3], bottomLogoPal[bgi * 3 + 1], bottomLogoPal[bgi * 3 + 2] };
    SceneRect (sceneL, 0, 0, 400, 240, bg);
    SceneRect (sceneR, 0, 0, 400, 240, bg);

    if (scene == 2)
    {
        // the logo: everything that is not the red background. The left eye sees it moved right, the right eye moved left (it pops out)
        for (int by = 0; by < 240; by++)
            for (int bx = 0; bx < 320; bx++)
            {
                const u8 idx = bottomLogoPix[by * 320 + bx];
                if (idx == bgi) continue;
                const u8 *c = &bottomLogoPal[idx * 3];
                const int xl = 40 + bx + shift, xr = 40 + bx - shift;
                if (xl >= 0 && xl < 400) { sceneL[by][xl][0] = c[0]; sceneL[by][xl][1] = c[1]; sceneL[by][xl][2] = c[2]; }
                if (xr >= 0 && xr < 400) { sceneR[by][xr][0] = c[0]; sceneR[by][xr][1] = c[1]; sceneR[by][xr][2] = c[2]; }
            }
        // the version number, lower right (a tiny 5x7 font, drawn double size, popping out a little)
        static const char *const glyph[12][7] = {
            {"01110","10001","10011","10101","11001","10001","01110"},
            {"00100","01100","00100","00100","00100","00100","01110"},
            {"01110","10001","00001","00010","00100","01000","11111"},
            {"11110","00001","00001","01110","00001","00001","11110"},
            {"00010","00110","01010","10010","11111","00010","00010"},
            {"11111","10000","11110","00001","00001","10001","01110"},
            {"00110","01000","10000","11110","10001","10001","01110"},
            {"11111","00001","00010","00100","01000","01000","01000"},
            {"01110","10001","10001","01110","10001","10001","01110"},
            {"01110","10001","10001","01111","00001","00010","01100"},
            {"00000","00000","00000","00000","00000","00000","00100"},
            {"00000","00000","10001","10001","01010","01010","00100"}
        };
        char ver[16];
        snprintf (ver, sizeof (ver), "v%s", APP_VERSION);
        const int n = (int) strlen (ver);
        const int S = 2;
        const int x0 = 400 - 10 - n * 6 * S + S, y0 = 240 - 10 - 7 * S;
        static const u8 white[3] = { 240, 240, 240 };
        for (int i = 0; i < n; i++)
        {
            const int g = ver[i] == 'v' ? 11 : ver[i] == '.' ? 10 : ver[i] - '0';
            if (g < 0 || g > 11) continue;
            for (int gy = 0; gy < 7; gy++)
                for (int gx = 0; gx < 5; gx++)
                    if (glyph[g][gy][gx] == '1')
                    {
                        SceneRect (sceneL, x0 + i * 6 * S + gx * S + shift / 2, y0 + gy * S, S, S, white);
                        SceneRect (sceneR, x0 + i * 6 * S + gx * S - shift / 2, y0 + gy * S, S, S, white);
                    }
        }
    }
    else if (scene == 0 || scene == 1)
    {
        // a real example of the touch screen map (made from a level of the game), the same size as on the touch screen
        static const u8 black[3] = { 0, 0, 0 };
        SceneRect (sceneL, 0, 0, 400, 240, black);
        const unsigned char *img = scene == 1 ? mapPrevZoom : mapPrevFull;
        for (int y = 0; y < 240; y++)
            for (int x = 0; x < 320; x++)
            {
                const u8 *c = &mapPrevPal[img[y * 320 + x] * 3];
                u8 *d = sceneL[y][40 + x];
                d[0] = c[0]; d[1] = c[1]; d[2] = c[2];
            }
        memcpy (sceneR, sceneL, sizeof (sceneR));
    }

    // left eye: the screen's own pixel format
    {
        const SDL_PixelFormat *pf = screen->format;
        u32 lastRgb = 0xFFFFFFFFu, lastVal = 0;
        for (int y = 0; y < 240; y++)
            for (int x = 0; x < 400; x++)
            {
                const u8 *c = sceneL[y][x];
                const u32 rgb = ((u32) c[0] << 16) | ((u32) c[1] << 8) | c[2];
                if (rgb != lastRgb)
                {
                    lastRgb = rgb;
                    lastVal = ((u32) c[0] << pf->Rshift) | ((u32) c[1] << pf->Gshift) | ((u32) c[2] << pf->Bshift) | pf->Amask;
                }
                topL32[y * 400 + x] = lastVal;
            }
    }
    // right eye: the 3DS picture layout
    {
        const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_TOP);
        const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
        if (!topRfb || !topLfb || topRbpp != bpp)
        {
            free (topRfb);
            free (topLfb);
            topRfb = (u8 *) malloc (240 * 400 * bpp);
            topLfb = (u8 *) malloc (240 * 400 * bpp);
            topRbpp = bpp;
        }
        for (int eye = 0; eye < 2; eye++)
        {
            u8 *dst = eye ? topRfb : topLfb;
            if (!dst) continue;
            for (int y = 0; y < 240; y++)
                for (int x = 0; x < 400; x++)
                {
                    const u8 *c = eye ? sceneR[y][x] : sceneL[y][x];
                    u8 *p = dst + bpp * (240 * x + (239 - y));
                    if (bpp == 4)      { const u32 v = ((u32) c[0] << 24) | ((u32) c[1] << 16) | ((u32) c[2] << 8) | 255; memcpy (p, &v, 4); }
                    else if (bpp == 3) { p[0] = c[2]; p[1] = c[1]; p[2] = c[0]; }
                    else               { const u16 v = ((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3); memcpy (p, &v, 2); }
                }
        }
    }
}

// the menu picture (centre 320 of the 400 wide menu surface) onto the touch screen, the logo / map picture onto the top screen
void MenuSplitPresent (SDL_Surface *src)
{
    // ---- touch screen: the menu
    VL_BottomSingleBuffer ();
    u8 *fb = gfxGetFramebuffer (GFX_BOTTOM, GFX_LEFT, NULL, NULL);
    AutoMapInvalidate ();
    if (fb && src->format->palette)
    {
        const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_BOTTOM);
        const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
        const int dim = TouchDimNow ();
        u8 pix[256][4];
        const SDL_Color *pc = src->format->palette->colors;
        for (int i = 0; i < 256; i++)
        {
            const int r = pc[i].r * dim / 100, g = pc[i].g * dim / 100, b = pc[i].b * dim / 100;
            if (bpp == 4)      { pix[i][0] = 255; pix[i][1] = b; pix[i][2] = g; pix[i][3] = r; }
            else if (bpp == 3) { pix[i][0] = b; pix[i][1] = g; pix[i][2] = r; }
            else
            {
                const u16 v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
                pix[i][0] = v & 255; pix[i][1] = v >> 8;
            }
        }
        int sx0 = ((int) src->w - 320) / 2;
        if (sx0 < 0) sx0 = 0;
        const int topPad = 14;                  // some room between the top edge of the touch screen and the menu title
        for (int by = 0; by < 240; by++)
        {
            const int sy = by - topPad;
            if (sy >= src->h)
                break;
            if (sy < 0)
            {
                for (int bx = 0; bx < 320; bx++)
                    memcpy (fb + bpp * (240 * bx + (239 - by)), pix[0x29], bpp);       // the menu's background colour
                continue;
            }
            const u8 *row = (const u8 *) src->pixels + sy * src->pitch + sx0;
            for (int bx = 0; bx < 320; bx++)
                memcpy (fb + bpp * (240 * bx + (239 - by)), pix[row[bx]], bpp);
        }
        gfxFlushBuffers ();
        bottomDirty = false;
    }

    // ---- top screen: logo (3D) or map picture
    if (screen->format->BytesPerPixel != 4)
    {
        SDL_BlitSurface (src, NULL, screen, NULL);
        return;
    }
    if (menuTopScene == 3 && topSurf && src->format->palette)
    {
        // a face with its title: the picture drawn into topSurf, shown flat with the menu's own (fading) colours
        const SDL_Color *pc = src->format->palette->colors;
        const SDL_PixelFormat *pf = screen->format;
        u32 map32[256];
        for (int i = 0; i < 256; i++)
            map32[i] = ((u32) pc[i].r << pf->Rshift) | ((u32) pc[i].g << pf->Gshift) | ((u32) pc[i].b << pf->Bshift) | pf->Amask;
        gfxSet3D (false);
        if (SDL_MUSTLOCK (screen)) SDL_LockSurface (screen);
        for (int y = 0; y < 240 && y < screen->h && y < topSurf->h; y++)
        {
            const u8 *row = (const u8 *) topSurf->pixels + y * topSurf->pitch;
            u32 *out = (u32 *) ((u8 *) screen->pixels + y * screen->pitch);
            for (int x = 0; x < 400 && x < topSurf->w; x++)
                out[x] = map32[row[x]];
        }
        if (SDL_MUSTLOCK (screen)) SDL_UnlockSurface (screen);
        return;
    }
    const int scene = (menuTopScene == 0 || menuTopScene == 1) ? menuTopScene : 2;
    int shift = 0;
    if (scene == 2)
    {
        const float slider = osGet3DSliderState ();
        shift = (int) (slider * 5.0f + 0.5f);
    }
    const GSPGPU_FramebufferFormat tf = gfxGetScreenFormat (GFX_TOP);
    const int tbpp = tf == GSP_RGBA8_OES ? 4 : tf == GSP_BGR8_OES ? 3 : 2;
    const int key = scene * 100 + shift + tbpp * 10000;
    if (key != topBuiltKey)
    {
        BuildTopScene (scene, shift);
        topBuiltKey = key;
    }
    gfxSet3D (shift > 0);
    menuStereoLogoOn = (shift > 0 && topRfb && topLfb);
    if (SDL_MUSTLOCK (screen)) SDL_LockSurface (screen);
    for (int y = 0; y < 240 && y < screen->h; y++)
        memcpy ((u8 *) screen->pixels + y * screen->pitch, &topL32[y * 400], 400 * 4);
    if (SDL_MUSTLOCK (screen)) SDL_UnlockSurface (screen);
    if (shift > 0 && topRfb)
    {
        u8 *fbR = gfxGetFramebuffer (GFX_TOP, GFX_RIGHT, NULL, NULL);
        if (fbR)
            memcpy (fbR, topRfb, 240 * 400 * topRbpp);
    }
}

bool menuViewOnTop = false;         // the Change View screen shows the game picture on the top screen (not the logo)

void DrawBottomMapPreview (int style)       // which picture the top screen shows in menus: 0 full map, 1 zoomed in map, 2 the logo
{
    menuTopScene = (style == 0 || style == 1) ? style : 2;
}

// Shows the screen. With the 3D logo we do it exactly like the 3D game view does (write both eyes ourselves, swap, wait for
// the screen): SDL's own flip would show the same picture in both eyes.
void MenuFlip (void)
{
    extern bool psychedFrame;           // "Get Psyched!" wrote both eyes already (wl_draw.cpp)
    if (psychedFrame)
    {
        psychedFrame = false;
        gfxFlushBuffers ();
        gfxSwapBuffers ();
        gspWaitForVBlank ();
        return;
    }
    if (menuStereoLogoOn && topRfb && topLfb)
    {
        gfxSet3D (true);
        u8 *fl = gfxGetFramebuffer (GFX_TOP, GFX_LEFT, NULL, NULL);
        u8 *fr = gfxGetFramebuffer (GFX_TOP, GFX_RIGHT, NULL, NULL);
        if (fl && fr)
        {
            memcpy (fl, topLfb, 240 * 400 * topRbpp);
            memcpy (fr, topRfb, 240 * 400 * topRbpp);
            gfxFlushBuffers ();
            gfxSwapBuffers ();
            gspWaitForVBlank ();
            return;
        }
    }
    SDL_Flip (screen);
}
