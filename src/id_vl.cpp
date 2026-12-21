// ID_VL.C

#include <string.h>
#include <3ds.h>
#include "wl_def.h"
#pragma hdrstop

// Uncomment the following line, if you get destination out of bounds
// assertion errors and want to ignore them during debugging
//#define IGNORE_BAD_DEST

#ifdef IGNORE_BAD_DEST
#undef assert
#define assert(x) if(!(x)) return
#define assert_ret(x) if(!(x)) return 0
#else
#define assert_ret(x) assert(x)
#endif

boolean fullscreen = true;
boolean usedoublebuffering = true;
unsigned screenWidth = 400;
unsigned screenHeight = 240;
unsigned screenBits = 32;      // use "best" color depth according to libSDL  // ADDEDFIX 0

SDL_Surface *screen = NULL;
unsigned screenPitch;

SDL_Surface *screenBuffer = NULL;
unsigned bufferPitch;

SDL_Surface *curSurface = NULL;
unsigned curPitch;

unsigned scaleFactor;

boolean	 screenfaded;
unsigned bordercolor;

SDL_Color palette1[256], palette2[256];
SDL_Color curpal[256];


#define CASSERT(x) extern int ASSERT_COMPILE[((x) != 0) * 2 - 1];
#define RGB(r, g, b) {(r)*255/63, (g)*255/63, (b)*255/63, 0}

SDL_Color gamepal[]={
#ifdef SPEAR
    #include "sodpal.inc"
#else
    #include "wolfpal.inc"
#endif
};

CASSERT(lengthof(gamepal) == 256)

//===========================================================================


/*
=======================
=
= VL_Shutdown
=
=======================
*/

void	VL_Shutdown (void)
{
	//VL_SetTextMode ();
}


/*
=======================
=
= VL_SetVGAPlaneMode
=
=======================
*/

void	VL_SetVGAPlaneMode (void)
{
#ifdef SPEAR
    SDL_WM_SetCaption("Spear of Destiny", NULL);
#else
    SDL_WM_SetCaption("Wolfenstein 3D", NULL);
#endif

    if(screenBits == 0)     // ADDEDFIX 0
    {
        const SDL_VideoInfo *vidInfo = SDL_GetVideoInfo();
        screenBits = vidInfo->vfmt->BitsPerPixel;
    }

    screen = SDL_SetVideoMode(screenWidth, screenHeight, 32, SDL_TOPSCR | SDL_CONSOLEBOTTOM | SDL_DOUBLEBUF);
    if(!screen)
    {
        printf("Unable to set %ix%ix%i video mode: %s\n", screenWidth,
            screenHeight, screenBits, SDL_GetError());
        exit(1);
    }
    if((screen->flags & SDL_DOUBLEBUF) != SDL_DOUBLEBUF)
        usedoublebuffering = false;
    SDL_ShowCursor(SDL_DISABLE);

    SDL_SetColors(screen, gamepal, 0, 256);
    memcpy(curpal, gamepal, sizeof(SDL_Color) * 256);

    screenBuffer = SDL_CreateRGBSurface(SDL_SWSURFACE, screenWidth,
        screenHeight, 8, 0, 0, 0, 0);
    if(!screenBuffer)
    {
        printf("Unable to create screen buffer surface: %s\n", SDL_GetError());
        exit(1);
    }
    SDL_SetColors(screenBuffer, gamepal, 0, 256);

    screenPitch = screen->pitch;
    bufferPitch = screenBuffer->pitch;

    curSurface = screenBuffer;
    curPitch = bufferPitch;

    scaleFactor = screenWidth/320;
    if(screenHeight/200 < scaleFactor) scaleFactor = screenHeight/200;

    pixelangle = (short *) malloc(screenWidth * sizeof(short));
    CHECKMALLOCRESULT(pixelangle);
    wallheight = (int *) malloc(screenWidth * sizeof(int));
    CHECKMALLOCRESULT(wallheight);
}

/*
=============================================================================

						PALETTE OPS

		To avoid snow, do a WaitVBL BEFORE calling these

=============================================================================
*/

/*
=================
=
= VL_ConvertPalette
=
=================
*/

