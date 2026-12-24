// Fizz Goes Boom: protótipo 1 para Xbox 360 (xsdk). Vista de cima, desenhada com os glifos da fonte do SDK.
// Analógico esquerdo: andar. A: BOOM. Back: sair.
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/present.h"
#include "xsdk/text.h"

#define TREES 60
#define CX 640.0f
#define CY 360.0f

static float fx, fy, angle, boom_x, boom_y, tx[TREES], ty[TREES];
static bool house[81], tree[TREES];
static uint8_t crater[18][32];
static int night = 1, timer, state, flash;

static float dist(float x, float y, float a, float b) { return hypotf(x - a, y - b); }

static void draw(float x, float y, int s, uint32_t argb, const char *text, int cells)
{
    xsdk_text_draw((int)x - 5 * s * cells, (int)y - 10 * s, s, argb, text);
}

static void respawn(void)
{
    const float a = (rand() % 628) / 100.0f;
    fx = CX + cosf(a) * 330;
    fy = CY + sinf(a) * 280;
}

static void new_night(void)
{
    memset(house, 0, sizeof house);
    memset(crater, 0, sizeof crater);
    for (int i = 0; i < TREES; i++) {
        do {
            tx[i] = 20 + rand() % 1240;
            ty[i] = 60 + rand() % 640;
        } while (dist(tx[i], ty[i], CX, CY) < 210);
        tree[i] = true;
    }
    timer = state = flash = 0;
    angle = 1.5f;
    respawn();
}

static void boom(void)
{
    const float r = 90, bx = CX + cosf(angle) * 140, by = CY + sinf(angle) * 140;
    boom_x = fx;
    boom_y = fy;
    flash = 24;
    for (int i = 0; i < 81; i++)
        if (dist(fx, fy, CX - 80 + i % 9 * 20, CY - 80 + i / 9 * 20) < r) house[i] = false;
    for (int i = 0; i < TREES; i++)
        if (dist(fx, fy, tx[i], ty[i]) < r) tree[i] = false;
    for (int y = 0; y < 18; y++)
        for (int x = 0; x < 32; x++)
            if (dist(fx, fy, x * 40 + 20, y * 40 + 20) < r) crater[y][x] = 1;
    if (dist(fx, fy, bx, by) < r)
        state = 1; // pegou o construtor
    else
        respawn();
}

static void update(const INPUT_GAMEPAD *pad, bool pressed)
{
    if (state) {
        if (pressed) {
            night = state == 1 ? night + 1 : 1;
            new_night();
        }
        return;
    }
    if (abs(pad->thumb_lx) > 8000) fx += pad->thumb_lx / 32767.0f * 4;
    if (abs(pad->thumb_ly) > 8000) fy -= pad->thumb_ly / 32767.0f * 4;
    fx = fminf(fmaxf(fx, 10), 1270);
    fy = fminf(fmaxf(fy, 50), 710);

    // O construtor foge para o outro lado da casa
    if (dist(fx, fy, CX + cosf(angle) * 140, CY + sinf(angle) * 140) < 170)
        angle += sinf(atan2f(CY - fy, CX - fx) - angle) > 0 ? 0.022f : -0.022f;
    else
        angle += 0.006f;

    if (++timer >= 46 - (night > 5 ? 5 : night) * 5) {
        int done = 0;
        bool placed = false;
        timer = 0;
        for (int i = 0; i < 81; i++) {
            if (!house[i] && !placed) house[i] = placed = true;
            done += house[i];
        }
        if (done == 81) state = 2; // casa pronta
    }
    if (pressed) boom();
}

static void render(void)
{
    char line[96];
    int done = 0;
    for (int y = 0; y < 18; y++)
        for (int x = 0; x < 32; x++)
            if (crater[y][x]) draw(x * 40 + 20, y * 40 + 20, 2, 0xFF5A3D26, "██", 2);
    for (int i = 0; i < TREES; i++)
        if (tree[i]) draw(tx[i], ty[i], 3, 0xFF3FA55F, "▲", 1);
    for (int i = 0; i < 81; i++) {
        const bool edge = i % 9 == 0 || i % 9 == 8 || i < 9 || i > 71;
        done += house[i];
        if (house[i]) draw(CX - 80 + i % 9 * 20, CY - 80 + i / 9 * 20, 1, edge ? 0xFF9AA0AA : 0xFFB98A52, "██", 2);
    }
    if (state != 1) {
        draw(CX + cosf(angle) * 140, CY + sinf(angle) * 140, 2, 0xFF4DB2FF, "█", 1);
    }
    draw(fx, fy, 4, 0xFFFF7B22, "●", 1);
    draw(fx, fy - 24, 2, 0xFFFFE066, "*", 1);
    if (flash) {
        const float r = 90 - flash * 2.5f;
        flash--;
        for (int k = 0; k < 16; k++)
            draw(boom_x + cosf(k * 0.3927f) * r, boom_y + sinf(k * 0.3927f) * r, 3, 0xFFFFC21F, "*", 1);
    }
    snprintf(line, sizeof line, "Noite %d   Casa %d%%   A: BOOM   Back: sair", night, done * 100 / 81);
    xsdk_text_draw(32, 24, 2, 0xFFFFFFFF, line);
    if (state)
        xsdk_text_draw(300, 620, 2, 0xFFFFE066,
                       state == 1 ? "BOOM! Você venceu. A: próxima noite" : "A casa ficou pronta! A: de novo");
}

int main(void)
{
    uint32_t width = 0, height = 0;
    if (!NT_SUCCESS(xsdk_gpu_open())) return 1;
    if (!NT_SUCCESS(xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &width, &height))) return 1;
    xsdk_text_open();
    new_night();

    bool was_a = false, rumbling = false;
    for (;;) {
        INPUT_STATE input = { 0 };
        if (XamInputGetState(0, 0, &input) != ERROR_SUCCESS) input = (INPUT_STATE){ 0 };
        if (input.gamepad.buttons & INPUT_GAMEPAD_BACK) break;

        const bool a = input.gamepad.buttons & INPUT_GAMEPAD_A;
        update(&input.gamepad, a && !was_a);
        was_a = a;

        const bool shake = flash > 10;
        if (shake != rumbling) {
            const INPUT_VIBRATION v = { shake ? 0xC000 : 0, shake ? 0xC000 : 0 };
            XamInputSetState(0, 0, &v);
            rumbling = shake;
        }

        uint32_t address;
        if (!NT_SUCCESS(xsdk_present_begin(&address, 5000))) break;
        xsdk_gpu_set_target(width, height);
        render();
        xsdk_gpu_resolve(address, width, height, 0xFF0F2A1C);
        xsdk_present_end();
    }

    const INPUT_VIBRATION off = { 0, 0 };
    XamInputSetState(0, 0, &off);
    xsdk_text_close();
    xsdk_present_close();
    xsdk_gpu_close();
    return 0;
}
