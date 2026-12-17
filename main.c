#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <psputility.h>
#include <pspnet.h>
#include <pspnet_inet.h>
#include <pspnet_apctl.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define PC_IP   "192.168.1.XXX"  /* Replace with your PC local IPv4 */
#define PC_PORT 8765

#define BUF_WIDTH  512
#define SCR_WIDTH  480
#define SCR_HEIGHT 272
#define PET_SIZE   148
#define POLL_INTERVAL_FRAMES 180  /* ~3 seconds at 60 FPS; lower to 60 for 1s polling */

PSP_MODULE_INFO("PSPDeskPet", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static int running = 1;
static unsigned int __attribute__((aligned(16))) gu_list[262144];

/* Compact 5x7 bitmap font for ASCII 32..126 */
static const unsigned char FONT5X7[95][5] = {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00},{0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},{0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},{0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7F,0x00},{0x04,0x02,0x01,0x02,0x04},{0x40,0x40,0x40,0x40,0x40},
    {0x00,0x01,0x02,0x04,0x00},{0x20,0x54,0x54,0x54,0x78},{0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},
    {0x38,0x44,0x44,0x48,0x7F},{0x38,0x54,0x54,0x54,0x18},{0x08,0x7E,0x09,0x01,0x02},{0x0C,0x52,0x52,0x52,0x3E},
    {0x7F,0x08,0x04,0x04,0x78},{0x00,0x44,0x7D,0x40,0x00},{0x20,0x40,0x44,0x3D,0x00},{0x7F,0x10,0x28,0x44,0x00},
    {0x00,0x41,0x7F,0x40,0x00},{0x7C,0x04,0x18,0x04,0x78},{0x7C,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},
    {0x7C,0x14,0x14,0x14,0x08},{0x08,0x14,0x14,0x18,0x7C},{0x7C,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3F,0x44,0x40,0x20},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},
    {0x44,0x28,0x10,0x28,0x44},{0x0C,0x50,0x50,0x50,0x3C},{0x44,0x64,0x54,0x4C,0x44},{0x00,0x08,0x36,0x41,0x00},
    {0x00,0x00,0x7F,0x00,0x00},{0x00,0x41,0x36,0x08,0x00},{0x10,0x08,0x08,0x10,0x08}
};

void draw_text(SDL_Renderer *ren, int x, int y, const char *str, int scale, Uint8 r, Uint8 g, Uint8 b) {
    SDL_SetRenderDrawColor(ren, r, g, b, 255);
    for (int i = 0; str[i] != '\0'; i++) {
        unsigned char c = (unsigned char)str[i];
        if (c < 32 || c > 126) c = '?';
        const unsigned char *glyph = FONT5X7[c - 32];
        for (int col = 0; col < 5; col++) {
            unsigned char bits = glyph[col];
            for (int row = 0; row < 7; row++) {
                if (bits & (1 << row)) {
                    SDL_Rect px = { x + col * scale, y + row * scale, scale, scale };
                    SDL_RenderFillRect(ren, &px);
                }
            }
        }
        x += 6 * scale;
    }
}