void VL_ConvertPalette(byte *srcpal, SDL_Color *destpal, int numColors)
{
    for(int i=0; i<numColors; i++)
    {
        destpal[i].r = *srcpal++;
        destpal[i].g = *srcpal++;
        destpal[i].b = *srcpal++;
    }
}

/*
=================
=
= VL_FillPalette
=
=================
*/

void VL_FillPalette (int red, int green, int blue)
{
    int i;
    SDL_Color pal[256];

    for(i=0; i<256; i++)
    {
        pal[i].r = red;
        pal[i].g = green;
        pal[i].b = blue;
    }

    VL_SetPalette(pal, true);
}

//===========================================================================

/*
=================
=
= VL_SetColor
=
=================
*/

// When stretchScreen is on, the 320x200 picture area is stretched to fill the whole
// 400x240 top screen (used for the boot screen and the credits screen).
bool stretchScreen = false;

//
// MENU STEREO 3D
// While a menu is open, everything drawn is also tagged with a depth layer:
//   0 = background, 1 = red box (pushed in), 2 = text/titles/options (pop out), 3 = selection gun (pops out most)
//
bool menuStereo = false;
static bool presentFading = false;      // true while a palette change / fade step is being shown
int menuDepth = 2;          // layer given to what is drawn now
int menuDepthForce = -1;    // >= 0: every drawing goes to this layer
static byte *depthMap = NULL;

void VL_MarkDepth (int x, int y, int w, int h, int color)
{
    return;     // menu 3D is switched off for now: nothing to record
    if(!menuStereo) return;
    if(!depthMap)
    {
        depthMap = (byte *) calloc(screenWidth * screenHeight, 1);
        if(!depthMap) return;
    }
    int d = menuDepth;
    if(menuDepthForce >= 0) d = menuDepthForce;
    else if(color == 0x2d) d = 1;       // the red menu box colour
    else if(color == 0x29) d = 0;       // the plain background colour

    if(x < 0) { w += x; x = 0; }
    if(y < 0) { h += y; y = 0; }
    if(x + w > (int) screenWidth) w = screenWidth - x;
    if(y + h > (int) screenHeight) h = screenHeight - y;
    for(int yy = 0; yy < h; yy++)
        memset(depthMap + (y + yy) * screenWidth + x, d, w > 0 ? w : 0);
}

static void MenuStereoPresent (SDL_Surface *src, float s)
{
    gfxSet3D(true);
    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat(GFX_TOP);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;

    const SDL_Color *pal = src->format->palette->colors;
    Uint32 mapL[256];
    u32 mapR[256];
    for(int i = 0; i < 256; i++)
    {
        const SDL_Color &c = pal[i];
        mapL[i] = SDL_MapRGB(screen->format, c.r, c.g, c.b);
        if(bpp == 4)      mapR[i] = ((u32) c.r << 24) | ((u32) c.g << 16) | ((u32) c.b << 8) | 255;
        else if(bpp == 3) mapR[i] = ((u32) c.r << 16) | ((u32) c.g << 8) | c.b;
        else              mapR[i] = ((c.r >> 3) << 11) | ((c.g >> 2) << 5) | (c.b >> 3);
    }

    // layer 0 background, 1 red box (pushed in), 2 text and titles, 3 selection gun
    const int layerShift[4] = { 0, (int) (-5 * s - 0.5f), (int) (5 * s + 0.5f), (int) (10 * s + 0.5f) };
    const int order[4] = { 1, 0, 2, 3 };       // back to front

    const int W = screenWidth, H = screenHeight;
    u8 *fbR = gfxGetFramebuffer(GFX_TOP, GFX_RIGHT, NULL, NULL);
    if(SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);

    static byte line[1024];
    for(int eye = 0; eye < 2; eye++)
    {
        const int sign = eye ? -1 : 1;
        for(int y = 0; y < H; y++)
        {
            const byte *srow = (const byte *) src->pixels + y * src->pitch;
            const byte *drow = depthMap ? depthMap + y * W : NULL;
            // what is behind the text and the gun: the nearest red-box / background colour on this row
            // (so no red "shadow" is left where a front piece moved away)
            {
                int last = -1;
                for(int x = 0; x < W; x++)
                {
                    if(!drow || drow[x] < 2) { line[x] = srow[x]; last = x; }
                    else if(last >= 0) line[x] = line[last];
                    else line[x] = 0x29;
                }
                int next = -1;
                for(int x = W - 1; x >= 0; x--)
                {
                    if(!drow || drow[x] < 2) next = x;
                    else if(last < 0 || line[x] == 0x29) { if(next >= 0) line[x] = srow[next]; }
                }
            }
            if(s <= 0.001f)
                memcpy(line, srow, W);          // fading: both eyes get the same flat picture
            else
            for(int oi = 0; oi < 4; oi++)
            {
                const int d = order[oi];
                const int sh = sign * layerShift[d];
                for(int x = 0; x < W; x++)
                {
                    if((drow ? drow[x] : 0) != d) continue;
                    const int nx = x + sh;
                    if(nx >= 0 && nx < W) line[nx] = srow[x];
                }
            }
            if(eye == 0)
            {
                Uint32 *out = (Uint32 *) ((Uint8 *) screen->pixels + y * screen->pitch);
                for(int x = 0; x < W; x++) out[x] = mapL[line[x]];
            }
            else if(fbR)
            {
                for(int x = 0; x < W; x++)
                {
                    u8 *p = fbR + bpp * (240 * x + (239 - y));
                    const u32 v = mapR[line[x]];
                    if(bpp == 4)      *(u32 *) p = v;
                    else if(bpp == 3) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; }
                    else              *(u16 *) p = (u16) v;
                }
            }
        }
    }
    if(SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);
}

