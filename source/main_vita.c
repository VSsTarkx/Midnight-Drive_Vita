#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/audioout.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/stat.h>
#include <psp2/rtc.h>
#include <vitaGL.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#include "core/game.c"

#define VITA_W 960
#define VITA_H 544

struct Mesh {
    Vertex *v;
    int count;
};

static GLuint atlas_tex = 0;
static GLuint img_tex[64];
static int img_count = 0;
static int cur_screen = SCR_TOP_LEFT;
static bool show_bottom_overlay = false;

void p_begin_frame(void) {
    glViewport(0, 0, VITA_W, VITA_H);
    glClearColor(0.04f, 0.04f, 0.07f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void p_end_frame(void) {
    vglSwapBuffers(GL_FALSE);
}

void p_target(int screen, uint32_t clear) {
    cur_screen = screen;
    if (screen == SCR_TOP_RIGHT) return;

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
        if (!show_bottom_overlay) return;
        int w = 480, h = 360;
        int x = (VITA_W - w) / 2;
        int y = (VITA_H - h) / 2;
        glViewport(x, y, w, h);
        glScissor(x, y, w, h);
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
    if (cur_screen == SCR_TOP_RIGHT) return;
    if (cur_screen == SCR_BOTTOM && !show_bottom_overlay) return;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)VITA_W / (float)VITA_H;
    float top = znear * tanf(fovy * 0.5f);
    float right = top * aspect;
    glFrustum(-right, right, -top, top, znear, zfar);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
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
    if (cur_screen == SCR_TOP_RIGHT) return;
    if (cur_screen == SCR_BOTTOM && !show_bottom_overlay) return;

    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    if (cur_screen == SCR_BOTTOM) {
        glOrtho(0.0, 320.0, 240.0, 0.0, -1.0, 1.0);
    } else {
        glOrtho(0.0, 400.0, 240.0, 0.0, -1.0, 1.0);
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
    if (cur_screen == SCR_TOP_RIGHT) return;
    if (cur_screen == SCR_BOTTOM && !show_bottom_overlay) return;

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
    if (cur_screen == SCR_TOP_RIGHT || (cur_screen == SCR_BOTTOM && !show_bottom_overlay)) return;
    glPushMatrix();
    apply_mat34(modelview);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
    render_vertices(&m->v[first], count, tint);
    glPopMatrix();
}

void p_draw_stream(const Vertex *v, int count, const Mat34 *modelview, uint32_t tint) {
    if (!v || count <= 0) return;
    if (cur_screen == SCR_TOP_RIGHT || (cur_screen == SCR_BOTTOM && !show_bottom_overlay)) return;
    glPushMatrix();
    apply_mat34(modelview);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
    render_vertices(v, count, tint);
    glPopMatrix();
}

void p_tex_set(const uint8_t *rgba, int w, int h) {
    if (!atlas_tex) glGenTextures(1, &atlas_tex);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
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
    if (cur_screen == SCR_TOP_RIGHT || (cur_screen == SCR_BOTTOM && !show_bottom_overlay)) return;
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

/* --- Áudio Real PS Vita (sceAudioOut) --- */
#define RING_MASK 32767
static int16_t ring_buf[32768 * 2];
static volatile int ring_r = 0, ring_w = 0;
static float stream_vol = 1.0f;
static volatile bool audio_running = true;

static int audio_thread_func(SceSize args, void *argp) {
    (void)args; (void)argp;
    int port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, 1024, 22050, SCE_AUDIO_OUT_MODE_STEREO);
    if (port < 0) return 0;
    int16_t out[1024 * 2];
    while (audio_running) {
        for (int i = 0; i < 1024; i++) {
            if (ring_r != ring_w) {
                out[i * 2]     = ring_buf[ring_r * 2];
                out[i * 2 + 1] = ring_buf[ring_r * 2 + 1];
                ring_r = (ring_r + 1) & RING_MASK;
            } else {
                out[i * 2] = 0;
                out[i * 2 + 1] = 0;
            }
        }
        sceAudioOutOutput(port, out);
    }
    sceAudioOutReleasePort(port);
    return 0;
}

bool p_audio_ok(void) { return true; }
void p_audio_engine(float pitch, float volume, int electric) { (void)pitch; (void)volume; (void)electric; }
void p_audio_skid(float volume) { (void)volume; }
void p_audio_beep(float freq, float seconds, float volume) { (void)freq; (void)seconds; (void)volume; }

bool p_stream_ok(void) { return true; }
int p_stream_space(void) {
    int used = (ring_w - ring_r) & RING_MASK;
    return RING_MASK - used;
}
void p_stream_write(const int16_t *lr, int frames) {
    for (int i = 0; i < frames; i++) {
        int next = (ring_w + 1) & RING_MASK;
        if (next == ring_r) break;
        ring_buf[ring_w * 2]     = (int16_t)(lr[i * 2] * stream_vol);
        ring_buf[ring_w * 2 + 1] = (int16_t)(lr[i * 2 + 1] * stream_vol);
        ring_w = next;
    }
}
void p_stream_rate(int hz) { (void)hz; }
void p_stream_volume(float v) { stream_vol = v; }
void p_stream_flush(void) { ring_r = ring_w = 0; }

const char *p_save_dir(void) { return "ux0:data/MidnightDrive/"; }
const char *p_data_dir(void) { return "app0:romfs/"; }
const char *p_sd_root(void)  { return "ux0:"; }

uint32_t p_random_seed(void) {
    SceRtcTick tick;
    sceRtcGetCurrentTick(&tick);
    return (uint32_t)tick.tick;
}

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    sceIoMkdir("ux0:data/MidnightDrive", 0777);
    sceIoMkdir("ux0:data/MidnightDrive/musique", 0777);

    vglInit(0x800000);
    vglWaitVblankStart(GL_TRUE);

SceUID audio_thid = sceKernelCreateThread("md_audio", audio_thread_func, 0x10000100, 0x10000, 0, 0, NULL);
if (audio_thid >= 0) sceKernelStartThread(audio_thid, 0, NULL);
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
if (pad.ry < 64)  held |= K_CUP;
if (pad.ry > 192) held |= K_CDOWN;
if (pad.rx < 64)  held |= K_CLEFT;
if (pad.rx > 192) held |= K_CRIGHT;
uint32_t down = held & ~prev_held;
if (down & K_SELECT) {
show_bottom_overlay = !show_bottom_overlay;
}
Input in;
memset(&in, 0, sizeof(in));
in.held = held;
in.down = down;
prev_held = held;
float sx = (pad.lx - 128) / 128.0f;
float sy = -(pad.ly - 128) / 128.0f;
in.stick_x = fabsf(sx) > 0.15f ? sx : 0.0f;
in.stick_y = fabsf(sy) > 0.15f ? sy : 0.0f;
SceTouchData touch;
sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1);
if (touch.reportNum > 0) {
SceTouchReport *rep = touch.report;
int tx = rep->x / 2;
int ty = rep->y / 2;
int w = 480, h = 360;
int ox = (VITA_W - w) / 2;
int oy = (VITA_H - h) / 2;
if (show_bottom_overlay && tx >= ox && tx < ox + w && ty >= oy && ty < oy + h) {
in.touch_held = true;
in.touch_down = !prev_touch;
in.tx = (tx - ox) * 320 / w;
in.ty = (ty - oy) * 240 / h;
}
}
prev_touch = in.touch_held;
SceRtcTick now;
sceRtcGetCurrentTick(&now);
float dt = (now.tick - last_tick.tick) / 1000000.0f;
last_tick = now;
if (dt <= 0.0f || dt > 0.1f) dt = 1.0f / 60.0f;
game_update(&in, dt);
game_render(0.0f);
}
audio_running = false;
game_exit();
sceKernelExitProcess(0);
return 0;
}
