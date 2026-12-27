// Gore v0.3 - signature SDK ditebak dari analisis NPC_Handcuff.so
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
    return 1;
}

static void blood(int ped, const char* pack) {
    native("APPLY_PED_DAMAGE_PACK", ped, P(pack), F(1.0f), F(1.0f), 0, 0, 0, 4);
}

// semburan darah dari leher (nama efek diambil dari mod Decapitation)
static void spray(int ped) {
    uint64_t out[8];
    uint64_t a[16] = {P("ent_sht_blood"), (uint64_t)ped,
                      0, 0, 0, 0, 0, 0, 39317, F(1.5f), 0, 0, 0};
    native("USE_PARTICLE_FX_ASSET", P("core"), 0, 0, 0, 0, 0, 0, 1);
    call("START_PARTICLE_FX_NON_LOOPED_ON_PED_BONE", a, 13, out);
}

extern "C" void luvhub_plugin_tick() {
    static int ped = 0, hp = 0;
    static uint64_t target, bone;
    if (!call) return;

    // titik hijau tanda plugin aktif, hilang setelah 2 menit
    static int start = 0;
    int t_now = native("GET_GAME_TIMER");
    if (!start) start = t_now;
    if (t_now - start < 120000) {
        uint64_t dot[8] = {F(0.3f), F(0.08f), F(0.008f), F(0.0173f),
                           0, 255, 0, 255};
        uint64_t out[8];
        call("DRAW_RECT", dot, 8, out);
    }

    static int gush = 0, gushPed = 0;
    native("REQUEST_NAMED_PTFX_ASSET", P("core"), 0, 0, 0, 0, 0, 0, 1);
    if (gush > 0 && native("DOES_ENTITY_EXIST", gushPed, 0, 0, 0, 0, 0, 0, 1)) {
        if (gush-- % 6 == 0) spray(gushPed);
    }

    target = 0;
    if (native("GET_ENTITY_PLAYER_IS_FREE_AIMING_AT",
               native("PLAYER_ID"), P(&target), 0, 0, 0, 0, 0, 2)) {
        int t = (int)target;
        if (t && t != ped && native("IS_ENTITY_A_PED", t, 0, 0, 0, 0, 0, 0, 1)) {
            ped = t;
            hp = native("GET_ENTITY_HEALTH", ped, 0, 0, 0, 0, 0, 0, 1);
            return;
        }
    }
    // NPC terakhir tetap dipantau, biar tembakan mematikan tetap kedeteksi
    if (!ped || !native("DOES_ENTITY_EXIST", ped, 0, 0, 0, 0, 0, 0, 1)) return;
    int now = native("GET_ENTITY_HEALTH", ped, 0, 0, 0, 0, 0, 0, 1);
    if (now >= hp) { hp = now; return; }
    hp = now;

    bone = 0;
    native("GET_PED_LAST_DAMAGE_BONE", ped, P(&bone), 0, 0, 0, 0, 0, 2);
    int b = (int)bone;
    blood(ped, "BigHitByVehicle");
    blood(ped, "SCR_Torture");

    if (b == 31086 || b == 39317) {  // kepala / leher
        int gun = native("GET_HASH_KEY", P("WEAPON_PISTOL"), 0, 0, 0, 0, 0, 0, 1);
        native("EXPLODE_PED_HEAD", ped, gun, 0, 0, 0, 0, 0, 2);
        // eksperimen: coba sembunyikan model kepala (0) dan rambut (2)
        native("CLEAR_ALL_PED_PROPS", ped, 0, 0, 0, 0, 0, 0, 1);
        native("SET_PED_COMPONENT_VARIATION", ped, 0, (uint64_t)-1, 0, 0, 0, 0, 5);
        native("SET_PED_COMPONENT_VARIATION", ped, 2, (uint64_t)-1, 0, 0, 0, 0, 5);
        blood(ped, "Explosion_Med");
        gush = 90;
        gushPed = ped;
    } else if (b == 18905 || b == 57005 || b == 28252 || b == 61163 ||
               b == 40269 || b == 45509) {  // tangan
        native("SET_PED_DROPS_WEAPON", ped, 0, 0, 0, 0, 0, 0, 1);
        native("SET_PED_TO_RAGDOLL", ped, 2000, 2000, 0, 0, 0, 0, 7);
    } else if (b == 58271 || b == 63931 || b == 14201 || b == 51826 ||
               b == 36864 || b == 52301) {  // kaki
        native("SET_PED_TO_RAGDOLL", ped, 8000, 8000, 0, 0, 0, 0, 7);
    } else {  // badan
        blood(ped, "Explosion_Med");
        native("SET_PED_TO_RAGDOLL", ped, 4000, 4000, 0, 0, 0, 0, 7);
    }
    native("CLEAR_PED_LAST_DAMAGE_BONE", ped, 0, 0, 0, 0, 0, 0, 1);
}

extern "C" void luvhub_plugin_unload() {
    call = nullptr;
}