// In menus the touch screen is filled with the menu's background red (and fades with it);
// only the Change View preview at max fullscreen shows the touch screen layout.
// The touch screen must have ONE picture buffer: with two, every screen update swaps them and the
// picture we drew jumps back and forth (this made the bar and the prompts "move around").
void VL_BottomSingleBuffer (void)
{
    static bool done = false;
    if(!done)
    {
        done = true;
        gfxSetDoubleBuffering(GFX_BOTTOM, false);
    }
}

static void MenuBottomScreen (SDL_Surface *src)
{
    VL_BottomSingleBuffer();
    if(menuBottomPreview && ingame)
    {
        DrawBottomBar();
        return;
    }
    u8 *fb = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, NULL, NULL);
    if(!fb || !src->format->palette) return;

    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat(GFX_BOTTOM);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    // red background with the button prompts: drawn small, then enlarged 2x over the whole touch screen
    static SDL_Surface *ps = NULL;
    if(!ps)
    {
        ps = SDL_CreateRGBSurface(SDL_SWSURFACE, 160, 120, 8, 0, 0, 0, 0);
        if(!ps) return;
    }
    SDL_SetColors(ps, src->format->palette->colors, 0, 256);
    DrawBottomPrompts(ps);

    u8 pix[256][4];
    for(int i = 0; i < 256; i++)
    {
        const SDL_Color &c = src->format->palette->colors[i];
        if(bpp == 4)      { pix[i][0] = 255; pix[i][1] = c.b; pix[i][2] = c.g; pix[i][3] = c.r; }
        else if(bpp == 3) { pix[i][0] = c.b; pix[i][1] = c.g; pix[i][2] = c.r; }
        else
        {
            const u16 v = ((c.r >> 3) << 11) | ((c.g >> 2) << 5) | (c.b >> 3);
            pix[i][0] = v & 255; pix[i][1] = v >> 8;
        }
    }
    for(int bx = 0; bx < 320; bx++)
        for(int by = 0; by < 240; by++)
        {
            const byte idx = ((const byte *) ps->pixels)[(by / 2) * ps->pitch + bx / 2];
            // the touch screen is 240 wide x 320 tall, turned sideways
            memcpy(fb + bpp * (240 * bx + (239 - by)), pix[idx], bpp);
        }
    gfxFlushBuffers();
    bottomDirty = true;         // the game clears it again when it takes over
}

