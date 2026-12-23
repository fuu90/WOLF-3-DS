// Circle Pad Pro (the add-on for the Old 3DS): read over the infrared port through the system's ir:USER service.
// Its stick does what the New 3DS C-Stick does, and it has ZL, ZR and a second R.
// The protocol follows the ir:USER code of the ctru-rs project. Nothing here ever waits: CppPoll() is called
// every frame and moves on by one small step.

#include <3ds.h>
#include <malloc.h>
#include <string.h>
#include <stdlib.h>
#include "cpp_pad.h"

extern bool isNew3DS;

bool cppConnected = false;
int  cppStickX = 0;         // same scale as the C-Stick: about -156 .. 156
u32  cppKeys = 0;           // KEY_ZL, KEY_ZR, KEY_R held on the Circle Pad Pro

#define SHM_SIZE    0x1000
#define RECV_SIZE   40      // room for one packet: 8 bytes of information + 32 bytes of data
#define SEND_SIZE   40

static Handle irUser = 0, shmHandle = 0;
static u8 *shm = NULL;
static bool failed = false, connecting = false;
static u64 stateAt = 0, packetAt = 0;
static int centreX = 0x800;
static bool needCentre = true;

static bool Send (void)                     // the request in the command buffer
{
    if (R_FAILED (svcSendSyncRequest (irUser))) return false;
    return R_SUCCEEDED ((Result) getThreadCommandBuffer ()[1]);
}

static bool Simple (u32 header, int words, u32 value)
{
    u32 *cmd = getThreadCommandBuffer ();
    cmd[0] = header;
    if (words) cmd[1] = value;
    return Send ();
}

static void RequestInput (u8 period)        // "send me your buttons every <period> ms"
{
    static u8 req[3];
    req[0] = 1;
    req[1] = period;
    req[2] = (u8) ((period + 2) << 2);
    u32 *cmd = getThreadCommandBuffer ();
    cmd[0] = IPC_MakeHeader (13, 1, 2);     // SendIrnop
    cmd[1] = sizeof (req);
    cmd[2] = IPC_Desc_StaticBuffer (sizeof (req), 0);
    cmd[3] = (u32) req;
    Send ();
}

static void CppExit (void)
{
    if (irUser)
    {
        Simple (IPC_MakeHeader (9, 0, 0), 0, 0);    // Disconnect
        svcCloseHandle (irUser);
        irUser = 0;
    }
    if (shmHandle)
    {
        svcCloseHandle (shmHandle);
        shmHandle = 0;
    }
}

static bool CppInit (void)
{
    if (R_FAILED (srvGetServiceHandle (&irUser, "ir:USER")))
        return false;
    shm = (u8 *) memalign (0x1000, SHM_SIZE);
    if (!shm) return false;
    memset (shm, 0, SHM_SIZE);
    if (R_FAILED (svcCreateMemoryBlock (&shmHandle, (u32) shm, SHM_SIZE, MEMPERM_READ,
                                        (MemPerm) (MEMPERM_READ | MEMPERM_WRITE))))
        return false;

    u32 *cmd = getThreadCommandBuffer ();
    cmd[0] = IPC_MakeHeader (24, 6, 2);     // InitializeIrnopShared
    cmd[1] = SHM_SIZE;
    cmd[2] = RECV_SIZE;
    cmd[3] = 1;                             // packets
    cmd[4] = SEND_SIZE;
    cmd[5] = 1;
    cmd[6] = 4;                             // bit rate
    cmd[7] = 0;
    cmd[8] = shmHandle;
    if (!Send ()) return false;
    atexit (CppExit);
    return true;
}

static void Drop (void)
{
    Simple (IPC_MakeHeader (9, 0, 0), 0, 0);        // Disconnect
    cppConnected = connecting = false;
    cppStickX = 0;
    cppKeys = 0;
    stateAt = osGetTime ();
}

// the one received packet: A5, network id, length, payload, checksum
static void ReadPacket (void)
{
    volatile u8 *m = shm;
    const u32 count = *(volatile u32 *) (shm + 0x18);
    if (!count) return;

    const u32 offset = *(volatile u32 *) (shm + 0x20);
    const u32 dataStart = 0x20 + 8, dataSize = RECV_SIZE - 8;
    u8 p[10];
    for (int i = 0; i < 10; i++)
        p[i] = m[dataStart + (offset + i) % dataSize];

    // input response: 6 bytes, the first one 0x10
    if (p[0] == 0xA5 && p[2] == 6 && p[3] == 0x10)
    {
        const int x = p[4] | ((p[5] & 0x0F) << 8);
        if (needCentre)
        {
            centreX = x > 0x600 && x < 0xA00 ? x : 0x800;
            needCentre = false;
        }
        int d = (x - centreX) * 156 / 1200;
        cppStickX = d > 156 ? 156 : d < -156 ? -156 : d;
        u32 keys = 0;                               // the buttons read 0 while pressed
        if (!(p[7] & 0x20)) keys |= KEY_ZL;
        if (!(p[7] & 0x40)) keys |= KEY_ZR;
        if (!(p[7] & 0x80)) keys |= KEY_R;
        cppKeys = keys;
        cppConnected = true;
        packetAt = osGetTime ();
    }
    Simple (IPC_MakeHeader (25, 1, 0), 1, count);   // ReleaseReceivedData
    RequestInput (0x32);                            // keep it coming
}

void CppPoll (void)
{
    if (isNew3DS || failed) return;                 // the New 3DS has its own C-Stick
    if (!irUser && !CppInit ())
    {
        failed = true;
        CppExit ();
        return;
    }

    const u64 now = osGetTime ();
    const bool linked = *(volatile u8 *) (shm + 8) == 2;

    if (!linked)
    {
        if (cppConnected) Drop ();
        else if (connecting)
        {
            if (now - stateAt > 300) Drop ();       // nobody there
        }
        else if (now - stateAt > 1500)              // look again
        {
            connecting = true;
            needCentre = true;
            stateAt = now;
            packetAt = 0;
            Simple (IPC_MakeHeader (6, 1, 0), 1, 1);        // RequireConnection: Circle Pad Pro
        }
        return;
    }

    connecting = false;
    ReadPacket ();
    if (now - packetAt > 300)                       // no answer yet, or it went quiet: ask again
    {
        cppStickX = 0;
        cppKeys = 0;
        packetAt = now;
        RequestInput (0x08);
    }
}
