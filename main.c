#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include "pspcraft_survival.h"
#include "data_loader.h"

PSP_MODULE_INFO("pspcraft", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static int exit_callback(int arg1, int arg2, void *common) {
    sceKernelExitGame();
    return 0;
}

static int callback_thread(SceSize args, void *argp) {
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

int main(void) {
    int thid = sceKernelCreateThread("update_thread", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) {
        sceKernelStartThread(thid, 0, 0);
    }

    pspDebugScreenInit();
    pspDebugScreenPrintf("PSP-Minecraft-port-for-Gemini\n");

    PspSurvivalConfig surv_cfg;
    PspArmorConfig armor_cfg;
    PspItemDef items[ITEM_COUNT];
    float max_hp = 20.0f, max_air = 10.0f, max_hunger = 20.0f;
    float start_sat = 5.0f, sprint_min = 6.0f, regen_min = 18.0f, ex_cap = 4.0f;

    bool loaded = psp_load_all_data(
        "ms0:/PSP/GAME/PSPCRAFT/data",
        &surv_cfg, &armor_cfg, items,
        &max_hp, &max_air, &max_hunger, &start_sat, &sprint_min, &regen_min, &ex_cap
    );

    if (!loaded) {
        loaded = psp_load_all_data(
            "data",
            &surv_cfg, &armor_cfg, items,
            &max_hp, &max_air, &max_hunger, &start_sat, &sprint_min, &regen_min, &ex_cap
        );
    }

    pspDebugScreenPrintf("Data loaded: %s\n", loaded ? "OK" : "FALLBACK");

    PspSurvivalState state;
    psp_survival_init(&state, PSP_MODE_SURVIVAL);

    SceCtrlData pad;
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        psp_survival_update(&state, 1.0f / 60.0f);

        pspDebugScreenSetXY(0, 3);
        pspDebugScreenPrintf("HP max: %.1f  Hunger max: %.1f\n", max_hp, max_hunger);
        pspDebugScreenPrintf("Press HOME to exit.\n");

        sceDisplayWaitVblankStart();
    }

    return 0;
}