void VL_PresentBuffer (SDL_Surface *src)
{
    menuStereoLogoOn = false;
    // menus: the menu itself is on the touch screen, the top screen shows the logo (or a map picture)
    if(menuStereo && !menuBottomPreview && !menuViewOnTop && screen->format->BytesPerPixel == 4)
    {
        MenuSplitPresent(src);
        return;
    }

    // Touch screen in menus (red background + prompts) is switched off while we hunt the submenu crash
    // in menus the touch screen is plain black (never the in-game status bar), once per menu visit
    if(menuStereo && bottomDirty && !menuBottomPreview)
    {
        VL_BottomSingleBuffer();
        u8 *bfb = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, NULL, NULL);
        if(bfb)
        {
            const GSPGPU_FramebufferFormat bf = gfxGetScreenFormat(GFX_BOTTOM);
            const int bb = bf == GSP_RGBA8_OES ? 4 : bf == GSP_BGR8_OES ? 3 : 2;
            memset(bfb, 0, 240 * 320 * bb);
            gfxFlushBuffers();
        }
        bottomDirty = false;
    }

    // menus: keep the red logo on the touch screen (drawn again a few times a second)
    if(menuStereo && !menuBottomPreview && !menuMapPreviewOn)
    {
        static unsigned lastLogo = 0;
        const unsigned nowT = SDL_GetTicks();
        if(nowT - lastLogo > 250)
        {
            lastLogo = nowT;
            DrawBottomLogo();
        }
    }

    const bool menuBottomEnabled = false;
    if(menuBottomEnabled && menuStereo)
        MenuBottomScreen(src);

    // Stereo 3D on the menus is switched off for now (set to true to bring it back)
    const bool menuStereoEnabled = false;
    if(menuStereoEnabled && menuStereo && screen->format->BytesPerPixel == 4 && src->w == (int) screenWidth
        && src->h == (int) screenHeight && !stretchScreen)
    {
        const float slider = osGet3DSliderState();
        if(slider > 0.03f)
        {
            // while the screen fades, show the plain picture in both eyes (steadier, faster)
            MenuStereoPresent(src, presentFading ? 0.0f : slider);
            return;
        }
    }
    gfxSet3D (false);       // other screens and fades are flat (only the 3D game view and menus use stereo)
    if(!stretchScreen || src->w < 320 || src->h < 200 || screen->format->BytesPerPixel != 4)
    {
        SDL_BlitSurface(src, NULL, screen, NULL);
        return;
    }

    Uint32 map[256];
    SDL_Color *pal = src->format->palette->colors;
    for(int i = 0; i < 256; i++)
        map[i] = SDL_MapRGB(screen->format, pal[i].r, pal[i].g, pal[i].b);

    if(SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    for(unsigned y = 0; y < screenHeight; y++)
    {
        Uint8 *srow = (Uint8 *) src->pixels + (y * 200 / screenHeight) * src->pitch;
        Uint32 *drow = (Uint32 *) ((Uint8 *) screen->pixels + y * screen->pitch);
        for(unsigned x = 0; x < screenWidth; x++)
            drow[x] = map[srow[x * 320 / screenWidth]];
    }
    if(SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);
}

void VL_SetColor	(int color, int red, int green, int blue)
{
    SDL_Color col = { (Uint8) red, (Uint8) green, (Uint8) blue };
    curpal[color] = col;

    if(screenBits == 8)
        SDL_SetPalette(screen, SDL_PHYSPAL, &col, color, 1);
    else
    {
        SDL_SetPalette(curSurface, SDL_LOGPAL, &col, color, 1);
        presentFading = true;
        VL_PresentBuffer(curSurface);
        presentFading = false;
        SDL_Flip(screen);
        MenuStereoFinish();
    }
}

//===========================================================================

/*
=================
=
= VL_GetColor
=
=================
*/

void VL_GetColor	(int color, int *red, int *green, int *blue)
{
    SDL_Color *col = &curpal[color];
    *red = col->r;
    *green = col->g;
    *blue = col->b;
}

//===========================================================================

/*
=================
=
= VL_SetPalette
=
=================
*/

void VL_SetPalette (SDL_Color *palette, bool forceupdate)
{
    memcpy(curpal, palette, sizeof(SDL_Color) * 256);

    if(screenBits == 8)
        SDL_SetPalette(screen, SDL_PHYSPAL, palette, 0, 256);
    else
    {
        SDL_SetPalette(curSurface, SDL_LOGPAL, palette, 0, 256);
        if(forceupdate)
        {
            presentFading = true;
            VL_PresentBuffer(curSurface);
            presentFading = false;
            SDL_Flip(screen);
            MenuStereoFinish();
        }
    }
}


//===========================================================================

/*
=================
=
= VL_GetPalette
=
=================
*/