void draw_weather_icon(SDL_Renderer *ren, int x, int y, const char *weather) {
    if (strstr(weather, "Rain") || strstr(weather, "Drizzle") || strstr(weather, "Showers") || strstr(weather, "Storm")) {
        SDL_SetRenderDrawColor(ren, 190, 210, 235, 255);
        SDL_Rect c1 = { x + 2, y + 2, 8, 4 };
        SDL_Rect c2 = { x, y + 4, 12, 4 };
        SDL_RenderFillRect(ren, &c1);
        SDL_RenderFillRect(ren, &c2);
        SDL_SetRenderDrawColor(ren, 100, 180, 255, 255);
        SDL_Rect d1 = { x + 2, y + 10, 2, 3 };
        SDL_Rect d2 = { x + 8, y + 10, 2, 3 };
        SDL_RenderFillRect(ren, &d1);
        SDL_RenderFillRect(ren, &d2);
    } else if (strstr(weather, "Cloudy") || strstr(weather, "Fog")) {
        SDL_SetRenderDrawColor(ren, 210, 215, 225, 255);
        SDL_Rect c1 = { x + 2, y + 3, 8, 4 };
        SDL_Rect c2 = { x, y + 5, 12, 5 };
        SDL_RenderFillRect(ren, &c1);
        SDL_RenderFillRect(ren, &c2);
    } else {
        SDL_SetRenderDrawColor(ren, 255, 215, 90, 255);
        SDL_Rect core = { x + 3, y + 3, 6, 6 };
        SDL_RenderFillRect(ren, &core);
        SDL_Rect r1 = { x + 5, y, 2, 2 };
        SDL_Rect r2 = { x + 5, y + 10, 2, 2 };
        SDL_Rect r3 = { x, y + 5, 2, 2 };
        SDL_Rect r4 = { x + 10, y + 5, 2, 2 };
        SDL_RenderFillRect(ren, &r1);
        SDL_RenderFillRect(ren, &r2);
        SDL_RenderFillRect(ren, &r3);
        SDL_RenderFillRect(ren, &r4);
    }
}

void draw_chat_icon(SDL_Renderer *ren, int x, int y) {
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    SDL_Rect box = { x, y + 1, 10, 8 };
    SDL_Rect tail = { x + 2, y + 9, 3, 3 };
    SDL_RenderFillRect(ren, &box);
    SDL_RenderFillRect(ren, &tail);
}

int exit_callback(int arg1, int arg2, void *common) {
    running = 0;
    return 0;
}

