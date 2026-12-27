// Gore v0.2 DEBUG - signature SDK ditebak dari analisis NPC_Handcuff.so
#include <dlfcn.h>
#include <stdint.h>
#include <string.h>

typedef bool (*CallFn)(const char*, uint64_t*, int, uint64_t*);
typedef void (*NotifyFn)(const char*);
static CallFn call;
static NotifyFn notify;

static int native(const char* n, uint64_t a0 = 0, uint64_t a1 = 0,
                  uint64_t a2 = 0, uint64_t a3 = 0, uint64_t a4 = 0,
                  uint64_t a5 = 0, uint64_t a6 = 0, int argc = 0) {
    uint64_t args[8] = {a0, a1, a2, a3, a4, a5, a6, 0};
    uint64_t out[8] = {0};
    return call(n, args, argc, out) ? (int)out[0] : 0;
}
static uint64_t F(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static uint64_t P(const void* p) { return (uint64_t)(uintptr_t)p; }

extern "C" int luvhub_plugin_init() {
    void* h = dlopen("libshv_ext.so", RTLD_NOW);
    if (!h) return 0;
    call = (CallFn)dlsym(h, "luvhub_call_native_name");
    notify = (NotifyFn)dlsym(h, "luvhub_notify");
    if (!call) return 0;
    if (notify) notify("Gore v0.2 DEBUG dimuat");
    return 1;
}

static void say(const char* t) { if (notify) notify(t); }

extern "C" void luvhub_plugin_tick() {
    static unsigned n = 0;
    static int last = 0, hp = 0;
    if (!call) return;
    if (++n % 600 == 1) {
        uint64_t arg[8] = {0}, out[8] = {0};
        say(call("PLAYER_ID", arg, 0, out) ? "DEBUG: tick + native OK"
                                           : "DEBUG: native GAGAL");
    }
    static uint64_t target;
    target = 0;
    if (!native("GET_ENTITY_PLAYER_IS_FREE_AIMING_AT",
                native("PLAYER_ID"), P(&target), 0, 0, 0, 0, 0, 2)) return;
    int ped = (int)target;
    if (!ped || !native("IS_ENTITY_A_PED", ped, 0, 0, 0, 0, 0, 0, 1)) return;
    int now = native("GET_ENTITY_HEALTH", ped, 0, 0, 0, 0, 0, 0, 1);
    if (ped != last) {
        last = ped;
        hp = now;
        say("DEBUG: NPC kebidik");
        return;
    }
    if (now < hp) {
        say("Kena!");
        native("APPLY_PED_DAMAGE_PACK",
               ped, P("BigHitByVehicle"), F(0.0f), F(1.0f), 0, 0, 0, 4);
        native("SET_PED_TO_RAGDOLL", ped, 3000, 3000, 0, 0, 0, 0, 7);
    }
    hp = now;
}

extern "C" void luvhub_plugin_unload() {
    call = nullptr;
}