void VL_GetPalette (SDL_Color *palette)
{
    memcpy(palette, curpal, sizeof(SDL_Color) * 256);
}


//===========================================================================

/*
=================
=
= VL_FadeOut
=
= Fades the current palette to the given color in the given number of steps
=
=================
*/

void VL_FadeOut (int start, int end, int red, int green, int blue, int steps)
{
	int		    i,j,orig,delta;
	SDL_Color   *origptr, *newptr;

    red = red * 255 / 63;
    green = green * 255 / 63;
    blue = blue * 255 / 63;

	VL_WaitVBL(1);
	VL_GetPalette(palette1);
	memcpy(palette2, palette1, sizeof(SDL_Color) * 256);

//
// fade through intermediate frames
//
	for (i=0;i<steps;i++)
	{
		origptr = &palette1[start];
		newptr = &palette2[start];
		for (j=start;j<=end;j++)
		{
			orig = origptr->r;
			delta = red-orig;
			newptr->r = orig + delta * i / steps;
			orig = origptr->g;
			delta = green-orig;
			newptr->g = orig + delta * i / steps;
			orig = origptr->b;
			delta = blue-orig;
			newptr->b = orig + delta * i / steps;
			origptr++;
			newptr++;
		}

		if(!usedoublebuffering || screenBits == 8) VL_WaitVBL(1);
		VL_SetPalette (palette2, true);
	}

//
// final color
//
	VL_FillPalette (red,green,blue);

	screenfaded = true;
}


/*
=================
=
= VL_FadeIn
=
=================
*/

void VL_FadeIn (int start, int end, SDL_Color *palette, int steps)
{
	int i,j,delta;

	VL_WaitVBL(1);
	VL_GetPalette(palette1);
	memcpy(palette2, palette1, sizeof(SDL_Color) * 256);

//
// fade through intermediate frames
//
	for (i=0;i<steps;i++)
	{
		for (j=start;j<=end;j++)
		{
			delta = palette[j].r-palette1[j].r;
			palette2[j].r = palette1[j].r + delta * i / steps;
			delta = palette[j].g-palette1[j].g;
			palette2[j].g = palette1[j].g + delta * i / steps;
			delta = palette[j].b-palette1[j].b;
			palette2[j].b = palette1[j].b + delta * i / steps;
		}

		if(!usedoublebuffering || screenBits == 8) VL_WaitVBL(1);
		VL_SetPalette(palette2, true);
	}

//
// final color
//
	VL_SetPalette (palette, true);
	screenfaded = false;
}

/*
=============================================================================

							PIXEL OPS

=============================================================================
*/

byte *VL_LockSurface(SDL_Surface *surface)
{
    if(SDL_MUSTLOCK(surface))
    {
        if(SDL_LockSurface(surface) < 0)
            return NULL;
    }
    return (byte *) surface->pixels;
}

void VL_UnlockSurface(SDL_Surface *surface)
{
    if(SDL_MUSTLOCK(surface))
    {
        SDL_UnlockSurface(surface);
    }
}

/*
=================
=
= VL_Plot
=
=================
*/

