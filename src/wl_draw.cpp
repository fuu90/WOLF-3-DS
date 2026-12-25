// WL_DRAW.C

#include <3ds.h>
#include "wl_def.h"
#pragma hdrstop

#include "wl_cloudsky.h"
#include "wl_atmos.h"
#include "wl_shade.h"

/*
=============================================================================

                               LOCAL CONSTANTS

=============================================================================
*/

// the door is the last picture before the sprites
#define DOORWALL        (PMSpriteStart-8)

#define ACTORSIZE       0x4000

/*
=============================================================================

                              GLOBAL VARIABLES

=============================================================================
*/

static byte *vbuf = NULL;
unsigned vbufPitch = 0;

int32_t    lasttimecount;
int32_t    frameon;
boolean fpscounter;

int fps_frames=0, fps_time=0, fps=0;

int *wallheight;
int min_wallheight;

//
// math tables
//
short *pixelangle;
int32_t finetangent[FINEANGLES/4];
fixed sintable[ANGLES+ANGLES/4];
fixed *costable = sintable+(ANGLES/4);

//
// refresh variables
//
fixed   viewx,viewy;                    // the focal point
short   viewangle;
fixed   viewsin,viewcos;

void    TransformActor (objtype *ob);
void    BuildTables (void);
void    ClearScreen (void);
int     CalcRotate (objtype *ob);
void    DrawScaleds (void);
void    CalcTics (void);
void    ThreeDRefresh (void);



//
// wall optimization variables
//
int     lastside;               // true for vertical
int32_t    lastintercept;
int     lasttilehit;
int     lasttexture;

//
// ray tracing variables
//
short    focaltx,focalty,viewtx,viewty;
longword xpartialup,xpartialdown,ypartialup,ypartialdown;

short   midangle,angle;

word    tilehit;
int     pixx;

short   xtile,ytile;
short   xtilestep,ytilestep;
int32_t    xintercept,yintercept;
word    xstep,ystep;
word    xspot,yspot;
int     texdelta;

word horizwall[MAXWALLTILES],vertwall[MAXWALLTILES];


/*
============================================================================

                           3 - D  DEFINITIONS

============================================================================
*/

/*
========================
=
= TransformActor
=
= Takes paramaters:
=   gx,gy               : globalx/globaly of point
=
= globals:
=   viewx,viewy         : point of view
=   viewcos,viewsin     : sin/cos of viewangle
=   scale               : conversion from global value to screen value
=
= sets:
=   screenx,transx,transy,screenheight: projected edge location and size
=
========================
*/


//
// transform actor
//
void TransformActor (objtype *ob)
{
    fixed gx,gy,gxt,gyt,nx,ny;

//
// translate point to view centered coordinates
//
    gx = ob->x-viewx;
    gy = ob->y-viewy;

//
// calculate newx
//
    gxt = FixedMul(gx,viewcos);
    gyt = FixedMul(gy,viewsin);
    nx = gxt-gyt-ACTORSIZE;         // fudge the shape forward a bit, because
                                    // the midpoint could put parts of the shape
                                    // into an adjacent wall

//
// calculate newy
//
    gxt = FixedMul(gx,viewsin);
    gyt = FixedMul(gy,viewcos);
    ny = gyt+gxt;

//
// calculate perspective ratio
//
    ob->transx = nx;
    ob->transy = ny;

    if (nx<MINDIST)                 // too close, don't overflow the divide
    {
        ob->viewheight = 0;
        return;
    }

    ob->viewx = (word)(centerx + ny*scale/nx);

//
// calculate height (heightnumerator/(nx>>8))
//
    ob->viewheight = (word)(heightnumerator/(nx>>8));
}

//==========================================================================

/*
========================
=
= TransformTile
=
= Takes paramaters:
=   tx,ty               : tile the object is centered in
=
= globals:
=   viewx,viewy         : point of view
=   viewcos,viewsin     : sin/cos of viewangle
=   scale               : conversion from global value to screen value
=
= sets:
=   screenx,transx,transy,screenheight: projected edge location and size
=
= Returns true if the tile is withing getting distance
=
========================
*/

boolean TransformTile (int tx, int ty, short *dispx, short *dispheight)
{
    fixed gx,gy,gxt,gyt,nx,ny;

//
// translate point to view centered coordinates
//
    gx = ((int32_t)tx<<TILESHIFT)+0x8000-viewx;
    gy = ((int32_t)ty<<TILESHIFT)+0x8000-viewy;

//
// calculate newx
//
    gxt = FixedMul(gx,viewcos);
    gyt = FixedMul(gy,viewsin);
    nx = gxt-gyt-0x2000;            // 0x2000 is size of object

//
// calculate newy
//
    gxt = FixedMul(gx,viewsin);
    gyt = FixedMul(gy,viewcos);
    ny = gyt+gxt;


//
// calculate height / perspective ratio
//
    if (nx<MINDIST)                 // too close, don't overflow the divide
        *dispheight = 0;
    else
    {
        *dispx = (short)(centerx + ny*scale/nx);
        *dispheight = (short)(heightnumerator/(nx>>8));
    }

//
// see if it should be grabbed
//
    if (nx<TILEGLOBAL && ny>-TILEGLOBAL/2 && ny<TILEGLOBAL/2)
        return true;
    else
        return false;
}

//==========================================================================

/*
====================
=
= CalcHeight
=
= Calculates the height of xintercept,yintercept from viewx,viewy
=
====================
*/

int CalcHeight()
{
    fixed z = FixedMul(xintercept - viewx, viewcos)
        - FixedMul(yintercept - viewy, viewsin);
    if(z < MINDIST) z = MINDIST;
    int height = heightnumerator / (z >> 8);
    if(height < min_wallheight) min_wallheight = height;
    return height;
}

//==========================================================================

/*
===================
=
= ScalePost
=
===================
*/

byte *postsource;
int postx;
int postwidth;
static int posthint = 0;            // the pending wall post belongs to a secret wall: 0 no, 1 warmer tint, 2 cooler tint (optional hint)
static int posthintpage = 0;        // wall picture page of the pending secret wall post (for the hand made alt)

void ScalePost()
{
    int ywcount, yoffs, yw, yd, yendoffs;
    byte col;
    // secret wall hint (optional): a small patch of the wall picture gets a slightly different hue
    const int hint = posthint;
    const byte *altPage = hint ? AltWallPage (posthintpage) : NULL;      // hand made alt picture (or NULL: automatic alt)

#ifdef USE_SHADING
    byte *curshades = shadetable[GetShade(wallheight[postx])];
#endif

    ywcount = yd = wallheight[postx] >> 3;
    if(yd <= 0) yd = 100;

    yoffs = (viewheight / 2 - ywcount) * vbufPitch;
    if(yoffs < 0) yoffs = 0;
    yoffs += postx;

    yendoffs = viewheight / 2 + ywcount - 1;
    yw=TEXTURESIZE-1;

    while(yendoffs >= viewheight)
    {
        ywcount -= TEXTURESIZE/2;
        while(ywcount <= 0)
        {
            ywcount += yd;
            yw--;
        }
        yendoffs--;
    }
    if(yw < 0) return;

#ifdef USE_SHADING
    col = curshades[postsource[yw]];
#else
    col = postsource[yw];
#endif
    if (hint) col = altPage ? altPage[lasttexture + yw] : HintPixel (col, hint, lasttexture, yw);
    yendoffs = yendoffs * vbufPitch + postx;
    while(yoffs <= yendoffs)
    {
        vbuf[yendoffs] = col;
        ywcount -= TEXTURESIZE/2;
        if(ywcount <= 0)
        {
            do
            {
                ywcount += yd;
                yw--;
            }
            while(ywcount <= 0);
            if(yw < 0) break;
#ifdef USE_SHADING
            col = curshades[postsource[yw]];
#else
            col = postsource[yw];
#endif
            if (hint) col = altPage ? altPage[lasttexture + yw] : HintPixel (col, hint, lasttexture, yw);
        }
        yendoffs -= vbufPitch;
    }
}

void GlobalScalePost(byte *vidbuf, unsigned pitch)
{
    vbuf = vidbuf;
    vbufPitch = pitch;
    ScalePost();
}

/*
====================
=
= HitVertWall
=
= tilehit bit 7 is 0, because it's not a door tile
= if bit 6 is 1 and the adjacent tile is a door tile, use door side pic
=
====================
*/

void HitVertWall (void)
{
    int wallpic;
    int texture;

    texture = ((yintercept+texdelta)>>TEXTUREFROMFIXEDSHIFT)&TEXTUREMASK;
    if (xtilestep == -1)
    {
        texture = TEXTUREMASK-texture;
        xintercept += TILEGLOBAL;
    }

    const int hintNow = SecretWallAt (xtile, ytile);       // secret wall hint (optional)

    if(lastside==1 && lastintercept==xtile && lasttilehit==tilehit && !(lasttilehit & BIT_WALL) && hintNow == posthint)
    {
        if((pixx&3) && texture == lasttexture)
        {
            ScalePost();
            postx = pixx;
            wallheight[pixx] = wallheight[pixx-1];
            return;
        }
        ScalePost();
        wallheight[pixx] = CalcHeight();
        postsource+=texture-lasttexture;
        postwidth=1;
        postx=pixx;
        lasttexture=texture;
        return;
    }

    if(lastside!=-1) ScalePost();

    lastside=1;
    lastintercept=xtile;
    lasttilehit=tilehit;
    lasttexture=texture;
    posthint=hintNow;
    wallheight[pixx] = CalcHeight();
    postx = pixx;
    postwidth = 1;

    if (tilehit & BIT_WALL)
    {                                                               // check for adjacent doors
        ytile = (short)(yintercept>>TILESHIFT);
        if ( tilemap[xtile-xtilestep][ytile]&BIT_DOOR )
            wallpic = DOORWALL+3;
        else
            wallpic = vertwall[tilehit & ~BIT_WALL];
    }
    else
        wallpic = vertwall[tilehit];

    posthintpage = wallpic;
    postsource = PM_GetTexture(wallpic) + texture;
}


