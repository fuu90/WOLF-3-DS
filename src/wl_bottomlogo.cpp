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
    if (!fb) return;
    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_BOTTOM);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    memset (fb, 0, 240 * 320 * bpp);
    gfxFlushBuffers ();
    bottomDirty = false;
}

// the "Do you want a map?" screen: a small made-up map on the touch screen (same colours as the real map)
void DrawBottomMapPreview (int style)
{
    if (style == 2)                 // no map: the usual red logo
    {
        menuMapPreviewOn = false;
        DrawBottomLogo ();
        return;
    }
    menuMapPreviewOn = true;
    VL_BottomSingleBuffer ();
    u8 *fb = gfxGetFramebuffer (GFX_BOTTOM, GFX_LEFT, NULL, NULL);
    if (!fb) return;

    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_BOTTOM);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    const int dim = TouchDimNow ();

    struct Rgb { int r, g, b; };
    const Rgb back = { 0, 0, 0 }, wall = { 40, 46, 78 }, floorC = { 58, 66, 104 }, door = { 200, 148, 70 };
    const Rgb gold = { 255, 215, 0 }, food = { 110, 240, 130 }, ammo = { 255, 225, 70 }, player = { 255, 255, 255 };

    struct Put
    {
        u8 *fb; int bpp, dim;
        void pix (int x, int y, const Rgb &c) const
        {
            if (x < 0 || y < 0 || x >= 320 || y >= 240) return;
            const int r = c.r * dim / 100, g = c.g * dim / 100, b = c.b * dim / 100;
            u8 p[4];
            if (bpp == 4)      { p[0] = 255; p[1] = b; p[2] = g; p[3] = r; }
            else if (bpp == 3) { p[0] = b; p[1] = g; p[2] = r; }
            else { const u16 v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3); p[0] = v & 255; p[1] = v >> 8; }
            memcpy (fb + bpp * (240 * x + (239 - y)), p, bpp);
        }
        void rect (int x, int y, int w, int h, const Rgb &c) const
        {
            for (int j = 0; j < h; j++)
                for (int i = 0; i < w; i++)
                    pix (x + i, y + j, c);
        }
    } put = { fb, bpp, dim };

    put.rect (0, 0, 320, 240, back);

    static const char *const pic[9] =
    {
        "##############",
        "#....#.......#",
        "#....D.....g.#",
        "#....#..f....#",
        "###D###..#####",
        "#....#..#....#",
        "#....Dp..D.a.#",
        "#....#..#....#",
        "##############"
    };
    // style 0: the whole picture; style 1: only 9 x 7 tiles around the player, bigger
    const int C = style == 1 ? 30 : 20;
    const int cols = style == 1 ? 9 : 14, rows = style == 1 ? 7 : 9;
    const int startX = style == 1 ? 6 - 4 : 0, startY = style == 1 ? 6 - 3 : 0;
    const int x0 = (320 - cols * C) / 2, y0 = (240 - rows * C) / 2;
    for (int yy = 0; yy < rows; yy++)
        for (int xx = 0; xx < cols; xx++)
        {
            const int x = startX + xx, y = startY + yy;
            if (x < 0 || y < 0 || x >= 14 || y >= 9)
                continue;                                   // outside the picture: stays black
            const char ch = pic[y][x];
            const int px = x0 + xx * C, py = y0 + yy * C;
            put.rect (px, py, C, C, ch == '#' ? wall : floorC);
            if (ch == 'D')
            {
                if (x > 0 && pic[y][x - 1] == '#')
                    put.rect (px, py + C / 2 - 3, C, 6, door);      // door in a horizontal wall
                else
                    put.rect (px + C / 2 - 3, py, 6, C, door);      // door in a vertical wall
            }
            else if (ch == 'g') put.rect (px + 3, py + 3, C - 6, C - 6, gold);
            else if (ch == 'f') put.rect (px + 3, py + 3, C - 6, C - 6, food);
            else if (ch == 'a') put.rect (px + 3, py + 3, C - 6, C - 6, ammo);
            else if (ch == 'p' && style == 0) put.rect (px + 3, py + 3, C - 6, C - 6, player);
        }
    if (style == 1)                 // the player: a white triangle in the middle, looking up
    {
        const int cx = x0 + cols * C / 2, cy = y0 + rows * C / 2;
        for (int j = -11; j <= 9; j++)
        {
            const int half = (j + 11) * 8 / 20;
            put.rect (cx - half, cy + j, half * 2 + 1, 1, player);
        }
    }
    gfxFlushBuffers ();
    bottomDirty = false;
}
