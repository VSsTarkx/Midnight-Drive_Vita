a.txt
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/audioout.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/io/stat.h>
#include <psp2/rtc.h>
#include <vitaGL.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

/* Inclui a lógica principal do jogo (igual o banc.c faz) */
#include "core/game.c"

#define VITA_W 960
#define VITA_H 544

/* Posição da tela inferior (320x240) no canto inferior direito do Vita */
#define SUB_W 320
#define SUB_H 240
#define SUB_X (VITA_W - SUB_W - 16)
#define SUB_Y (VITA_H - SUB_H - 16)

struct Mesh {
    Vertex *v;
    int count;
};

static GLuint atlas_tex = 0;
static GLuint img_tex[64];
static int img_count = 0;
static int cur_screen = SCR_TOP_LEFT;
static bool is_3d_mode = false;

/* ---- Vídeo e vitaGL ---- */

void p_begin_frame(void) {
    glViewport(0, 0, VITA_W, VITA_H);
    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void p_end_frame(void) {
    vglSwapBuffers(GL_FALSE);
}

void p_target(int screen, uint32_t clear) {
    cur_screen = screen;
    if (screen == SCR_TOP_RIGHT) return; /* Ignora olho direito (3D estereoscópico do 3DS) */

    float r = (clear & 0xFF) / 255.0f;
    float g = ((clear >> 8) & 0xFF) / 255.0f;
    float b = ((clear >> 16) & 0xFF) / 255.0f;
    float a = ((clear >> 24) & 0xFF) / 255.0f;

    if (screen == SCR_TOP_LEFT) {
        glViewport(0, 0, VITA_W, VITA_H);
        if (clear) {
            glClearColor(r, g, b, a);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }
    } else if (screen == SCR_BOTTOM) {
        /* No OpenGL o Y=0 é embaixo, então invertemos o Y para desenhar no canto inferior direito */
        int gl_y = VITA_H - SUB_Y - SUB_H;
        glViewport(SUB_X, gl_y, SUB_W, SUB_H);
        glScissor(SUB_X, gl_y, SUB_W, SUB_H);
        glEnable(GL_SCISSOR_TEST);
        if (clear) {
            glClearColor(r, g, b, a);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }
        glDisable(GL_SCISSOR_TEST);
    }
}

void p_mode3d(float fovy, float znear, float zfar, float eye) {
    (void)eye;
    is_3d_mode = true;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)VITA_W / (float)VITA_H;
    float top = znear * tanf(fovy * 0.5f);
    float right = top * aspect;
    glFrustum(-right, right, -top, top, znear, zfar);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void p_fog(float start, float end, uint32_t color) {
    if (end <= start) {
        glDisable(GL_FOG);
        return;
    }
    float col[4] = {
        (color & 0xFF) / 255.0f,
        ((color >> 8) & 0xFF) / 255.0f,
        ((color >> 16) & 0xFF) / 255.0f,
        1.0f
    };
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, start);
    glFogf(GL_FOG_END, end);
    glFogfv(GL_FOG_COLOR, col);
}