/*
====================
=
= HitHorizWall
=
= tilehit bit 7 is 0, because it's not a door tile
= if bit 6 is 1 and the adjacent tile is a door tile, use door side pic
=
====================
*/

void HitHorizWall (void)
{
    int wallpic;
    int texture;

    texture = ((xintercept+texdelta)>>TEXTUREFROMFIXEDSHIFT)&TEXTUREMASK;
    if (ytilestep == -1)
        yintercept += TILEGLOBAL;
    else
        texture = TEXTUREMASK-texture;

    const int hintNow = SecretWallAt (xtile, ytile);       // secret wall hint (optional)

    if(lastside==0 && lastintercept==ytile && lasttilehit==tilehit && !(lasttilehit & BIT_WALL) && hintNow == posthint)
    {
        if((pixx&3) && texture == lasttexture)
        {
            ScalePost();
            postx=pixx;
            wallheight[pixx] = wallheight[pixx-1];
            return;
        }
        ScalePost();
        wallheight[pixx] = CalcHeight();
        postsource+=texture-lasttexture;
        postwidth=1;
        postx=pixx;
        lasttexture=texture;
        return;
    }

    if(lastside!=-1) ScalePost();

    lastside=0;
    lastintercept=ytile;
    lasttilehit=tilehit;
    lasttexture=texture;
    posthint=hintNow;
    wallheight[pixx] = CalcHeight();
    postx = pixx;
    postwidth = 1;

    if (tilehit & BIT_WALL)
    {                                                               // check for adjacent doors
        xtile = (short)(xintercept>>TILESHIFT);
        if ( tilemap[xtile][ytile-ytilestep]&BIT_DOOR)
            wallpic = DOORWALL+2;
        else
            wallpic = horizwall[tilehit & ~BIT_WALL];
    }
    else
        wallpic = horizwall[tilehit];

    posthintpage = wallpic;
    postsource = PM_GetTexture(wallpic) + texture;
}

//==========================================================================

/*
====================
=
= HitHorizDoor
=
====================
*/

void HitHorizDoor (void)
{
    int doorpage;
    int doornum;
    int texture;

    doornum = tilehit&LAST_DOORNUM;
    texture = ((xintercept-doorposition[doornum])>>TEXTUREFROMFIXEDSHIFT)&TEXTUREMASK;

    if(lasttilehit==tilehit)
    {
        if((pixx&3) && texture == lasttexture)
        {
            ScalePost();
            postx=pixx;
            wallheight[pixx] = wallheight[pixx-1];
            return;
        }
        ScalePost();
        wallheight[pixx] = CalcHeight();
        postsource+=texture-lasttexture;
        postwidth=1;
        postx=pixx;
        lasttexture=texture;
        return;
    }

    if(lastside!=-1) ScalePost();

    lastside=2;
    lasttilehit=tilehit;
    lasttexture=texture;
    posthint=0;
    wallheight[pixx] = CalcHeight();
    postx = pixx;
    postwidth = 1;

    switch(doorobjlist[doornum].lock)
    {
        case dr_normal:
            doorpage = DOORWALL;
            break;
        case dr_lock1:
        case dr_lock2:
        case dr_lock3:
        case dr_lock4:
            doorpage = DOORWALL+6;
            break;
        case dr_elevator:
            doorpage = DOORWALL+4;
            break;
    }

    postsource = PM_GetTexture(doorpage) + texture;
}

//==========================================================================

/*
====================
=
= HitVertDoor
=
====================
*/

void HitVertDoor (void)
{
    int doorpage;
    int doornum;
    int texture;

    doornum = tilehit&LAST_DOORNUM;
    texture = ((yintercept-doorposition[doornum])>>TEXTUREFROMFIXEDSHIFT)&TEXTUREMASK;

    if(lasttilehit==tilehit)
    {
        if((pixx&3) && texture == lasttexture)
        {
            ScalePost();
            postx=pixx;
            wallheight[pixx] = wallheight[pixx-1];
            return;
        }
        ScalePost();
        wallheight[pixx] = CalcHeight();
        postsource+=texture-lasttexture;
        postwidth=1;
        postx=pixx;
        lasttexture=texture;
        return;
    }

    if(lastside!=-1) ScalePost();

    lastside=2;
    lasttilehit=tilehit;
    lasttexture=texture;
    posthint=0;
    wallheight[pixx] = CalcHeight();
    postx = pixx;
    postwidth = 1;

    switch(doorobjlist[doornum].lock)
    {
        case dr_normal:
            doorpage = DOORWALL+1;
            break;
        case dr_lock1:
        case dr_lock2:
        case dr_lock3:
        case dr_lock4:
            doorpage = DOORWALL+7;
            break;
        case dr_elevator:
            doorpage = DOORWALL+5;
            break;
    }

    postsource = PM_GetTexture(doorpage) + texture;
}

//==========================================================================

#define HitHorizBorder HitHorizWall
#define HitVertBorder HitVertWall

//==========================================================================

byte vgaCeiling[]=
{
#ifndef SPEAR
 0x1d,0x1d,0x1d,0x1d,0x1d,0x1d,0x1d,0x1d,0x1d,0xbf,
 0x4e,0x4e,0x4e,0x1d,0x8d,0x4e,0x1d,0x2d,0x1d,0x8d,
 0x1d,0x1d,0x1d,0x1d,0x1d,0x2d,0xdd,0x1d,0x1d,0x98,

 0x1d,0x9d,0x2d,0xdd,0xdd,0x9d,0x2d,0x4d,0x1d,0xdd,
 0x7d,0x1d,0x2d,0x2d,0xdd,0xd7,0x1d,0x1d,0x1d,0x2d,
 0x1d,0x1d,0x1d,0x1d,0xdd,0xdd,0x7d,0xdd,0xdd,0xdd
#else
 0x6f,0x4f,0x1d,0xde,0xdf,0x2e,0x7f,0x9e,0xae,0x7f,
 0x1d,0xde,0xdf,0xde,0xdf,0xde,0xe1,0xdc,0x2e,0x1d,0xdc
#endif
};

/*
=====================
=
= VGAClearScreen
=
=====================
*/

void VGAClearScreen (void)
{
    byte ceiling=vgaCeiling[gamestate.episode*10+mapon];

    int y;
    byte *ptr = vbuf;
#ifdef USE_SHADING
    for(y = 0; y < viewheight / 2; y++, ptr += vbufPitch)
        memset(ptr, shadetable[GetShade((viewheight / 2 - y) << 3)][ceiling], viewwidth);
    for(; y < viewheight; y++, ptr += vbufPitch)
        memset(ptr, shadetable[GetShade((y - viewheight / 2) << 3)][0x19], viewwidth);
#else
    for(y = 0; y < viewheight / 2; y++, ptr += vbufPitch)
        memset(ptr, ceiling, viewwidth);
    for(; y < viewheight; y++, ptr += vbufPitch)
        memset(ptr, 0x19, viewwidth);
#endif
}

//==========================================================================

/*
=====================
=
= CalcRotate
=
=====================
*/

int CalcRotate (objtype *ob)
{
    int angle, viewangle;

    // this isn't exactly correct, as it should vary by a trig value,
    // but it is close enough with only eight rotations

#ifdef FIXCALCROTATE
    viewangle = (int)( player->angle + (centerx - ob->viewx) / (8 * viewwidth / 320.0) );
#else
    viewangle = player->angle + (centerx - ob->viewx)/8;
#endif


    if (ob->obclass == rocketobj || ob->obclass == hrocketobj)
        angle = (viewangle-180) - ob->angle;
    else
        angle = (viewangle-180) - dirangle[ob->dir];

    angle+=ANGLES/16;
    while (angle>=ANGLES)
        angle-=ANGLES;
    while (angle<0)
        angle+=ANGLES;

    if (ob->state->rotate == 2)             // 2 rotation pain frame
        return 0;               // pain with shooting frame bugfix

    return angle/(ANGLES/8);
}

void ScaleShape (int xcenter, int shapenum, unsigned height, uint32_t flags)
{
    t_compshape *shape;
    unsigned scale,pixheight;
    unsigned starty,endy;
    word *cmdptr;
    byte *cline;
    byte *line;
    byte *vmem;
    int actx,i,upperedge;
    short newstart;
    int scrstarty,screndy,lpix,rpix,pixcnt,ycnt;
    unsigned j;
    byte col;

#ifdef USE_SHADING
    byte *curshades;
    if(flags & FL_FULLBRIGHT)
        curshades = shadetable[0];
    else
        curshades = shadetable[GetShade(height)];
#endif

    shape = (t_compshape *) PM_GetSprite(shapenum);

    scale=height>>3;                 // low three bits are fractional
    if(!scale) return;   // too close or far away

    pixheight=scale*SPRITESCALEFACTOR;
    actx=xcenter-scale;
    upperedge=viewheight/2-scale;

    cmdptr=(word *) shape->dataofs;

    for(i=shape->leftpix,pixcnt=i*pixheight,rpix=(pixcnt>>6)+actx;i<=shape->rightpix;i++,cmdptr++)
    {
        lpix=rpix;
        if(lpix>=viewwidth) break;
        pixcnt+=pixheight;
        rpix=(pixcnt>>6)+actx;
        if(lpix!=rpix && rpix>0)
        {
            if(lpix<0) lpix=0;
            if(rpix>viewwidth) rpix=viewwidth,i=shape->rightpix+1;
            cline=(byte *)shape + *cmdptr;
            while(lpix<rpix)
            {
                if(wallheight[lpix]<=(int)height)
                {
                    line=cline;
                    while((endy = READWORD(line)) != 0)
                    {
                        endy >>= 1;
                        newstart = READWORD(line);
                        starty = READWORD(line) >> 1;
                        j=starty;
                        ycnt=j*pixheight;
                        screndy=(ycnt>>6)+upperedge;
                        if(screndy<0) vmem=vbuf+lpix;
                        else vmem=vbuf+screndy*vbufPitch+lpix;
                        for(;j<endy;j++)
                        {
                            scrstarty=screndy;
                            ycnt+=pixheight;
                            screndy=(ycnt>>6)+upperedge;
                            if(scrstarty!=screndy && screndy>0)
                            {
#ifdef USE_SHADING
                                col=curshades[((byte *)shape)[newstart+j]];
#else
                                col=((byte *)shape)[newstart+j];
#endif
                                if(scrstarty<0) scrstarty=0;
                                if(screndy>viewheight) screndy=viewheight,j=endy;

                                while(scrstarty<screndy)
                                {
                                    *vmem=col;
                                    vmem+=vbufPitch;
                                    scrstarty++;
                                }
                            }
                        }
                    }
                }
                lpix++;
            }
        }
    }
}

