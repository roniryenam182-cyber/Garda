#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspdebug.h>

PSP_MODULE_INFO("GardaArena", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define WORLD_W 480
#define HERO_HP 300
#define TOWER_HP 500
#define TOWER_X 390
#define TOWER_Y 136
#define TOWER_RANGE 90
#define HERO_RANGE 45

static int running = 1;
static u32 *draw;

static int exit_cb(int a, int b, void *c) { running = 0; return 0; }
static int cb_thread(SceSize args, void *argp) {
    int id = sceKernelCreateCallback("exit", exit_cb, NULL);
    sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();
    return 0;
}

static void rect(int x, int y, int w, int h, u32 c) {
    int i, j;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++)
            if (i >= 0 && i < 480 && j >= 0 && j < 272)
                draw[j * 512 + i] = c;
}

static int near_to(int ax, int ay, int bx, int by, int r) {
    int dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy <= r * r;
}

int main(void) {
    SceCtrlData pad;
    int hx = 60, hy = 136, hp = HERO_HP, tp = TOWER_HP;
    int atk_cd = 0, tow_cd = 0, buf = 0;

    int th = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0);
    if (th >= 0) sceKernelStartThread(th, 0, 0);

    pspDebugScreenInit();
    pspDebugScreenEnableBackColor(0);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    while (running) {
        int off = buf ? 0x88000 : 0;
        draw = (u32 *)(0x44000000 + off);
        sceCtrlReadBufferPositive(&pad, 1);

        if (hp > 0 && tp > 0) {
            int ax = pad.Lx - 128, ay = pad.Ly - 128;
            if (ax > 40 || (pad.Buttons & PSP_CTRL_RIGHT)) hx += 2;
            if (ax < -40 || (pad.Buttons & PSP_CTRL_LEFT)) hx -= 2;
            if (ay > 40 || (pad.Buttons & PSP_CTRL_DOWN)) hy += 2;
            if (ay < -40 || (pad.Buttons & PSP_CTRL_UP)) hy -= 2;
            if (hx < 10) hx = 10;
            if (hx > WORLD_W - 10) hx = WORLD_W - 10;
            if (hy < 80) hy = 80;
            if (hy > 192) hy = 192;

            if (atk_cd > 0) atk_cd--;
            if ((pad.Buttons & PSP_CTRL_SQUARE) && !atk_cd &&
                near_to(hx, hy, TOWER_X, TOWER_Y, HERO_RANGE)) {
                tp -= 20;
                atk_cd = 30;
            }

            if (tow_cd > 0) tow_cd--;
            if (!tow_cd && near_to(hx, hy, TOWER_X, TOWER_Y, TOWER_RANGE)) {
                hp -= 30;
                tow_cd = 60;
            }
        } else if (pad.Buttons & PSP_CTRL_START) {
            hx = 60; hy = 136; hp = HERO_HP; tp = TOWER_HP;
            atk_cd = tow_cd = 0;
        }

        int cam = hx - 240;
        if (cam < 0) cam = 0;
        if (cam > WORLD_W - 480) cam = WORLD_W - 480;

        rect(0, 0, 480, 272, 0xFF2E5A2E);              /* rumput */
        rect(0, 70, 480, 132, 0xFF5A8CA8);             /* jalur */
        /* batas jangkauan turret */
        rect(TOWER_X - TOWER_RANGE - cam, 70, 2, 132, 0xFF3030C0);

        /* markas sendiri */
        rect(8, 112, 24, 48, 0xFFA06020);
        rect(14, 104, 12, 8, 0xFFFFD080);
        if (tp > 0) {   /* menara musuh */
            rect(TOWER_X - 20, TOWER_Y + 14, 40, 12, 0xFF404040);
            rect(TOWER_X - 12, TOWER_Y - 22, 24, 36, 0xFF808080);
            rect(TOWER_X - 18, TOWER_Y - 34, 36, 12, 0xFF2020D0);
            rect(TOWER_X - 5, TOWER_Y - 14, 10, 10, 0xFF00FFFF);
            rect(TOWER_X - 25, TOWER_Y - 44, tp / 10, 6, 0xFF0000FF);
        }
        if (hp > 0) {   /* hero */
            rect(hx - 6, hy - 18, 12, 10, 0xFF90C8FF);   /* kepala */
            rect(hx - 8, hy - 8, 16, 16, 0xFFFF9020);    /* badan */
            rect(hx - 7, hy + 8, 5, 8, 0xFF402010);      /* kaki */
            rect(hx + 2, hy + 8, 5, 8, 0xFF402010);
            rect(hx + 10, hy - 16, 3, 22, 0xFFFFFFFF);   /* pedang */
            rect(hx - 15, hy - 27, hp / 10, 4, 0xFF00FF00);
        }
        if (atk_cd > 22)   /* efek pukulan */
            rect(TOWER_X - 6 - cam, TOWER_Y - 6, 12, 12, 0xFF00FFFF);
        if (tow_cd > 50)   /* efek tembakan */
            rect(hx - 4 - cam, hy - 4, 8, 8, 0xFF00A5FF);

        pspDebugScreenSetOffset(off);
        pspDebugScreenSetXY(1, 1);
        pspDebugScreenPrintf("HP KAMU %d      HP MENARA %d", hp > 0 ? hp : 0, tp > 0 ? tp : 0);
        pspDebugScreenSetXY(1, 4);
        pspDebugScreenPrintf("MISI: dekati menara merah, tahan KOTAK");
        pspDebugScreenSetXY(1, 31);
        pspDebugScreenPrintf("Analog: gerak   Kotak: serang");
        if (hp <= 0 || tp <= 0) {
            pspDebugScreenSetXY(20, 4);
            pspDebugScreenPrintf("%s - tekan START", tp <= 0 ? "MENANG" : "KALAH");
        }

        sceDisplayWaitVblankStart();
        sceDisplaySetFrameBuf(draw, 512, PSP_DISPLAY_PIXEL_FORMAT_8888,
                              PSP_DISPLAY_SETBUF_NEXTFRAME);
        buf = !buf;
    }
    sceKernelExitGame();
    return 0;
}