int callback_thread(SceSize args, void *argp) {
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

void setup_callbacks(void) {
    int thid = sceKernelCreateThread("update_thread", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
}

void init_gu_for_dialog(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, gu_list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_WIDTH);
    sceGuDispBuffer(SCR_WIDTH, SCR_HEIGHT, (void *)0x88000, BUF_WIDTH);
    sceGuDepthBuffer((void *)0x110000, BUF_WIDTH);
    sceGuOffset(2048 - (SCR_WIDTH / 2), 2048 - (SCR_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCR_WIDTH, SCR_HEIGHT);
    sceGuScissor(0, 0, SCR_WIDTH, SCR_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

int connect_wifi_dialog(void) {
    sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON);
    sceUtilityLoadNetModule(PSP_NET_MODULE_INET);

    if (sceNetInit(128 * 1024, 42, 4 * 1024, 42, 4 * 1024) < 0) return -1;
    if (sceNetInetInit() < 0) return -1;
    if (sceNetApctlInit(0x8000, 48) < 0) return -1;

    init_gu_for_dialog();

    pspUtilityNetconfData data;
    memset(&data, 0, sizeof(data));
    data.base.size = sizeof(data);
    data.base.language = PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
    data.base.buttonSwap = PSP_UTILITY_ACCEPT_CROSS;
    data.base.graphicsThread = 17;
    data.base.accessThread = 19;
    data.base.fontThread = 18;
    data.base.soundThread = 16;
    data.action = PSP_NETCONF_ACTION_CONNECTAP;

    sceUtilityNetconfInitStart(&data);

    int done = 0;
    while (running && !done) {
        sceGuStart(GU_DIRECT, gu_list);
        sceGuClearColor(0xff1e1e1e);
        sceGuClear(GU_COLOR_BUFFER_BIT);
        sceGuFinish();
        sceGuSync(0, 0);

        switch (sceUtilityNetconfGetStatus()) {
            case PSP_UTILITY_DIALOG_VISIBLE:
                sceUtilityNetconfUpdate(1);
                break;
            case PSP_UTILITY_DIALOG_QUIT:
                sceUtilityNetconfShutdownStart();
                break;
            case PSP_UTILITY_DIALOG_NONE:
                done = 1;
                break;
            default:
                break;
        }

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();

    int state = 0;
    sceNetApctlGetState(&state);
    return (state == PSP_NET_APCTL_STATE_GOT_IP) ? 0 : -1;
}

void json_get_str(const char *json, const char *key, char *out, int max_len, const char *fallback) {
    char pattern[48];
    snprintf(pattern, sizeof(pattern), "\"%s\": \"", key);
    char *p = strstr(json, pattern);
    if (p) {
        p += strlen(pattern);
        char *end = strchr(p, '"');
        if (end) {
            int len = (int)(end - p);
            if (len >= max_len) len = max_len - 1;
            memcpy(out, p, len);
            out[len] = '\0';
            return;
        }
    }
    snprintf(out, max_len, "%s", fallback);
}

int json_get_int(const char *json, const char *key, int fallback) {
    char pattern[48];
    snprintf(pattern, sizeof(pattern), "\"%s\": ", key);
    char *p = strstr(json, pattern);
    if (p) {
        p += strlen(pattern);
        return atoi(p);
    }
    return fallback;
}

typedef struct {
    char state[32];
    char app[32];
    char weather[32];
    int discord;
} PetStatus;

void fetch_pet_status(PetStatus *st) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        snprintf(st->state, sizeof(st->state), "pc_unreachable");
        snprintf(st->app, sizeof(st->app), "Looking for PC...");
        return;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PC_PORT);
    inet_aton(PC_IP, &addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(sock);
        snprintf(st->state, sizeof(st->state), "pc_unreachable");
        snprintf(st->app, sizeof(st->app), "Looking for PC...");
        return;
    }

    const char *req = "GET / HTTP/1.0\r\nHost: deskpet\r\n\r\n";
    send(sock, req, strlen(req), 0);

    char resp[1024];
    int total = 0, n;
    while (total < (int)sizeof(resp) - 1 &&
           (n = recv(sock, resp + total, sizeof(resp) - 1 - total, 0)) > 0) {
        total += n;
    }
    resp[total] = '\0';
    close(sock);

    json_get_str(resp, "state", st->state, sizeof(st->state), "idle_awake");
    json_get_str(resp, "app", st->app, sizeof(st->app), "Desktop");
    json_get_str(resp, "weather", st->weather, sizeof(st->weather), "--F");
    st->discord = json_get_int(resp, "discord", 0);
}

void pick_sprite_and_pos(const char *state, int frame, int *sheet_idx, int *cell_idx, int *dst_x, int *dst_y) {
    int fast_toggle = (frame / 15) % 2;
    int slow_toggle = (frame / 40) % 2;

    if (strcmp(state, "gaming") == 0) {
        *cell_idx = 2;
        *sheet_idx = fast_toggle;
        *dst_x = 105;
        *dst_y = 110 + (fast_toggle ? -2 : 0);
    } else if (strcmp(state, "music") == 0) {
        *cell_idx = 3;
        *sheet_idx = fast_toggle;
        *dst_x = 166;
        *dst_y = 108 + (fast_toggle ? -4 : 0);
    } else if (strcmp(state, "coding") == 0 || strcmp(state, "browsing") == 0) {
        *cell_idx = 4;
        *sheet_idx = fast_toggle;
        *dst_x = 100;
        *dst_y = 112;
    } else if (strcmp(state, "art") == 0) {
        *cell_idx = 5;
        *sheet_idx = fast_toggle;
        *dst_x = 120;
        *dst_y = 110 + (fast_toggle ? -2 : 0);
    } else if (strcmp(state, "sleeping") == 0) {
        *cell_idx = 6;
        *sheet_idx = slow_toggle;
        *dst_x = 265;
        *dst_y = 116;
    } else if (strcmp(state, "pc_unreachable") == 0) {
        *cell_idx = 7;
        *sheet_idx = slow_toggle;
        *dst_x = 166;
        *dst_y = 110;
    } else {
        *cell_idx = ((frame % 180) > 165) ? 1 : 0;
        *sheet_idx = ((frame / 30) % 4 == 0) ? 1 : 0;
        *dst_x = 166;
        *dst_y = 110;
    }
}

void draw_hud(SDL_Renderer *ren, const PetStatus *st, int frame) {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    /* Top bar: Active app, Weather, Discord unread */
    SDL_Rect bar = { 8, 6, 464, 30 };
    SDL_SetRenderDrawColor(ren, 18, 20, 28, 205);
    SDL_RenderFillRect(ren, &bar);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 50);
    SDL_RenderDrawRect(ren, &bar);

    char app_label[20];
    snprintf(app_label, sizeof(app_label), "%.15s", st->app);
    draw_text(ren, 16, 14, app_label, 2, 245, 245, 245);

    int right_edge = 464;
    if (st->discord > 0) {
        char dc_label[12];
        snprintf(dc_label, sizeof(dc_label), "%d", st->discord);
        int text_w = (int)strlen(dc_label) * 12;
        int badge_w = 14 + text_w + 8;
        int badge_x = right_edge - badge_w;
        right_edge = badge_x - 12;

        Uint8 pulse = ((frame / 25) % 2) ? 255 : 200;
        SDL_Rect badge = { badge_x, 10, badge_w, 22 };
        SDL_SetRenderDrawColor(ren, 88, 101, 242, pulse);
        SDL_RenderFillRect(ren, &badge);
        draw_chat_icon(ren, badge_x + 4, 15);
        draw_text(ren, badge_x + 18, 14, dc_label, 2, 255, 255, 255);
    }

    char temp_short[12];
    sscanf(st->weather, "%11s", temp_short);
    int w_text_w = (int)strlen(temp_short) * 12;
    int wx = right_edge - w_text_w;
    draw_weather_icon(ren, wx - 18, 15, st->weather);
    draw_text(ren, wx, 14, temp_short, 2, 255, 215, 120);
}

int main(void) {
    setup_callbacks();
    connect_wifi_dialog();

    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        sceKernelExitGame();
        return 0;
    }
    IMG_Init(IMG_INIT_PNG);

    SDL_Window *win = SDL_CreateWindow("PSP Desk Pet",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        SCR_WIDTH, SCR_HEIGHT, SDL_WINDOW_FULLSCREEN);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    SDL_Texture *bg_tex = IMG_LoadTexture(ren, "bg.png");
    SDL_Texture *sheets[2];
    sheets[0] = IMG_LoadTexture(ren, "pet_sheet.png");
    sheets[1] = IMG_LoadTexture(ren, "pet_sheet_2.png");

    PetStatus status = { "idle_awake", "Connecting...", "--F", 0 };
    int frame = 0;

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
        }

        if (frame % POLL_INTERVAL_FRAMES == 0) {
            fetch_pet_status(&status);
        }

        int sheet_idx = 0, cell = 0, x = 166, y = 110;
        pick_sprite_and_pos(status.state, frame, &sheet_idx, &cell, &x, &y);

        SDL_Rect src = { (cell % 4) * 128, (cell / 4) * 128, 128, 128 };
        SDL_Rect dst = { x, y, PET_SIZE, PET_SIZE };

        SDL_RenderClear(ren);
        if (bg_tex) SDL_RenderCopy(ren, bg_tex, NULL, NULL);
        SDL_Texture *active_tex = sheets[sheet_idx] ? sheets[sheet_idx] : sheets[0];
        if (active_tex) SDL_RenderCopy(ren, active_tex, &src, &dst);
        draw_hud(ren, &status, frame);
        SDL_RenderPresent(ren);

        frame++;
    }

    if (sheets[0]) SDL_DestroyTexture(sheets[0]);
    if (sheets[1]) SDL_DestroyTexture(sheets[1]);
    if (bg_tex) SDL_DestroyTexture(bg_tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    IMG_Quit();
    SDL_Quit();

    sceNetApctlDisconnect();
    sceNetApctlTerm();
    sceNetInetTerm();
    sceNetTerm();
    sceKernelExitGame();
    return 0;
}