void SimpleScaleShape (int xcenter, int shapenum, unsigned height)
{
    t_compshape   *shape;
    unsigned scale,pixheight;
    unsigned starty,endy;
    word *cmdptr;
    byte *cline;
    byte *line;
    int actx,i,upperedge;
    short newstart;
    int scrstarty,screndy,lpix,rpix,pixcnt,ycnt;
    unsigned j;
    byte col;
    byte *vmem;

    shape = (t_compshape *) PM_GetSprite(shapenum);

    scale=height>>1;
    pixheight=scale*SPRITESCALEFACTOR;
    actx=xcenter-scale;
    upperedge=viewheight/2-scale;

    cmdptr=shape->dataofs;

    for(i=shape->leftpix,pixcnt=i*pixheight,rpix=(pixcnt>>6)+actx;i<=shape->rightpix;i++,cmdptr++)
    {
        lpix=rpix;
        if(lpix>=viewwidth) break;
        pixcnt+=pixheight;
        rpix=(pixcnt>>6)+actx;
        if(lpix!=rpix && rpix>0)
        {
            if(lpix<0) lpix=0;
            if(rpix>viewwidth) rpix=viewwidth,i=shape->rightpix+1;
            cline = (byte *)shape + *cmdptr;
            while(lpix<rpix)
            {
                line=cline;
                while((endy = READWORD(line)) != 0)
                {
                    endy >>= 1;
                    newstart = READWORD(line);
                    starty = READWORD(line) >> 1;
                    j=starty;
                    ycnt=j*pixheight;
                    screndy=(ycnt>>6)+upperedge;
                    if(screndy<0) vmem=vbuf+lpix;
                    else vmem=vbuf+screndy*vbufPitch+lpix;
                    for(;j<endy;j++)
                    {
                        scrstarty=screndy;
                        ycnt+=pixheight;
                        screndy=(ycnt>>6)+upperedge;
                        if(scrstarty!=screndy && screndy>0)
                        {
                            col=((byte *)shape)[newstart+j];
                            if(scrstarty<0) scrstarty=0;
                            if(screndy>viewheight) screndy=viewheight,j=endy;

                            while(scrstarty<screndy)
                            {
                                *vmem=col;
                                vmem+=vbufPitch;
                                scrstarty++;
                            }
                        }
                    }
                }
                lpix++;
            }
        }
    }
}

/*
=====================
=
= DrawScaleds
=
= Draws all objects that are visable
=
=====================
*/

#define MAXVISABLE 250

typedef struct
{
    short      viewx,
               viewheight,
               shapenum;
    short      flags;          // this must be changed to uint32_t, when you
                               // you need more than 16-flags for drawing
#ifdef USE_DIR3DSPR
    statobj_t *transsprite;
#endif
} visobj_t;

visobj_t vislist[MAXVISABLE];
visobj_t *visptr,*visstep,*farthest;

// ---- Stereo 3D: Layered (experimental). Only what is near gets depth; everything further away stays flat and is
// the same in both eyes, so it is only worked out once. The view is drawn once; before the enemies and items go
// in, the walls are copied into a left and a right picture with the near columns moved sideways. Walls move in
// half-pixel steps (a half step is a blend of the two whole steps), so they glide from level to level. Sprites
// move in whole pixels. Towards the left and right edges the depth eases to flat, so no column is repeated.
int stereo3d = 0;                           // More Options > Stereo 3D: 0 simple, 1 layered, 2 full
static bool depthOn = false;                // this frame has two different pictures
static SDL_Surface *depthEye = NULL, *depthLow = NULL;     // the right eye (full size, and half size on Old 3DS)
static byte *depthVbuf = NULL;
static unsigned depthPitch = 0;
static int *depthWallL = NULL, *depthWallR = NULL;
static int depthMax = 0;        // how far the nearest things stand out, per eye, in HALF pixels
#define DEPTH_EDGE  16          // the depth eases to nothing over this many columns at both sides

static inline int DepthShift (int height)       // in half pixels
{
    const int nearH = viewheight * 4;       // a wall that fills the view
    if (stereo3d == 2)                      // Full: depth keeps going into the distance
        return (depthMax * (height < nearH ? height : nearH) + nearH / 2) / nearH;
    const int full = nearH / 2, none = nearH / 8;
    if (height >= full)
        return depthMax;
    if (height <= none)
        return 0;
    return (depthMax * (height - none) + (full - none) / 2) / (full - none);
}

// the palette colour half way between two others (worked out the first time each pair is needed)
static byte MixColour (byte a, byte b)
{
    static short mix[256][256];             // colour + 1, 0 = not worked out yet
    if (a == b)
        return a;
    if (!mix[a][b])
    {
        const int r = (gamepal[a].r + gamepal[b].r) / 2, g = (gamepal[a].g + gamepal[b].g) / 2,
                  bl = (gamepal[a].b + gamepal[b].b) / 2;
        int best = 0, bestD = 1 << 30;
        for (int i = 0; i < 256; i++)
        {
            const int dr = r - gamepal[i].r, dg = g - gamepal[i].g, db = bl - gamepal[i].b;
            const int d = dr * dr + dg * dg + db * db;
            if (d < bestD) { bestD = d; best = i; }
        }
        mix[a][b] = mix[b][a] = (short) (best + 1);
    }
    return (byte) (mix[a][b] - 1);
}

// one eye's row: whole strips that move by the same amount are copied in one go; half steps are blended
struct DepthSpan { short to, from, len, from2; };      // from2 >= 0: blend column, one wide

static int DepthSpans (DepthSpan *spans, int *walls, int sign)
{
    int n = 0;
    for (int x = 0; x < viewwidth; x++)
    {
        int shift = DepthShift (wallheight[x]);
        const int edge = x < viewwidth - 1 - x ? x : viewwidth - 1 - x;
        if (edge < DEPTH_EDGE && shift > depthMax * edge / DEPTH_EDGE)
            shift = depthMax * edge / DEPTH_EDGE;
        int from = x - sign * (shift >> 1), from2 = -1;
        if (shift & 1)
            from2 = from - sign;
        if (from < 0) from = 0;
        if (from >= viewwidth) from = viewwidth - 1;
        if (from2 >= viewwidth) from2 = viewwidth - 1;
        if (shift & 1 && from2 < 0) from2 = 0;
        walls[x] = wallheight[from];
        if (from2 < 0 && n && spans[n - 1].from2 < 0 && from == spans[n - 1].from + spans[n - 1].len)
            spans[n - 1].len++;
        else
        {
            spans[n].to = (short) x;
            spans[n].from = (short) from;
            spans[n].from2 = (short) from2;
            spans[n].len = 1;
            n++;
        }
    }
    return n;
}

static void DepthEyeRow (byte *to, const byte *row, const DepthSpan *spans, int n)
{
    for (int i = 0; i < n; i++)
    {
        const DepthSpan &p = spans[i];
        if (p.from2 >= 0)
            to[p.to] = MixColour (row[p.from], row[p.from2]);
        else
            memcpy (to + p.to, row + p.from, p.len);
    }
}

static void DepthWalls (void)
{
    static byte row[1024];
    static DepthSpan spanL[1024], spanR[1024];
    const int nl = DepthSpans (spanL, depthWallL, 1);
    const int nr = DepthSpans (spanR, depthWallR, -1);
    for (int y = 0; y < viewheight; y++)
    {
        byte *left = vbuf + y * vbufPitch;
        memcpy (row, left, viewwidth);
        DepthEyeRow (left, row, spanL, nl);
        DepthEyeRow (depthVbuf + y * depthPitch, row, spanR, nr);
    }
}

static void DepthSprite (int viewx, int shapenum, int height, uint32_t flags)
{
    const int s = (DepthShift (height) + 1) / 2;       // whole pixels
    int *walls = wallheight;
    byte *left = vbuf;
    const unsigned leftPitch = vbufPitch;
    wallheight = depthWallL;                // each eye hides sprites behind its own walls
    ScaleShape (viewx + s, shapenum, height, flags);
    wallheight = depthWallR;
    vbuf = depthVbuf;
    vbufPitch = depthPitch;
    ScaleShape (viewx - s, shapenum, height, flags);
    wallheight = walls;
    vbuf = left;
    vbufPitch = leftPitch;
}

