// The touch screen in menus: red background with the Wolfenstein 3-DS logo.
#include "wl_def.h"
#pragma hdrstop

extern const unsigned char bottomLogoPal[768];
extern const unsigned char bottomLogoPix[320*240];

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
    gfxFlushBuffers ();
    bottomDirty = false;            // the menus own the touch screen now (nothing to wipe behind them)
}

// leaving the menus: touch screen back to black (the game draws its own bar again)
void ClearBottomScreen (void)
{
    VL_BottomSingleBuffer ();
    u8 *fb = gfxGetFramebuffer (GFX_BOTTOM, GFX_LEFT, NULL, NULL);
    if (!fb) return;
    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_BOTTOM);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    memset (fb, 0, 240 * 320 * bpp);
    gfxFlushBuffers ();
    bottomDirty = false;
}