void VL_Plot (int x, int y, int color)
{
    byte *ptr;

    assert(x >= 0 && (unsigned) x < screenWidth
            && y >= 0 && (unsigned) y < screenHeight
            && "VL_Plot: Pixel out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return;

    ptr[y * curPitch + x] = color;

    VL_UnlockSurface(curSurface);
}

/*
=================
=
= VL_GetPixel
=
=================
*/

byte VL_GetPixel (int x, int y)
{
    byte *ptr;
    byte col;

    assert_ret(x >= 0 && (unsigned) x < screenWidth
            && y >= 0 && (unsigned) y < screenHeight
            && "VL_GetPixel: Pixel out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return 0;

    col = ((byte *) curSurface->pixels)[y * curPitch + x];

    VL_UnlockSurface(curSurface);

    return col;
}


/*
=================
=
= VL_Hlin
=
=================
*/

void VL_Hlin (unsigned x, unsigned y, unsigned width, int color)
{
    byte *ptr;
    if(menuStereo) VL_MarkDepth(x, y, width, 1, color);

    assert(x >= 0 && x + width <= screenWidth
            && y >= 0 && y < screenHeight
            && "VL_Hlin: Destination rectangle out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return;

    memset(ptr + y * curPitch + x, color, width);

    VL_UnlockSurface(curSurface);
}


/*
=================
=
= VL_Vlin
=
=================
*/

void VL_Vlin (int x, int y, int height, int color)
{
	byte *ptr;
	if(menuStereo) VL_MarkDepth(x, y, 1, height, color);

	assert(x >= 0 && (unsigned) x < screenWidth
			&& y >= 0 && (unsigned) y + height <= screenHeight
			&& "VL_Vlin: Destination rectangle out of bounds!");

	ptr = VL_LockSurface(curSurface);
	if(ptr == NULL) return;

	ptr += y * curPitch + x;

	while (height--)
	{
		*ptr = color;
		ptr += curPitch;
	}

	VL_UnlockSurface(curSurface);
}


/*
=================
=
= VL_Bar
=
=================
*/

void VL_BarScaledCoord (int scx, int scy, int scwidth, int scheight, int color)
{
	byte *ptr;
	if(menuStereo) VL_MarkDepth(scx, scy, scwidth, scheight, color);

	assert(scx >= 0 && (unsigned) scx + scwidth <= screenWidth
			&& scy >= 0 && (unsigned) scy + scheight <= screenHeight
			&& "VL_BarScaledCoord: Destination rectangle out of bounds!");

	ptr = VL_LockSurface(curSurface);
	if(ptr == NULL) return;

	ptr += scy * curPitch + scx;

	while (scheight--)
	{
		memset(ptr, color, scwidth);
		ptr += curPitch;
	}
	VL_UnlockSurface(curSurface);
}

/*
============================================================================

							MEMORY OPS

============================================================================
*/

/*
=================
=
= VL_MemToLatch
=
=================
*/

void VL_MemToLatch(byte *source, int width, int height,
    SDL_Surface *destSurface, int x, int y)
{
    byte *ptr;
    int xsrc, ysrc, pitch;

    assert(x >= 0 && (unsigned) x + width <= screenWidth
            && y >= 0 && (unsigned) y + height <= screenHeight
            && "VL_MemToLatch: Destination rectangle out of bounds!");

    ptr = VL_LockSurface(destSurface);
    if(ptr == NULL) return;

    pitch = destSurface->pitch;
    ptr += y * pitch + x;
    for(ysrc = 0; ysrc < height; ysrc++)
    {
        for(xsrc = 0; xsrc < width; xsrc++)
        {
            ptr[ysrc * pitch + xsrc] = source[(ysrc * (width >> 2) + (xsrc >> 2))
                + (xsrc & 3) * (width >> 2) * height];
        }
    }
    VL_UnlockSurface(destSurface);
}

//===========================================================================


/*
=================
=
= VL_MemToScreenScaledCoord
=
= Draws a block of data to the screen with scaling according to scaleFactor.
=
=================
*/

void VL_MemToScreenScaledCoord (byte *source, int width, int height, int destx, int desty)
{
    byte *ptr;
    int i, j, sci, scj;
    unsigned m, n;
    if(menuStereo) VL_MarkDepth(destx, desty, width * scaleFactor, height * scaleFactor, -1);

    assert(destx >= 0 && destx + width * scaleFactor <= screenWidth
            && desty >= 0 && desty + height * scaleFactor <= screenHeight
            && "VL_MemToScreenScaledCoord: Destination rectangle out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return;

    for(j = 0, scj = 0; j < height; j++, scj += scaleFactor)
    {
        for(i = 0, sci = 0; i < width; i++, sci += scaleFactor)
        {
            byte col = source[(j * (width >> 2) + (i >> 2)) + (i & 3) * (width >> 2) * height];
            for(m = 0; m < scaleFactor; m++)
            {
                for(n = 0; n < scaleFactor; n++)
                {
                    ptr[(scj + m + desty) * curPitch + sci + n + destx] = col;
                }
            }
        }
    }
    VL_UnlockSurface(curSurface);
}

/*
=================
=
= VL_MemToScreenScaledCoord
=
= Draws a part of a block of data to the screen.
= The block has the size origwidth*origheight.
= The part at (srcx, srcy) has the size width*height
= and will be painted to (destx, desty) with scaling according to scaleFactor.
=
=================
*/

void VL_MemToScreenScaledCoord (byte *source, int origwidth, int origheight, int srcx, int srcy,
                                int destx, int desty, int width, int height)
{
    byte *ptr;
    int i, j, sci, scj;
    unsigned m, n;
    if(menuStereo) VL_MarkDepth(destx, desty, width * scaleFactor, height * scaleFactor, -1);

    assert(destx >= 0 && destx + width * scaleFactor <= screenWidth
            && desty >= 0 && desty + height * scaleFactor <= screenHeight
            && "VL_MemToScreenScaledCoord: Destination rectangle out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return;

    for(j = 0, scj = 0; j < height; j++, scj += scaleFactor)
    {
        for(i = 0, sci = 0; i < width; i++, sci += scaleFactor)
        {
            byte col = source[((j + srcy) * (origwidth >> 2) + ((i + srcx) >>2 ))
                + ((i + srcx) & 3) * (origwidth >> 2) * origheight];

            for(m = 0; m < scaleFactor; m++)
            {
                for(n = 0; n < scaleFactor; n++)
                {
                    ptr[(scj + m + desty) * curPitch + sci + n + destx] = col;
                }
            }
        }
    }
    VL_UnlockSurface(curSurface);
}

//==========================================================================

/*
=================
=
= VL_LatchToScreen
=
=================
*/

void VL_LatchToScreenScaledCoord(SDL_Surface *source, int xsrc, int ysrc,
    int width, int height, int scxdest, int scydest)
{
	assert(scxdest >= 0 && scxdest + width * scaleFactor <= screenWidth
			&& scydest >= 0 && scydest + height * scaleFactor <= screenHeight
			&& "VL_LatchToScreenScaledCoord: Destination rectangle out of bounds!");

	if(scaleFactor == 1)
    {
        // HACK: If screenBits is not 8 and the screen is faded out, the
        //       result will be black when using SDL_BlitSurface. The reason
        //       is that the logical palette needed for the transformation
        //       to the screen color depth is not equal to the logical
        //       palette of the latch (the latch is not faded). Therefore,
        //       SDL tries to map the colors...
        //       The result: All colors are mapped to black.
        //       So, we do the blit on our own...
        if(screenBits != 8)
        {
            byte *src, *dest;
            unsigned srcPitch;
            int i, j;

            src = VL_LockSurface(source);
            if(src == NULL) return;

            srcPitch = source->pitch;

            dest = VL_LockSurface(curSurface);
            if(dest == NULL) return;

            for(j = 0; j < height; j++)
            {
                for(i = 0; i < width; i++)
                {
                    byte col = src[(ysrc + j)*srcPitch + xsrc + i];
                    dest[(scydest + j) * curPitch + scxdest + i] = col;
                }
            }
            VL_UnlockSurface(curSurface);
            VL_UnlockSurface(source);
        }
        else
        {
            SDL_Rect srcrect = { (Sint16) xsrc, (Sint16) ysrc, (Uint16) width, (Uint16) height };
            SDL_Rect destrect = { (Sint16) scxdest, (Sint16) scydest, 0, 0 }; // width and height are ignored
            SDL_BlitSurface(source, &srcrect, curSurface, &destrect);
        }
    }
    else
    {
        byte *src, *dest;
        unsigned srcPitch;
        int i, j, sci, scj;
        unsigned m, n;

        src = VL_LockSurface(source);
        if(src == NULL) return;

        srcPitch = source->pitch;

        dest = VL_LockSurface(curSurface);
        if(dest == NULL) return;

        for(j = 0, scj = 0; j < height; j++, scj += scaleFactor)
        {
            for(i = 0, sci = 0; i < width; i++, sci += scaleFactor)
            {
                byte col = src[(ysrc + j)*srcPitch + xsrc + i];
                for(m = 0; m < scaleFactor; m++)
                {
                    for(n = 0; n < scaleFactor; n++)
                    {
                        dest[(scydest + scj + m) * curPitch + scxdest + sci + n] = col;
                    }
                }
            }
        }
        VL_UnlockSurface(curSurface);
        VL_UnlockSurface(source);
    }
}

//===========================================================================

/*
=================
=
= VL_ScreenToScreen
=
=================
*/

void VL_ScreenToScreen (SDL_Surface *source, SDL_Surface *dest)
{
    SDL_BlitSurface(source, NULL, dest, NULL);
}