void DrawScaleds (void)
{
    int      i,least,numvisable,height;
    byte     *visspot;
    tiletype *tilespot;
    unsigned spotloc;

    statobj_t *statptr;
    objtype   *obj;

    visptr = &vislist[0];

//
// place static objects
//
    for (statptr = &statobjlist[0] ; statptr !=laststatobj ; statptr++)
    {
        if ((visptr->shapenum = statptr->shapenum) == -1)
            continue;                                               // object has been deleted

        if (!*statptr->visspot)
            continue;                                               // not visable

        if (TransformTile (statptr->tilex,statptr->tiley,
            &visptr->viewx,&visptr->viewheight) && statptr->flags & FL_BONUS)
        {
            GetBonus (statptr);
            if(statptr->shapenum == -1)
                continue;                                           // object has been taken
        }

        if (!visptr->viewheight)
            continue;                                               // to close to the object

#ifdef USE_DIR3DSPR
        if(statptr->flags & FL_DIR_MASK)
            visptr->transsprite=statptr;
        else
            visptr->transsprite=NULL;
#endif

        if (visptr < &vislist[MAXVISABLE-1])    // don't let it overflow
        {
            visptr->flags = (short) statptr->flags;
            visptr++;
        }
    }

//
// place active objects
//
    for (obj = player->next;obj;obj=obj->next)
    {
        if ((visptr->shapenum = obj->state->shapenum)==0)
            continue;                                               // no shape

        spotloc = (obj->tilex<<mapshift)+obj->tiley;   // optimize: keep in struct?
        visspot = &spotvis[0][0]+spotloc;
        tilespot = &tilemap[0][0]+spotloc;

        //
        // could be in any of the nine surrounding tiles
        //
        if (*visspot
            || ( *(visspot-1) && !*(tilespot-1) )
            || ( *(visspot+1) && !*(tilespot+1) )
            || ( *(visspot-(MAPSIZE+1)) && !*(tilespot-(MAPSIZE+1)) )
            || ( *(visspot-(MAPSIZE)) && !*(tilespot-(MAPSIZE)) )
            || ( *(visspot-(MAPSIZE-1)) && !*(tilespot-(MAPSIZE-1)) )
            || ( *(visspot+(MAPSIZE+1)) && !*(tilespot+(MAPSIZE+1)) )
            || ( *(visspot+(MAPSIZE)) && !*(tilespot+(MAPSIZE)) )
            || ( *(visspot+(MAPSIZE-1)) && !*(tilespot+(MAPSIZE-1)) ) )
        {
            obj->active = ac_yes;
            TransformActor (obj);
            if (!obj->viewheight)
                continue;                                               // too close or far away

            visptr->viewx = obj->viewx;
            visptr->viewheight = obj->viewheight;
            if (visptr->shapenum == -1)
                visptr->shapenum = obj->temp1;  // special shape

            if (obj->state->rotate)
                visptr->shapenum += CalcRotate (obj);

            if (visptr < &vislist[MAXVISABLE-1])    // don't let it overflow
            {
                visptr->flags = (short) obj->flags;
#ifdef USE_DIR3DSPR
                visptr->transsprite = NULL;
#endif
                visptr++;
            }
            obj->flags |= FL_VISABLE;
        }
        else
            obj->flags &= ~FL_VISABLE;
    }

//
// draw from back to front
//
    numvisable = (int) (visptr-&vislist[0]);

    if (!numvisable)
        return;                                                                 // no visable objects

    for (i = 0; i<numvisable; i++)
    {
        least = 32000;
        for (visstep=&vislist[0] ; visstep<visptr ; visstep++)
        {
            height = visstep->viewheight;
            if (height < least)
            {
                least = height;
                farthest = visstep;
            }
        }
        //
        // draw farthest
        //
#ifdef USE_DIR3DSPR
        if(farthest->transsprite)
            Scale3DShape(vbuf, vbufPitch, farthest->transsprite);
        else
#endif
        {
            if (depthOn)
                DepthSprite (farthest->viewx, farthest->shapenum, farthest->viewheight, farthest->flags);
            else
                ScaleShape(farthest->viewx, farthest->shapenum, farthest->viewheight, farthest->flags);
        }

        farthest->viewheight = 32000;
    }
}

//==========================================================================

/*
==============
=
= DrawPlayerWeapon
=
= Draw the player's hands
=
==============
*/

int weaponscale[NUMWEAPONS] = {SPR_KNIFEREADY, SPR_PISTOLREADY,
    SPR_MACHINEGUNREADY, SPR_CHAINREADY};

void DrawPlayerWeapon (void)
{
    int shapenum;

#ifndef SPEAR
    if (gamestate.victoryflag)
    {
#ifndef APOGEE_1_0
        if (player->state == &s_deathcam && (GetTimeCount()&32) )
            SimpleScaleShape(viewwidth/2,SPR_DEATHCAM,viewheight+1);
#endif
        return;
    }
#endif

    if (gamestate.weapon != -1)
    {
        shapenum = weaponscale[gamestate.weapon]+gamestate.weaponframe;
        SimpleScaleShape(viewwidth/2,shapenum,viewheight+1);
    }

    if (demorecord || demoplayback)
        SimpleScaleShape(viewwidth/2,SPR_DEMO,viewheight+1);
}


//==========================================================================


/*
=====================
=
= CalcTics
=
=====================
*/

void CalcTics (void)
{
//
// calculate tics since last refresh for adaptive timing
//
    if (lasttimecount > (int32_t) GetTimeCount())
        lasttimecount = GetTimeCount();    // if the game was paused a LONG time

    uint32_t curtime = SDL_GetTicks();
    tics = (curtime * 7) / 100 - lasttimecount;
    if(!tics)
    {
        // wait until end of current tic
        SDL_Delay(((lasttimecount + 1) * 100) / 7 - curtime);
        tics = 1;
    }

    lasttimecount += tics;

    if (tics>MAXTICS)
        tics = MAXTICS;
}


//==========================================================================

bool RefreshCorner (bool flip)
{
    if (tilemap[xtile][ytile] && (xtile-xtilestep) == (xintercept>>TILESHIFT) && (ytile-ytilestep) == (yintercept>>TILESHIFT))
    {
        if (lastside == flip) return true;
        if (lasttilehit&(MAXWALLTILES<<1)) lastside=3;
        tilehit = lasttilehit;
    }
    return false;
}