void p_mode2d(void) {
    is_3d_mode = false;
    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    /* Mantém as coordenadas virtuais nativas do jogo (400x240 em cima, 320x240 embaixo) */
    if (cur_screen == SCR_BOTTOM) {
        glOrtho(0, 320, 240, 0, -1, 1);
    } else {
        glOrtho(0, 400, 240, 0, -1, 1);
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
}

void p_depth(bool test, bool write) {
    if (test) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
    glDepthMask(write ? GL_TRUE : GL_FALSE);
}

/* ---- Malhas e Desenho ---- */

Mesh *p_mesh_create(const Vertex *v, int count) {
    if (!v || count <= 0) return NULL;
    Mesh *m = (Mesh *)malloc(sizeof(Mesh));
    m->v = (Vertex *)malloc(count * sizeof(Vertex));
    memcpy(m->v, v, count * sizeof(Vertex));
    m->count = count;
    return m;
}

void p_mesh_free(Mesh *m) {
    if (!m) return;
    free(m->v);
    free(m);
}

static void apply_mat34(const Mat34 *mv) {
    if (!mv) {
        glLoadIdentity();
        return;
    }
    float mat[16] = {
        mv->m[0][0], mv->m[1][0], mv->m[2][0], 0.0f,
        mv->m[0][1], mv->m[1][1], mv->m[2][1], 0.0f,
        mv->m[0][2], mv->m[1][2], mv->m[2][2], 0.0f,
        mv->m[0][3], mv->m[1][3], mv->m[2][3], 1.0f
    };
    glLoadMatrixf(mat);
}

static void render_vertices(const Vertex *v, int count, uint32_t tint) {
    float tr = (tint & 0xFF) / 255.0f;
    float tg = ((tint >> 8) & 0xFF) / 255.0f;
    float tb = ((tint >> 16) & 0xFF) / 255.0f;
    float ta = ((tint >> 24) & 0xFF) / 255.0f;

    glBegin(GL_TRIANGLES);
    for (int i = 0; i < count; i++) {
        glColor4f((v[i].r / 255.0f) * tr,
                  (v[i].g / 255.0f) * tg,
                  (v[i].b / 255.0f) * tb,
                  (v[i].a / 255.0f) * ta);
        glTexCoord2f(v[i].u, v[i].v);
        glVertex3f(v[i].x, v[i].y, v[i].z);
    }
    glEnd();
}

void p_draw_mesh(const Mesh *m, int first, int count, const Mat34 *modelview, uint32_t tint) {
    if (!m || count <= 0 || first < 0 || first + count > m->count) return;
    glPushMatrix();
    apply_mat34(modelview);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
    render_vertices(&m->v[first], count, tint);
    glPopMatrix();
}

void p_draw_stream(const Vertex *v, int count, const Mat34 *modelview, uint32_t tint) {
    if (!v || count <= 0) return;
    glPushMatrix();
    apply_mat34(modelview);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
    render_vertices(v, count, tint);
    glPopMatrix();
}

/* ---- Texturas e Imagens 2D ---- */

void p_tex_set(const uint8_t *rgba, int w, int h) {
    if (!atlas_tex) glGenTextures(1, &atlas_tex);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

int p_img_create(const uint8_t *rgba, int w, int h) {
    if (img_count >= 64) return -1;
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    img_tex[img_count] = tex;
    return img_count++;
}

void p_img_draw(int img, float x, float y, float w, float h, uint32_t tint) {
    if (img < 0 || img >= img_count) return;
    glBindTexture(GL_TEXTURE_2D, img_tex[img]);
    glColor4ub(tint & 0xFF, (tint >> 8) & 0xFF, (tint >> 16) & 0xFF, (tint >> 24) & 0xFF);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(x, y);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(x + w, y);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(x + w, y + h);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(x, y + h);
    glEnd();
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
}

/* ---- Áudio (Stub funcional para compilar sem travar; rádio usa buffer circular) ---- */

static int16_t ring_buf[32768 * 2];
static volatile int ring_r = 0, ring_w = 0;
static float stream_vol = 1.0f;

bool p_audio_ok(void) { return true; }
void p_audio_engine(float pitch, float volume, int electric) { (void)pitch; (void)volume; (void)electric; }
void p_audio_skid(float volume) { (void)volume; }
void p_audio_beep(float freq, float seconds, float volume) { (void)freq; (void)seconds; (void)volume; }

bool p_stream_ok(void) { return true; }
int p_stream_space(void) {
    int used = (ring_w - ring_r) & 32767;
    return 32767 - used;
}
void p_stream_write(const int16_t *lr, int frames) {
    for (int i = 0; i < frames; i++) {
        int next = (ring_w + 1) & 32767;
        if (next == ring_r) break;
        ring_buf[ring_w * 2]     = (int16_t)(lr[i * 2] * stream_vol);
        ring_buf[ring_w * 2 + 1] = (int16_t)(lr[i * 2 + 1] * stream_vol);
        ring_w = next;
    }
}
void p_stream_rate(int hz) { (void)hz; }
void p_stream_volume(float v) { stream_vol = v; }
void p_stream_flush(void) { ring_r = ring_w = 0; }

/* ---- Sistema de Arquivos e Random ---- */

const char *p_save_dir(void) { return "ux0:data/MidnightDrive/"; }
const char *p_data_dir(void) { return "app0:romfs/"; }
const char *p_sd_root(void)  { return "ux0:"; }

uint32_t p_random_seed(void) {
    SceRtcTick tick;
    sceRtcGetCurrentTick(&tick);
    return (uint32_t)tick.tick;
}

/* ---- Loop Principal do PS Vita ---- */

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    sceIoMkdir("ux0:data/MidnightDrive", 0777);
    sceIoMkdir("ux0:data/MidnightDrive/musique", 0777);

    vglInit(0x800000); /* 8 MB de buffer de comandos */
    vglWaitVblankStart(GL_TRUE);

    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);

    game_init();

    uint32_t prev_held = 0;
    bool prev_touch = false;
    SceRtcTick last_tick;
    sceRtcGetCurrentTick(&last_tick);

    while (!G.quit) {
        SceCtrlData pad;
        sceCtrlPeekBufferPositive(0, &pad, 1);

        uint32_t held = 0;
        if (pad.buttons & SCE_CTRL_CROSS)    held |= K_A;
        if (pad.buttons & SCE_CTRL_CIRCLE)   held |= K_B;
        if (pad.buttons & SCE_CTRL_TRIANGLE) held |= K_X;
        if (pad.buttons & SCE_CTRL_SQUARE)   held |= K_Y;
        if (pad.buttons & SCE_CTRL_LTRIGGER) held |= K_L;
        if (pad.buttons & SCE_CTRL_RTRIGGER) held |= K_R;
        if (pad.buttons & SCE_CTRL_START)    held |= K_START;
if (pad.buttons & SCE_CTRL_SELECT)   held |= K_SELECT;
if (pad.buttons & SCE_CTRL_UP)       held |= K_UP;
if (pad.buttons & SCE_CTRL_DOWN)     held |= K_DOWN;
if (pad.buttons & SCE_CTRL_LEFT)     held |= K_LEFT;
if (pad.buttons & SCE_CTRL_RIGHT)    held |= K_RIGHT;
/* Analógico direito mapeado para C-Stick */
if (pad.ry < 64)  held |= K_CUP;
if (pad.ry > 192) held |= K_CDOWN;
if (pad.rx < 64)  held |= K_CLEFT;
if (pad.rx > 192) held |= K_CRIGHT;
Input in;
memset(&in, 0, sizeof(in));
in.held = held;
in.down = held & ~prev_held;
prev_held = held;
/* Analógico esquerdo (-1..1) com deadzone */
float sx = (pad.lx - 128) / 128.0f;
float sy = -(pad.ly - 128) / 128.0f;
in.stick_x = fabsf(sx) > 0.15f ? sx : 0.0f;
in.stick_y = fabsf(sy) > 0.15f ? sy : 0.0f;
/* Toque frontal mapeado para a janela da tela inferior /
SceTouchData touch;
sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1);
if (touch.reportNum > 0) {
int tx = touch.report[0].x / 2; / Coordenadas touch vão de 0..1919 /
int ty = touch.report[0].y / 2; / 0..1087 */
if (tx >= SUB_X && tx < SUB_X + SUB_W && ty >= SUB_Y && ty < SUB_Y + SUB_H) {
in.touch_held = true;
in.touch_down = !prev_touch;
in.tx = tx - SUB_X;
in.ty = ty - SUB_Y;
}
}
prev_touch = in.touch_held;
/* Delta time real */
SceRtcTick now;
sceRtcGetCurrentTick(&now);
float dt = (now.tick - last_tick.tick) / 1000000.0f;
last_tick = now;
if (dt <= 0.0f || dt > 0.1f) dt = 1.0f / 60.0f;
game_update(&in, dt);
game_render(0.0f);
}
game_exit();
vglEnd();
sceKernelExitProcess(0);
return 0;
}
