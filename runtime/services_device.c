// The console's devices and stores a program can ask for besides the controller: nfp:user (an amiibo reader that no
// figure is ever held to), mii:u (no Mii was made), caps:u and caps:su (an empty album), csrng (random bytes).
//
// Commands and layouts: the clients in an SDK 7.3.2; nfp's commands and states and the results are the public ones
// (switchbrew "NFC services").
#include <stdlib.h>
#include <string.h>

#include "services.h"

// ---------------------------------------------------------------- csrng
static void csrng_service(IpcObject *o, const IpcRequest *rq, IpcResponse *rs) {
    switch (rq->cmd) {
    case 0: {   // GenerateRandomBytes(B buffer)
        IpcBuffer b = ipc_out_buf(rq, 0);
        if (b.size && !plat_random(ipc_guest(b.addr, b.size), b.size)) rt_fatal("csrng: no random bytes");
        return;
    }
    default: ipc_unimplemented(o, rq, rs);
    }
}

// ---------------------------------------------------------------- nfp:user
// The reader is in player 1's controller. A search for a figure can start and stop and finds nothing, so what reads or
// writes one is refused with the result for a device in another state.
#define NFP_NO_DEVICE RT_RESULT(115, 64)
#define NFP_WRONG_STATE RT_RESULT(115, 73)
enum { NFP_NONE, NFP_READY };                      // GetState
enum { DEVICE_IDLE, DEVICE_SEARCHING };            // GetDeviceState: these two of its five

typedef struct { int ready, searching; uint32_t activate, deactivate, availability; } Nfp;

static void nfp_close(void *p) {
    Nfp *n = p;
    uint32_t events[3] = {n->activate, n->deactivate, n->availability};
    for (int i = 0; i < 3; i++)
        if (events[i]) kern_handle_close(events[i]);
    free(n);
}

static void nfp_user(IpcObject *o, const IpcRequest *rq, IpcResponse *rs) {
    Nfp *n = o->state;
    int player = hid_player();
    switch (rq->cmd) {
    case 0: n->ready = 1; return;                                       // Initialize
    case 1: n->ready = n->searching = 0; return;                        // Finalize
    case 2: {                                                           // ListDevices(buffer of handles) -> count
        uint32_t handle[2] = {(uint32_t)player, 0};                     // its npad id
        int there = player >= 0 && ipc_out_buf(rq, 0).size >= sizeof handle;
        if (there) svc_out_buf(rq, 0, handle, sizeof handle);
        ipc_out_u32(rs, there);
        return;
    }
    case 19: ipc_out_u32(rs, n->ready ? NFP_READY : NFP_NONE); return;  // GetState
    case 23: svc_out_event(rs, &n->availability, 0); return;            // AttachAvailabilityChangeEvent
    }
    if (rq->cmd >= 3 && rq->cmd <= 24 && (player < 0 || ipc_u32(rq, 0) != (uint32_t)player)) {   // these name a device
        rs->result = NFP_NO_DEVICE;
        return;
    }
    switch (rq->cmd) {
    case 3: case 4:                                                     // StartDetection, StopDetection
        if (!n->ready || n->searching == (rq->cmd == 3)) rs->result = NFP_WRONG_STATE;
        else n->searching = rq->cmd == 3;
        return;
    case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
    case 13: case 14: case 15: case 16: case 24:   // Mount ... GetModelInfo, RecreateApplicationArea
        rs->result = NFP_WRONG_STATE;
        return;
    case 17: svc_out_event(rs, &n->activate, 0); return;                // AttachActivateEvent
    case 18: svc_out_event(rs, &n->deactivate, 0); return;              // AttachDeactivateEvent
    case 20: ipc_out_u32(rs, n->searching ? DEVICE_SEARCHING : DEVICE_IDLE); return;   // GetDeviceState
    case 21: ipc_out_u32(rs, ipc_u32(rq, 0)); return;                   // GetNpadId
    case 22: ipc_out_u32(rs, 0xD8); return;                             // GetApplicationAreaSize
    default: ipc_unimplemented(o, rq, rs);
    }
}

static void nfp_service(IpcObject *o, const IpcRequest *rq, IpcResponse *rs) {
    switch (rq->cmd) {
    case 0: {   // CreateUserInterface
        Nfp *n = calloc(1, sizeof *n);
        if (!n) rt_fatal("nfp: allocation");
        ipc_out_object(rs, ipc_object_new("nfp>IUser", nfp_user, n, nfp_close));
        return;
    }
    default: ipc_unimplemented(o, rq, rs);
    }
}

// ---------------------------------------------------------------- mii:u
enum { MII_MADE = 1 };   // a source: the player's own; 2: the console's six ready-made ones, whose data is Nintendo's

static void mii_database(IpcObject *o, const IpcRequest *rq, IpcResponse *rs) {
    switch (rq->cmd) {
    case 0: case 1: case 20: ipc_out_u32(rs, 0); return;   // IsUpdated, IsFullDatabase, IsBrokenDatabaseWithClearFlag
    case 2: case 3: case 4: case 8: case 9:            // GetCount(u32 sources), Get, Get1, Get2, Get3(buffer, sources)
        if (ipc_u32(rq, 0) & ~(uint32_t)MII_MADE) ipc_unimplemented(o, rq, rs);
        else ipc_out_u32(rs, 0);
        return;
    case 22: return;                                       // SetInterfaceVersion
    default: ipc_unimplemented(o, rq, rs);
    }
}

static void mii_service(IpcObject *o, const IpcRequest *rq, IpcResponse *rs) {
    switch (rq->cmd) {
    case 0: ipc_out_object(rs, svc_obj("mii>IDatabaseService", mii_database)); return;   // GetDatabaseService(u32 key)
    default: ipc_unimplemented(o, rq, rs);
    }
}

// ---------------------------------------------------------------- caps:u, caps:su
static void album_service(IpcObject *o, const IpcRequest *rq, IpcResponse *rs) {
    switch (rq->cmd) {
    case 32: return;                                       // SetShimLibraryVersion
    case 102: case 140: case 141: case 142: case 143:      // GetAlbumFileList... -> u64 0 entries
        ipc_out_u64(rs, 0);
        return;
    default: ipc_unimplemented(o, rq, rs);
    }
}

static void screenshot_service(IpcObject *o, const IpcRequest *rq, IpcResponse *rs) {
    switch (rq->cmd) {
    case 32: return;                                       // SetShimLibraryVersion
    default: ipc_unimplemented(o, rq, rs);                 // (SaveScreenShot...: there is no album to put one in)
    }
}

IpcObject *services_open_device(const char *name) {
    static const struct { const char *name; IpcHandler h; } table[] = {
        {"csrng", csrng_service}, {"nfp:user", nfp_service}, {"mii:u", mii_service}, {"caps:u", album_service},
        {"caps:su", screenshot_service},
    };
    for (unsigned i = 0; i < sizeof table / sizeof *table; i++)
        if (!strcmp(table[i].name, name)) return svc_obj(name, table[i].h);
    return NULL;
}