void AsmRefresh()
{
    int32_t xstep,ystep;
    longword xpartial,ypartial;
    boolean playerInPushwallBackTile = tilemap[focaltx][focalty] == BIT_WALL;

    for(pixx=0;pixx<viewwidth;pixx++)
    {
        short angl=midangle+pixelangle[pixx];
        if(angl<0) angl+=FINEANGLES;
        if(angl>=3600) angl-=FINEANGLES;
        if(angl<900)
        {
            xtilestep=1;
            ytilestep=-1;
            xstep=finetangent[900-1-angl];
            ystep=-finetangent[angl];
            xpartial=xpartialup;
            ypartial=ypartialdown;
        }
        else if(angl<1800)
        {
            xtilestep=-1;
            ytilestep=-1;
            xstep=-finetangent[angl-900];
            ystep=-finetangent[1800-1-angl];
            xpartial=xpartialdown;
            ypartial=ypartialdown;
        }
        else if(angl<2700)
        {
            xtilestep=-1;
            ytilestep=1;
            xstep=-finetangent[2700-1-angl];
            ystep=finetangent[angl-1800];
            xpartial=xpartialdown;
            ypartial=ypartialup;
        }
        else if(angl<3600)
        {
            xtilestep=1;
            ytilestep=1;
            xstep=finetangent[angl-2700];
            ystep=finetangent[3600-1-angl];
            xpartial=xpartialup;
            ypartial=ypartialup;
        }
        yintercept=FixedMul(ystep,xpartial)+viewy;
        xtile=focaltx+xtilestep;
        xspot=(word)((xtile<<mapshift)+((uint32_t)yintercept>>16));
        xintercept=FixedMul(xstep,ypartial)+viewx;
        ytile=focalty+ytilestep;
        yspot=(word)((((uint32_t)xintercept>>16)<<mapshift)+ytile);
        texdelta=0;

        // Special treatment when player is in back tile of pushwall
        if(playerInPushwallBackTile)
        {
            if(    pwalldir == di_east && xtilestep ==  1
                || pwalldir == di_west && xtilestep == -1)
            {
                int32_t yintbuf = yintercept - ((ystep * (64 - pwallpos)) >> 6);
                if((yintbuf >> 16) == focalty)   // ray hits pushwall back?
                {
                    if(pwalldir == di_east)
                        xintercept = (focaltx << TILESHIFT) + (pwallpos << 10);
                    else
                        xintercept = (focaltx << TILESHIFT) - TILEGLOBAL + ((64 - pwallpos) << 10);
                    yintercept = yintbuf;
                    ytile = (short) (yintercept >> TILESHIFT);
                    tilehit = pwalltile;
                    HitVertWall();
                    continue;
                }
            }
            else if(pwalldir == di_south && ytilestep ==  1
                ||  pwalldir == di_north && ytilestep == -1)
            {
                int32_t xintbuf = xintercept - ((xstep * (64 - pwallpos)) >> 6);
                if((xintbuf >> 16) == focaltx)   // ray hits pushwall back?
                {
                    xintercept = xintbuf;
                    if(pwalldir == di_south)
                        yintercept = (focalty << TILESHIFT) + (pwallpos << 10);
                    else
                        yintercept = (focalty << TILESHIFT) - TILEGLOBAL + ((64 - pwallpos) << 10);
                    xtile = (short) (xintercept >> TILESHIFT);
                    tilehit = pwalltile;
                    HitHorizWall();
                    continue;
                }
            }
        }

        do
        {
            if(ytilestep==-1 && (yintercept>>16)<=ytile) goto horizentry;
            if(ytilestep==1 && (yintercept>>16)>=ytile) goto horizentry;
vertentry:
            if((uint32_t)yintercept>mapheight*65536-1 || (word)xtile>=mapwidth)
            {
                if(xtile<0) xintercept=0, xtile=0;
                else if(xtile>=mapwidth) xintercept=mapwidth<<TILESHIFT, xtile=mapwidth-1;
                else xtile=(short) (xintercept >> TILESHIFT);
                if(yintercept<0) yintercept=0, ytile=0;
                else if(yintercept>=(mapheight<<TILESHIFT)) yintercept=mapheight<<TILESHIFT, ytile=mapheight-1;
                yspot=0xffff;
                tilehit=0;
                HitHorizBorder();
                break;
            }
            if(xspot>=maparea) break;
            tilehit=((tiletype *)tilemap)[xspot];
            if (RefreshCorner(false)) goto horizentry;
            if(tilehit)
            {
                if(tilehit&BIT_DOOR)
                {
                    int32_t yintbuf=yintercept+(ystep>>1);
                    if((yintbuf>>16)!=(yintercept>>16) && lastside!=3)
                        goto passvert;
                    if((word)yintbuf<doorposition[tilehit&LAST_DOORNUM])
                        goto passvert;
                    yintercept=yintbuf;
                    xintercept=(xtile<<TILESHIFT)|0x8000;
                    ytile = (short) (yintercept >> TILESHIFT);
                    HitVertDoor();
                }
                else
                {
                    if(tilehit==BIT_WALL)
                    {
                        if(pwalldir==di_west || pwalldir==di_east)
                        {
	                        int32_t yintbuf;
                            int pwallposnorm;
                            int pwallposinv;
                            if(pwalldir==di_west)
                            {
                                pwallposnorm = 64-pwallpos;
                                pwallposinv = pwallpos;
                            }
                            else
                            {
                                pwallposnorm = pwallpos;
                                pwallposinv = 64-pwallpos;
                            }
                            if(pwalldir == di_east && xtile==pwallx && ((uint32_t)yintercept>>16)==pwally
                                || pwalldir == di_west && !(xtile==pwallx && ((uint32_t)yintercept>>16)==pwally))
                            {
                                yintbuf=yintercept+((ystep*pwallposnorm)>>6);
                                if((yintbuf>>16)!=(yintercept>>16))
                                    goto passvert;

                                xintercept=(xtile<<TILESHIFT)+TILEGLOBAL-(pwallposinv<<10);
                                yintercept=yintbuf;
                                ytile = (short) (yintercept >> TILESHIFT);
                                tilehit=pwalltile;
                                HitVertWall();
                            }
                            else
                            {
                                yintbuf=yintercept+((ystep*pwallposinv)>>6);
                                if((yintbuf>>16)!=(yintercept>>16))
                                    goto passvert;

                                xintercept=(xtile<<TILESHIFT)-(pwallposinv<<10);
                                yintercept=yintbuf;
                                ytile = (short) (yintercept >> TILESHIFT);
                                tilehit=pwalltile;
                                HitVertWall();
                            }
                        }
                        else
                        {
                            int pwallposi = pwallpos;
                            if(pwalldir==di_north) pwallposi = 64-pwallpos;
                            if(pwalldir==di_south && (word)yintercept<(pwallposi<<10)
                                || pwalldir==di_north && (word)yintercept>(pwallposi<<10))
                            {
                                if(((uint32_t)yintercept>>16)==pwally && xtile==pwallx)
                                {
                                    if(pwalldir==di_south && (int32_t)((word)yintercept)+ystep<(pwallposi<<10)
                                            || pwalldir==di_north && (int32_t)((word)yintercept)+ystep>(pwallposi<<10))
                                        goto passvert;

                                    if(pwalldir==di_south)
                                        yintercept=(yintercept&0xffff0000)+(pwallposi<<10);
                                    else
                                        yintercept=(yintercept&0xffff0000)-TILEGLOBAL+(pwallposi<<10);
                                    xintercept=xintercept-((xstep*(64-pwallpos))>>6);
                                    xtile = (short) (xintercept >> TILESHIFT);
                                    tilehit=pwalltile;
                                    HitHorizWall();
                                }
                                else
                                {
                                    texdelta = -(pwallposi<<10);
                                    xintercept=xtile<<TILESHIFT;
                                    ytile = (short) (yintercept >> TILESHIFT);
                                    tilehit=pwalltile;
                                    HitVertWall();
                                }
                            }
                            else
                            {
                                if(((uint32_t)yintercept>>16)==pwally && xtile==pwallx)
                                {
                                    texdelta = -(pwallposi<<10);
                                    xintercept=xtile<<TILESHIFT;
                                    ytile = (short) (yintercept >> TILESHIFT);
                                    tilehit=pwalltile;
                                    HitVertWall();
                                }
                                else
                                {
                                    if(pwalldir==di_south && (int32_t)((word)yintercept)+ystep>(pwallposi<<10)
                                            || pwalldir==di_north && (int32_t)((word)yintercept)+ystep<(pwallposi<<10))
                                        goto passvert;

                                    if(pwalldir==di_south)
                                        yintercept=(yintercept&0xffff0000)-((64-pwallpos)<<10);
                                    else
                                        yintercept=(yintercept&0xffff0000)+((64-pwallpos)<<10);
                                    xintercept=xintercept-((xstep*pwallpos)>>6);
                                    xtile = (short) (xintercept >> TILESHIFT);
                                    tilehit=pwalltile;
                                    HitHorizWall();
                                }
                            }
                        }
                    }
                    else
                    {
                        xintercept=xtile<<TILESHIFT;
                        ytile = (short) (yintercept >> TILESHIFT);
                        HitVertWall();
                    }
                }
                break;
            }
passvert:
            *((byte *)spotvis+xspot)=1;
            xtile+=xtilestep;
            yintercept+=ystep;
            xspot=(word)((xtile<<mapshift)+((uint32_t)yintercept>>16));
        }
        while(1);
        continue;

        do
        {
            if(xtilestep==-1 && (xintercept>>16)<=xtile) goto vertentry;
            if(xtilestep==1 && (xintercept>>16)>=xtile) goto vertentry;
horizentry:
            if((uint32_t)xintercept>mapwidth*65536-1 || (word)ytile>=mapheight)
            {
                if(ytile<0) yintercept=0, ytile=0;
                else if(ytile>=mapheight) yintercept=mapheight<<TILESHIFT, ytile=mapheight-1;
                else ytile=(short) (yintercept >> TILESHIFT);
                if(xintercept<0) xintercept=0, xtile=0;
                else if(xintercept>=(mapwidth<<TILESHIFT)) xintercept=mapwidth<<TILESHIFT, xtile=mapwidth-1;
                xspot=0xffff;
                tilehit=0;
                HitVertBorder();
                break;
            }
            if(yspot>=maparea) break;
            tilehit=((tiletype *)tilemap)[yspot];
            if (RefreshCorner(true)) goto vertentry;
            if(tilehit)
            {
                if(tilehit&BIT_DOOR)
                {
                    int32_t xintbuf=xintercept+(xstep>>1);
                    if((xintbuf>>16)!=(xintercept>>16) && lastside!=3)
                        goto passhoriz;
                    if((word)xintbuf<doorposition[tilehit&LAST_DOORNUM])
                        goto passhoriz;
                    xintercept=xintbuf;
                    yintercept=(ytile<<TILESHIFT)+0x8000;
                    xtile = (short) (xintercept >> TILESHIFT);
                    HitHorizDoor();
                }
                else
                {
                    if(tilehit==BIT_WALL)
                    {
                        if(pwalldir==di_north || pwalldir==di_south)
                        {
                            int32_t xintbuf;
                            int pwallposnorm;
                            int pwallposinv;
                            if(pwalldir==di_north)
                            {
                                pwallposnorm = 64-pwallpos;
                                pwallposinv = pwallpos;
                            }
                            else
                            {
                                pwallposnorm = pwallpos;
                                pwallposinv = 64-pwallpos;
                            }
                            if(pwalldir == di_south && ytile==pwally && ((uint32_t)xintercept>>16)==pwallx
                                || pwalldir == di_north && !(ytile==pwally && ((uint32_t)xintercept>>16)==pwallx))
                            {
                                xintbuf=xintercept+((xstep*pwallposnorm)>>6);
                                if((xintbuf>>16)!=(xintercept>>16))
                                    goto passhoriz;

                                yintercept=(ytile<<TILESHIFT)+TILEGLOBAL-(pwallposinv<<10);
                                xintercept=xintbuf;
                                xtile = (short) (xintercept >> TILESHIFT);
                                tilehit=pwalltile;
                                HitHorizWall();
                            }
                            else
                            {
                                xintbuf=xintercept+((xstep*pwallposinv)>>6);
                                if((xintbuf>>16)!=(xintercept>>16))
                                    goto passhoriz;

                                yintercept=(ytile<<TILESHIFT)-(pwallposinv<<10);
                                xintercept=xintbuf;
                                xtile = (short) (xintercept >> TILESHIFT);
                                tilehit=pwalltile;
                                HitHorizWall();
                            }
                        }
                        else
                        {
                            int pwallposi = pwallpos;
                            if(pwalldir==di_west) pwallposi = 64-pwallpos;
                            if(pwalldir==di_east && (word)xintercept<(pwallposi<<10)
                                    || pwalldir==di_west && (word)xintercept>(pwallposi<<10))
                            {
                                if(((uint32_t)xintercept>>16)==pwallx && ytile==pwally)
                                {
                                    if(pwalldir==di_east && (int32_t)((word)xintercept)+xstep<(pwallposi<<10)
                                            || pwalldir==di_west && (int32_t)((word)xintercept)+xstep>(pwallposi<<10))
                                        goto passhoriz;

                                    if(pwalldir==di_east)
                                        xintercept=(xintercept&0xffff0000)+(pwallposi<<10);
                                    else
                                        xintercept=(xintercept&0xffff0000)-TILEGLOBAL+(pwallposi<<10);
                                    yintercept=yintercept-((ystep*(64-pwallpos))>>6);
                                    ytile = (short) (yintercept >> TILESHIFT);
                                    tilehit=pwalltile;
                                    HitVertWall();
                                }
                                else
                                {
                                    texdelta = -(pwallposi<<10);
                                    yintercept=ytile<<TILESHIFT;
                                    xtile = (short) (xintercept >> TILESHIFT);
                                    tilehit=pwalltile;
                                    HitHorizWall();
                                }
                            }
                            else
                            {
                                if(((uint32_t)xintercept>>16)==pwallx && ytile==pwally)
                                {
                                    texdelta = -(pwallposi<<10);
                                    yintercept=ytile<<TILESHIFT;
                                    xtile = (short) (xintercept >> TILESHIFT);
                                    tilehit=pwalltile;
                                    HitHorizWall();
                                }
                                else
                                {
                                    if(pwalldir==di_east && (int32_t)((word)xintercept)+xstep>(pwallposi<<10)
                                            || pwalldir==di_west && (int32_t)((word)xintercept)+xstep<(pwallposi<<10))
                                        goto passhoriz;

                                    if(pwalldir==di_east)
                                        xintercept=(xintercept&0xffff0000)-((64-pwallpos)<<10);
                                    else
                                        xintercept=(xintercept&0xffff0000)+((64-pwallpos)<<10);
                                    yintercept=yintercept-((ystep*pwallpos)>>6);
                                    ytile = (short) (yintercept >> TILESHIFT);
                                    tilehit=pwalltile;
                                    HitVertWall();
                                }
                            }
                        }
                    }
                    else
                    {
                        yintercept=ytile<<TILESHIFT;
                        xtile = (short) (xintercept >> TILESHIFT);
                        HitHorizWall();
                    }
                }
                break;
            }
passhoriz:
            *((byte *)spotvis+yspot)=1;
            ytile+=ytilestep;
            xintercept+=xstep;
            yspot=(word)((((uint32_t)xintercept>>16)<<mapshift)+ytile);
        }
        while(1);
    }
}

/*
====================
=
= WallRefresh
=
====================
*/

void WallRefresh (void)
{
    xpartialdown = viewx&(TILEGLOBAL-1);
    xpartialup = TILEGLOBAL-xpartialdown;
    ypartialdown = viewy&(TILEGLOBAL-1);
    ypartialup = TILEGLOBAL-ypartialdown;

    min_wallheight = viewheight;
    lastside = -1;                  // the first pixel is on a new wall
    posthint = 0;
    AsmRefresh ();
    ScalePost ();                   // no more optimization on last post
    posthint = 0;
}

void CalcViewVariables()
{
    viewangle = player->angle;
    midangle = viewangle*(FINEANGLES/ANGLES);
    viewsin = sintable[viewangle];
    viewcos = costable[viewangle];
    viewx = player->x - FixedMul(focallength,viewcos);
    viewy = player->y + FixedMul(focallength,viewsin);

    focaltx = (short)(viewx>>TILESHIFT);
    focalty = (short)(viewy>>TILESHIFT);

    viewtx = (short)(player->x >> TILESHIFT);
    viewty = (short)(player->y >> TILESHIFT);
}

//==========================================================================

/*
========================
=
= ThreeDRefresh
=
========================
*/

//
// SIMPLE STEREO 3D (uses the 3DS depth slider)
// Three flat layers: the world stays at screen depth, the status bar floats a little in front,
// the player's gun floats furthest in front. Each eye gets the layers shifted sideways.
//
static SDL_Surface *gunA = NULL, *gunB = NULL;
static SDL_Surface *ovSurf = NULL;      // picture floating above everything (the pause message)
static int ovX = 0, ovY = 0;

extern bool perfNoVsync;
static void StereoPresent (float s)
{
    const int dov = (int) (12 * s + 0.5f);      // pause message pop-out
    // from the farthest to the nearest: world 0, gun, teal parts of the status bar, dark blue status bar
    const int dg = (int) (3 * s + 0.5f);        // gun pop-out, in pixels per eye
    const int dteal = (int) (6 * s + 0.5f);     // teal rectangle / parts of the status bar
    const int dblue = dteal;                    // dark blue status bar: same plane as the teal parts

    gfxSet3D (true);
    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_TOP);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;

    u32 map[256];
    const SDL_Color *pal = screenBuffer->format->palette->colors;
    for (int i = 0; i < 256; i++)
    {
        const SDL_Color &c = pal[i];
        if (bpp == 4)      map[i] = ((u32) c.r << 24) | ((u32) c.g << 16) | ((u32) c.b << 8) | 255;
        else if (bpp == 3) map[i] = ((u32) c.r << 16) | ((u32) c.g << 8) | c.b;
        else               map[i] = ((c.r >> 3) << 11) | ((c.g >> 2) << 5) | (c.b >> 3);
    }

    const int W = screenWidth, H = screenHeight;
    const int statusY = viewsize < 21 ? H - STATUSLINES * (int) scaleFactor : H;
    const byte *base = (const byte *) screenBuffer->pixels;     // (the right eye may swap in its own)
    const byte *ga = (const byte *) gunA->pixels;
    const byte *gb = (const byte *) gunB->pixels;
    const int bp = screenBuffer->pitch, gp = gunA->pitch;

    // which palette colours are the status bar's dark blue (1); everything else in the bar is a "part"
    byte cls[256];
    for (int i = 0; i < 256; i++)
    {
        const SDL_Color &c = pal[i];
        cls[i] = (c.b > c.r + 20 && c.g < c.b - 45) ? 1 : 0;
    }

    static byte stat[64 * 400];     // the status bar rows for the current eye
    const int vx0 = viewscreenx, vx1 = viewscreenx + viewwidth, vy0 = viewscreeny, vy1 = viewscreeny + viewheight;
    const bool hasBorder = viewsize < 20 && viewwidth < W;       // bordered view: a frame around it
    const int statRows = H - statusY;

    // The world is flat (the same in both eyes), and only the gun, the status bar, the frame and the pause picture
    // have depth. So the left eye is built once, copied to the right eye, and only those parts are built again.

    // where is the gun? (the two gun pictures differ everywhere else: one is filled with 0, the other with 1)
    int gx0 = W, gx1 = 0, gy0 = H, gy1 = 0;
    for (int y = vy0; y < vy1 && y < H; y++)
    {
        const u32 *ra = (const u32 *) (ga + y * gp), *rb = (const u32 *) (gb + y * gp);
        for (int i = 0; i < W / 4; i++)
            if ((ra[i] ^ rb[i]) != 0x01010101u)
            {
                if (i * 4 < gx0) gx0 = i * 4;
                if (i * 4 + 4 > gx1) gx1 = i * 4 + 4;
                if (y < gy0) gy0 = y;
                gy1 = y + 1;
            }
    }

    u8 *fbs[2] = { gfxGetFramebuffer (GFX_TOP, GFX_LEFT, NULL, NULL), gfxGetFramebuffer (GFX_TOP, GFX_RIGHT, NULL, NULL) };

    for (int eye = 0; eye < 2; eye++)
    {
        u8 *fb = fbs[eye];
        const int sign = eye ? -1 : 1;
        if (eye && depthOn)
        {
            // the right eye's picture only holds the view: add the status bar and frame around it
            for (int y = 0; y < H; y++)
            {
                byte *to = (byte *) depthEye->pixels + y * depthEye->pitch;
                const byte *from = (const byte *) screenBuffer->pixels + y * bp;
                if (y < vy0 || y >= vy1)
                    memcpy (to, from, W);
                else
                {
                    memcpy (to, from, vx0);
                    memcpy (to + vx1, from + vx1, W - vx1);
                }
            }
            base = (const byte *) depthEye->pixels;     // (same width, so the same pitch)
        }

        // status bar: the whole bar (blue and teal together) moves as one picture, one plane
        for (int ry = 0; ry < statRows && ry < 64; ry++)
        {
            const byte *srow = base + (statusY + ry) * bp;
            byte *row = stat + ry * W;
            for (int x = 0; x < W; x++)
            {
                int sx = x - sign * dteal;
                if (sx < 0) sx = 0;
                if (sx >= W) sx = W - 1;
                row[x] = srow[sx];
            }
        }

        // builds one rectangle of this eye. 16 columns at a time: the pictures are stored row by row, so reading
        // a row piece of 16 pixels stays in the cache, instead of jumping a whole row for every single pixel
        auto compose = [&] (int rx0, int rx1, int ry0, int ry1)
        {
            if (rx0 < 0) rx0 = 0;
            if (rx1 > W) rx1 = W;
            if (ry0 < 0) ry0 = 0;
            if (ry1 > H) ry1 = H;
            for (int xb = rx0; xb < rx1; xb += 16)
            {
                const int xe = xb + 16 < rx1 ? xb + 16 : rx1;
                for (int y = ry0; y < ry1; y++)
                {
                    const byte *brow = y >= statusY ? stat + (y - statusY) * W : base + y * bp;
                    const byte *garow = ga + y * gp, *gbrow = gb + y * gp;
                    u8 *prow = fb + (239 - y) * bpp;
                    const bool gunRow = y >= gy0 && y < gy1 && xe + dg > gx0 && xb - dg < gx1;
                    const bool frameRow = hasBorder && y < statusY;
                    const bool overRow = ovSurf && y >= ovY && y < ovY + ovSurf->h;
                    if (!gunRow && !frameRow && !overRow)      // most of the picture: nothing to check per pixel
                    {
                        u8 *p = prow + xb * 240 * bpp;
                        if (bpp == 4)
                            for (int x = xb; x < xe; x++, p += 240 * 4)
                                *(u32 *) p = map[brow[x]];
                        else if (bpp == 3)
                            for (int x = xb; x < xe; x++, p += 240 * 3)
                            {
                                const u32 v = map[brow[x]];
                                p[0] = v; p[1] = v >> 8; p[2] = v >> 16;
                            }
                        else
                            for (int x = xb; x < xe; x++, p += 240 * 2)
                                *(u16 *) p = (u16) map[brow[x]];
                        continue;
                    }
                    for (int x = xb; x < xe; x++)
                    {
                        int idx = brow[x];
                        if (frameRow && !(x >= vx0 && x < vx1 && y >= vy0 && y < vy1))
                        {
                            // the teal frame around the view is in the same layer as the status bar: it moves the same way
                            int sx = x - sign * dteal;
                            if (sx < 0) sx = 0;
                            if (sx >= W) sx = W - 1;
                            idx = (sx >= vx0 && sx < vx1 && y >= vy0 && y < vy1) ? bordercol : brow[sx];
                        }
                        const int gx = x - sign * dg;
                        if (gunRow && gx >= 0 && gx < W)
                        {
                            const byte a = garow[gx];
                            if (a == gbrow[gx]) idx = a;
                        }
                        if (overRow)    // the pause picture floats above everything, even the gun
                        {
                            const int ox = x - sign * dov - ovX, oy = y - ovY;
                            if (ox >= 0 && ox < ovSurf->w)
                                idx = ((const byte *) ovSurf->pixels)[oy * ovSurf->pitch + ox];
                        }
                        u8 *p = prow + x * 240 * bpp;
                        const u32 v = map[idx];
                        if (bpp == 4)      *(u32 *) p = v;
                        else if (bpp == 3) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; }
                        else               *(u16 *) p = (u16) v;
                    }
                }
            }
        };

        if (!eye)
        {
            compose (0, W, 0, H);
            if (!depthOn)
                memcpy (fbs[1], fbs[0], 240 * W * bpp);
            continue;
        }
        if (depthOn)
        {
            // start from the left eye's finished picture and redo only the strips of the view that differ
            memcpy (fbs[1], fbs[0], 240 * W * bpp);
            for (int xb = vx0; xb < vx1; xb += 16)
            {
                const int len = xb + 16 < vx1 ? 16 : vx1 - xb;
                for (int y = vy0; y < vy1 && y < H; y++)
                    if (memcmp (base + y * bp + xb, (const byte *) screenBuffer->pixels + y * bp + xb, len))
                    {
                        compose (xb, xb + len, vy0, vy1);
                        break;
                    }
            }
        }
        if (gy1 > gy0)
            compose (gx0 - dg, gx1 + dg, gy0, gy1);                 // the gun
        if (statusY < H)
            compose (0, W, statusY, H);                             // the status bar
        if (hasBorder)
        {
            compose (0, W, 0, vy0);                                 // the frame around a smaller view
            compose (0, W, vy1, statusY);
            compose (0, vx0 + dteal, vy0, vy1);
            compose (vx1 - dteal, W, vy0, vy1);
        }
        if (ovSurf)
            compose (ovX - dov, ovX + ovSurf->w + dov, ovY, ovY + ovSurf->h);   // the pause picture
    }
    gfxFlushBuffers ();
    gfxSwapBuffers ();
    if (!perfNoVsync)
        gspWaitForVBlank ();
}

bool psychedOn = false, psychedFrame = false;

// "Get Psyched!": the box floats at the depth of the pause message, the status bar (when it is on the top screen)
// sits where it does in game. Writes both eyes; MenuFlip shows them. False when the 3D slider is down.
bool PsychedPresent (SDL_Surface *src)
{
    const float s = osGet3DSliderState ();
    if (s <= 0.03f)
        return false;
    gfxSet3D (true);
    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_TOP);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    const SDL_Color *pal = src->format->palette->colors;
    u32 map[256];
    for (int i = 0; i < 256; i++)
    {
        const SDL_Color &c = pal[i];
        if (bpp == 4)      map[i] = ((u32) c.r << 24) | ((u32) c.g << 16) | ((u32) c.b << 8) | 255;
        else if (bpp == 3) map[i] = ((u32) c.r << 16) | ((u32) c.g << 8) | c.b;
        else               map[i] = ((c.r >> 3) << 11) | ((c.g >> 2) << 5) | (c.b >> 3);
    }
    const int W = screenWidth, H = screenHeight;
    const int bw = scaleFactor * 224, bh = scaleFactor * 48;
    const int bx = (W - bw) / 2, by = (H - scaleFactor * (STATUSLINES + 48)) / 2;
    const int statusY = viewsize < 21 ? H - scaleFactor * STATUSLINES : H;
    const int dbox = (int) (12 * s + 0.5f), dbar = (int) (6 * s + 0.5f);
    const byte *base = (const byte *) src->pixels;
    for (int eye = 0; eye < 2; eye++)
    {
        u8 *fb = gfxGetFramebuffer (GFX_TOP, eye ? GFX_RIGHT : GFX_LEFT, NULL, NULL);
        const int sign = eye ? -1 : 1;
        for (int y = 0; y < H; y++)
        {
            const byte *srow = base + y * src->pitch;
            for (int x = 0; x < W; x++)
            {
                int idx = srow[x];
                if (y >= by && y < by + bh)
                {
                    const int sx = x - sign * dbox;
                    if (sx >= bx && sx < bx + bw)
                        idx = srow[sx];
                    else if (x >= bx && x < bx + bw)
                        idx = bordercol;            // where the box moved away from
                }
                else if (y >= statusY)
                {
                    int sx = x - sign * dbar;
                    if (sx < 0) sx = 0;
                    if (sx >= W) sx = W - 1;
                    idx = srow[sx];
                }
                u8 *p = fb + ((239 - y) + x * 240) * bpp;
                const u32 v = map[idx];
                if (bpp == 4)      *(u32 *) p = v;
                else if (bpp == 3) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; }
                else               *(u16 *) p = (u16) v;
            }
        }
    }
    psychedFrame = true;
    return true;
}

// Show the last game picture in stereo with a picture (the pause message) floating above everything.
// Returns false if stereo isn't on (slider down), then the caller draws it flat.
bool StereoPausePresent (SDL_Surface *pic, int px, int py)
{
    const float s = osGet3DSliderState ();
    if (s <= 0.03f || !gunA)
        return false;
    ovSurf = pic;
    ovX = px;
    ovY = py;
    StereoPresent (s);
    ovSurf = NULL;
    DrawBottomBar ();
    return true;
}

//
// FPS counter and DYNAMIC RESOLUTION
// When the game runs slowly the picture is drawn at half the size (a quarter of the pixels)
// and enlarged. It goes back to full size when there is speed to spare.
//
extern bool isNew3DS;
bool perfNoVsync = false, perfLightMusic = false, perfSlowMap = false;   // More Options > Performance
bool showFps = false;           // More Options: FPS counter
bool dynRes = false;            // Dynamic Resolution: removed for now (stays off, nothing in the menu)
static int dynDiv = 1;          // 1 = full resolution, 2 = half
static int lastFps = 0;
static int fpsAtDrop = 0;

static void Upscale (const SDL_Surface *s, SDL_Surface *d, int dw, int dh)
{
    static int xmap[1024];
    if (s->w * 2 == dw && s->h * 2 == dh && !(s->w & 1))   // exactly double: four pixels at once, each row twice
    {
        for (int y = 0; y < s->h; y++)
        {
            const byte *srow = (const byte *) s->pixels + y * s->pitch;
            byte *drow = (byte *) d->pixels + 2 * y * d->pitch;
            u32 *out = (u32 *) drow;
            for (int x = 0; x < s->w; x += 2)
                *out++ = srow[x] * 0x0101u | srow[x + 1] * 0x01010000u;
            memcpy (drow + d->pitch, drow, dw);
        }
        return;
    }
    for (int x = 0; x < dw; x++)
        xmap[x] = x * s->w / dw;
    for (int y = 0; y < dh; y++)
    {
        const byte *srow = (const byte *) s->pixels + (y * s->h / dh) * s->pitch;
        byte *drow = (byte *) d->pixels + y * d->pitch;
        for (int x = 0; x < dw; x++)
            drow[x] = srow[xmap[x]];
    }
}

static SDL_Surface *MakeLow (SDL_Surface *old, int w, int h)
{
    if (old && old->w == w && old->h == h)
        return old;
    if (old)
        SDL_FreeSurface (old);
    return SDL_CreateRGBSurface (SDL_SWSURFACE, w, h, 8, 0, 0, 0, 0);
}

static void UpdateFps (void)
{
    static unsigned t0 = 0, frames = 0;
    const unsigned now = SDL_GetTicks ();
    frames++;
    if (!t0) { t0 = now; frames = 0; return; }
    if (now - t0 < 1000)
        return;
    lastFps = frames * 1000 / (now - t0);
    t0 = now;
    frames = 0;

    if (!dynRes)
        dynDiv = 1;
    else if (dynDiv == 1 && lastFps < 40)
    {
        dynDiv = 2;
        fpsAtDrop = lastFps;
    }
    else if (dynDiv == 2 && lastFps >= 58 && lastFps > fpsAtDrop * 19 / 10)
        dynDiv = 1;
}

static bool viewDoubled = false;    // the whole picture is the small view enlarged exactly two times

static void FlatPresent (void)
{
    gfxSet3D (false);
    const GSPGPU_FramebufferFormat fmt = gfxGetScreenFormat (GFX_TOP);
    const int bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    u32 map[256];
    const SDL_Color *pal = screenBuffer->format->palette->colors;
    for (int i = 0; i < 256; i++)
    {
        const SDL_Color &c = pal[i];
        if (bpp == 4)      map[i] = ((u32) c.r << 24) | ((u32) c.g << 16) | ((u32) c.b << 8) | 255;
        else if (bpp == 3) map[i] = ((u32) c.r << 16) | ((u32) c.g << 8) | c.b;
        else               map[i] = ((c.r >> 3) << 11) | ((c.g >> 2) << 5) | (c.b >> 3);
    }

    const int W = screenWidth, H = screenHeight, bp = screenBuffer->pitch;
    u8 *fb = gfxGetFramebuffer (GFX_TOP, GFX_LEFT, NULL, NULL);
    if (viewDoubled && bpp == 4)
    {
        // every second pixel is enough: each one fills a block of four on the screen, two at a time
        for (int xb = 0; xb < W; xb += 16)
            for (int y = 0; y < H; y += 2)
            {
                const byte *row = (const byte *) screenBuffer->pixels + y * bp + xb;
                u64 *p = (u64 *) (fb + ((238 - y) + xb * 240) * 4);
                for (int x = 0; x < 16; x += 2, p += 240)
                {
                    const u64 v = map[row[x]] * 0x0000000100000001ULL;
                    p[0] = v;               // this column
                    p[120] = v;             // the one next to it
                }
            }
    }
    else
    for (int xb = 0; xb < W; xb += 16)          // 16 columns at a time: stays in the cache
        for (int y = 0; y < H; y++)
        {
            const byte *row = (const byte *) screenBuffer->pixels + y * bp + xb;
            u8 *p = fb + ((239 - y) + xb * 240) * bpp;
            if (bpp == 4)
                for (int x = 0; x < 16; x++, p += 240 * 4)
                    *(u32 *) p = map[row[x]];
            else if (bpp == 3)
                for (int x = 0; x < 16; x++, p += 240 * 3)
                {
                    const u32 v = map[row[x]];
                    p[0] = v; p[1] = v >> 8; p[2] = v >> 16;
                }
            else
                for (int x = 0; x < 16; x++, p += 240 * 2)
                    *(u16 *) p = (u16) map[row[x]];
        }
    gfxFlushBuffers ();
    gfxSwapBuffers ();
    if (!perfNoVsync)
        gspWaitForVBlank ();
}

void    ThreeDRefresh (void)
{
    static SDL_Surface *lowS = NULL, *lowGA = NULL, *lowGB = NULL;
    static short fullAng[1024];
//
// clear out the traced array
//
    memset(spotvis,0,maparea);
#ifdef PLAYDEMOLIKEORIGINAL      // ADDEDFIX 30 - Chris
    if (DEMOCOND_SDL)
#endif
    if (!tilemap[player->tilex][player->tiley] ||
         tilemap[player->tilex][player->tiley] & BIT_DOOR)
    spotvis[player->tilex][player->tiley] = 1;       // Detect all sprites over player fix

    vbuf = VL_LockSurface(screenBuffer);
    if(vbuf == NULL) return;

    vbuf += screenofs;
    vbufPitch = bufferPitch;

    // Old 3DS (and dynamic resolution): draw the view at half size into a small spare picture
    const bool low = (dynDiv > 1 || !isNew3DS) && viewsize >= 20 && !fizzlein && viewwidth == (int) screenWidth
                     && viewscreenx == 0 && screenofs == 0;
    const int fullW = viewwidth, fullH = viewheight;
    const fixed fullScale = scale;
    const int32_t fullHN = heightnumerator;
    if (low)
    {
        memcpy (fullAng, pixelangle, screenWidth * sizeof (short));
        viewwidth = fullW / 2;
        viewheight = (fullH / 2) & ~1;
        lowS = MakeLow (lowS, viewwidth, viewheight);
        if (lowS)
        {
            centerx = viewwidth / 2 - 1;
            shootdelta = viewwidth / 10;
            CalcProjection (0x5700l);       // same value the game uses everywhere (FOCALLENGTH)
            vbuf = (byte *) lowS->pixels;
            vbufPitch = lowS->pitch;
        }
        else
        {
            viewwidth = fullW;
            viewheight = fullH;
        }
    }
    const bool lowOn = low && lowS && viewwidth != fullW;
    if (!lowOn)
    {
        centerx = viewwidth / 2 - 1;
        shootdelta = viewwidth / 10;
    }

    CalcViewVariables();

//
// follow the walls from there to the right, drawing as we go
//
    VGAClearScreen ();
#if defined(USE_FEATUREFLAGS) && defined(USE_STARSKY)
    if(GetFeatureFlags() & FF_STARSKY)
        DrawStarSky(vbuf, vbufPitch);
#endif

    WallRefresh ();

#if defined(USE_FEATUREFLAGS) && defined(USE_PARALLAX)
    if(GetFeatureFlags() & FF_PARALLAXSKY)
        DrawParallax(vbuf, vbufPitch);
#endif
#if defined(USE_FEATUREFLAGS) && defined(USE_CLOUDSKY)
    if(GetFeatureFlags() & FF_CLOUDSKY)
        DrawClouds(vbuf, vbufPitch, min_wallheight);
#endif
#ifdef USE_FLOORCEILINGTEX
    DrawFloorAndCeiling(vbuf, vbufPitch, min_wallheight);
#endif

    depthOn = false;
    if (stereo3d && !fizzlein && osGet3DSliderState () > 0.03f)
    {
        if (!depthEye)
            depthEye = SDL_CreateRGBSurface (SDL_SWSURFACE, screenWidth, screenHeight, 8, 0, 0, 0, 0);
        if (!depthWallL)
        {
            depthWallL = (int *) malloc (screenWidth * sizeof (int));
            depthWallR = (int *) malloc (screenWidth * sizeof (int));
        }
        if (lowOn)
            depthLow = MakeLow (depthLow, viewwidth, viewheight);
        if (depthEye && depthWallL && depthWallR && (!lowOn || depthLow))
        {
            depthVbuf = lowOn ? (byte *) depthLow->pixels : (byte *) depthEye->pixels + screenofs;
            depthPitch = lowOn ? depthLow->pitch : depthEye->pitch;
            const float push = osGet3DSliderState () * (lowOn ? 0.5f : 1.0f);
            depthMax = (int) ((stereo3d == 2 ? 12 : 8) * push + 0.5f);    // 6 or 4 pixels per eye at full slider
            DepthWalls ();
            depthOn = true;
        }
    }

//
// draw all the scaled images
//
    DrawScaleds();                  // draw scaled stuff
    AutoMapFrame ();                // auto map / secret wall hints: note what the view has seen

#if defined(USE_FEATUREFLAGS) && defined(USE_RAIN)
    if(GetFeatureFlags() & FF_RAIN)
        DrawRain(vbuf, vbufPitch);
#endif
#if defined(USE_FEATUREFLAGS) && defined(USE_SNOW)
    if(GetFeatureFlags() & FF_SNOW)
        DrawSnow(vbuf, vbufPitch);
#endif

    const float slider = osGet3DSliderState ();
    const bool stereo = slider > 0.03f && !fizzlein;
    if (stereo)
    {
        // draw the gun twice onto spare pictures (one filled with 0, one with 1):
        // a pixel is part of the gun only where both pictures got the same colour
        if (!gunA)
        {
            gunA = SDL_CreateRGBSurface (SDL_SWSURFACE, screenWidth, screenHeight, 8, 0, 0, 0, 0);
            gunB = SDL_CreateRGBSurface (SDL_SWSURFACE, screenWidth, screenHeight, 8, 0, 0, 0, 0);
        }
        byte *saveBuf = vbuf;
        unsigned savePitch = vbufPitch;
        if (!lowOn || fullH != (int) screenHeight)      // (the enlarged small pictures would cover them completely)
        {
            SDL_FillRect (gunA, NULL, 0);
            SDL_FillRect (gunB, NULL, 1);
        }
        if (lowOn)
        {
            lowGA = MakeLow (lowGA, viewwidth, viewheight);
            lowGB = MakeLow (lowGB, viewwidth, viewheight);
            SDL_FillRect (lowGA, NULL, 0);
            SDL_FillRect (lowGB, NULL, 1);
            vbuf = (byte *) lowGA->pixels;
            vbufPitch = lowGA->pitch;
            DrawPlayerWeapon ();
            vbuf = (byte *) lowGB->pixels;
            vbufPitch = lowGB->pitch;
            DrawPlayerWeapon ();
        }
        else
        {
            vbuf = (byte *) gunA->pixels + screenofs;
            vbufPitch = gunA->pitch;
            DrawPlayerWeapon ();
            vbuf = (byte *) gunB->pixels + screenofs;
            vbufPitch = gunB->pitch;
            DrawPlayerWeapon ();
        }
        vbuf = saveBuf;
        vbufPitch = savePitch;
    }
    else
        DrawPlayerWeapon ();    // draw player's hands

    if (lowOn)
    {
        // enlarge the small picture to the full view, then go back to the full size settings
        Upscale (lowS, screenBuffer, fullW, fullH);
        if (depthOn)
            Upscale (depthLow, depthEye, fullW, fullH);
        if (stereo)
        {
            Upscale (lowGA, gunA, fullW, fullH);
            Upscale (lowGB, gunB, fullW, fullH);
        }
        viewwidth = fullW;
        viewheight = fullH;
        scale = fullScale;
        heightnumerator = fullHN;
        memcpy (pixelangle, fullAng, screenWidth * sizeof (short));
    }

    if(Keyboard[sc_Tab] && viewsize == 21 && gamestate.weapon != -1)
        ShowActStatus();

    VL_UnlockSurface(screenBuffer);
    vbuf = NULL;

    // the map is on the touch screen: face bottom left and ammo bottom right of the game view
    if (faceOnTop && curSurface == screenBuffer && TouchShowsMap ())
    {
        int hp = 0;
        byte fbg = 0, nbg = 0;
        const byte *hud = HudPicture (&hp, &fbg, &nbg);
        if (hud)
        {
            // in stereo they go on the gun's two pictures, so they stand at the same depth as the gun
            SDL_Surface *layer[2] = { stereo ? gunA : screenBuffer, stereo ? gunB : NULL };
            for (int n = 0; n < 2 && layer[n]; n++)
            {
            byte *dst = (byte *) layer[n]->pixels;
            const int dp = layer[n]->pitch;
            for (int y = 0; y < 56; y++)            // face, twice the size (without its top line)
                for (int x = 0; x < 48; x++)
                {
                    const byte c = hud[(4 + y / 2) * hp + x / 2];
                    if (c != fbg)
                        dst[(screenHeight - 56 + y) * dp + 6 + x] = c;
                }
            for (int y = 0; y < 32; y++)            // ammo
                for (int x = 0; x < 32; x++)
                {
                    const byte c = hud[(y / 2) * hp + 32 + x / 2];
                    if (c != nbg)
                        dst[(screenHeight - 38 + y) * dp + screenWidth - 38 + x] = c;
                }
            }
        }
    }

    if (showFps && !fizzlein && curSurface == screenBuffer)
    {
        char buf[48];
            snprintf (buf, sizeof (buf), "%d FPS%s", lastFps, dynDiv > 1 ? " LOW" : "");
        const SDL_Color *pal = screenBuffer->format->palette->colors;
        int white = 0, best = -1;
        for (int i = 0; i < 256; i++)
        {
            const int sum = pal[i].r + pal[i].g + pal[i].b;
            if (sum > best) { best = sum; white = i; }
        }
        const byte ofc = fontcolor, obc = backcolor;
        const int ofont = fontnumber;
        const word ox = PrintX, oy = PrintY;
        fontnumber = 0;
        SETFONTCOLOR (white, white);
        PrintX = viewscreenx + 4;
        PrintY = viewscreeny + 4;
        VWB_DrawPropString (buf);
        fontnumber = ofont;
        fontcolor = ofc;
        backcolor = obc;
        PrintX = ox;
        PrintY = oy;
    }

//
// show screen and time last cycle
//

    if (fizzlein)
    {
        FizzleFade(screenBuffer, 0, 0, screenWidth, screenHeight, 20, false);
        fizzlein = false;

        lasttimecount = GetTimeCount();          // don't make a big tic count
    }
    else
    {
        //fontnumber = 0;
       // SETFONTCOLOR(7,127);
        //PrintX=0; PrintY=220;
        //VWB_Bar(0,220,45,10,bordercol);
        //US_PrintSigned(fps);
       // US_Print(" fps");
        if (stereo)
            StereoPresent (slider);
        else
        {
            viewDoubled = lowOn && fullH == (int) screenHeight && !showFps && !Keyboard[sc_Tab];
            FlatPresent ();
            viewDoubled = false;
        }
        DrawBottomBar ();       // fullscreen view: status bar on the touch screen
    }

    UpdateFps ();

    //fps_frames++;
    //fps_time+=tics;

    //if(fps_time>35)
    //{
      //  fps_time-=35;
      //  fps=fps_frames<<1;
      //  fps_frames=0;
    //}
}
