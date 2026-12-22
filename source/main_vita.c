#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/audioout.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/stat.h>
#include <psp2/rtc.h>
#include <psp2/power.h>
#include <psp2/display.h>
#include <vitaGL.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#include <psp2/apputil.h>
#include <psp2/system_param.h>
#include "core/lang.h"
#include "core/game.c"
#include "core/font_data.h"

#define VITA_W 960
#define VITA_H 544
#define PERF_W 720
#define PERF_H 408

struct Mesh {
    Vertex *v;
    int count;
};

static GLuint atlas_tex = 0;
static GLuint font_tex = 0;
static GLuint img_tex[64];
static int img_count = 0;
static int cur_screen = SCR_TOP_LEFT;
static bool pip_bottom = true;

static int vita_perf_mode = 0; /* 0 = 60 FPS (720x408), 1 = 30 FPS (960x544) */
static GLuint fbo_3d = 0, fbo_tex = 0, fbo_depth = 0;
static bool in_3d_fbo = false;

static void ensure_3d_fbo(void) {
    if (fbo_3d) return;
    glGenTextures(1, &fbo_tex);
    glBindTexture(GL_TEXTURE_2D, fbo_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, PERF_W, PERF_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

    glGenRenderbuffers(1, &fbo_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, fbo_depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, PERF_W, PERF_H);

    glGenFramebuffers(1, &fbo_3d);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_3d);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbo_tex, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, fbo_depth);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
}

static void flush_3d_fbo(void) {
    if (!in_3d_fbo) return;
    in_3d_fbo = false;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, VITA_W, VITA_H);
    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, VITA_W, VITA_H, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, fbo_tex);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, 0.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex2f((float)VITA_W, 0.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex2f((float)VITA_W, (float)VITA_H);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, (float)VITA_H);
    glEnd();

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
}

void p_set_perf_mode(int mode) {
    vita_perf_mode = mode & 1;
}

void p_begin_frame(void) {
    in_3d_fbo = false;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, VITA_W, VITA_H);
    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void p_end_frame(void) {
    flush_3d_fbo();
    if (vita_perf_mode == 1) {
        sceDisplayWaitVblankStart();
    }
    vglSwapBuffers(GL_FALSE);
}

void p_target(int screen, uint32_t clear) {
    flush_3d_fbo();
    cur_screen = screen;
    if (screen == SCR_TOP_RIGHT) return;
    if (screen == SCR_BOTTOM && !pip_bottom) return;

    if (screen == SCR_BOTTOM) {
        int st = game_get_state();
        if (st == 0 || st == 1) {
            glViewport(260, 4, 440, 220);
        } else if (st == 2 || st == 3 || st == 5 || st == 6 || st == 7) {
            glViewport(640, 12, 308, 220);
        } else {
            glViewport(12, 12, 288, 216);
        }
    } else {
        glViewport(0, 0, VITA_W, VITA_H);
    }

    if (clear) {
        if (screen == SCR_BOTTOM) {
            glClear(GL_DEPTH_BUFFER_BIT);
        } else {
            float r = (clear & 0xFF) / 255.0f;
            float g = ((clear >> 8) & 0xFF) / 255.0f;
            float b = ((clear >> 16) & 0xFF) / 255.0f;
            float a = ((clear >> 24) & 0xFF) / 255.0f;
            glClearColor(r, g, b, a);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }
    }
}

void p_mode3d(float fovy, float znear, float zfar, float eye) {
    (void)eye;
    int rw = VITA_W, rh = VITA_H;
    if (vita_perf_mode == 0 && cur_screen == SCR_TOP_LEFT) {
        ensure_3d_fbo();
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_3d);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        rw = PERF_W;
        rh = PERF_H;
        in_3d_fbo = true;
    }
    glViewport(0, 0, rw, rh);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (cur_screen == SCR_BOTTOM) ? (4.0f / 3.0f) : ((float)rw / (float)rh);
    float top = znear * tanf(fovy * 0.0174532925f * 0.5f);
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

void p_fog(float start, float end, uint32_t col) {
    if (end <= start) {
        glDisable(GL_FOG);
        return;
    }
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, start);
    glFogf(GL_FOG_END, end);
    float c[4] = {
        (col & 0xFF) / 255.0f,
        ((col >> 8) & 0xFF) / 255.0f,
        ((col >> 16) & 0xFF) / 255.0f,
        1.0f
    };
    glFogfv(GL_FOG_COLOR, c);
}

void p_mode2d(void) {
    flush_3d_fbo();
    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    if (!font_tex) {
        uint8_t *rgba = (uint8_t *)malloc(FONT_ATLAS_W * FONT_ATLAS_H * 4);
        for (int i = 0; i < FONT_ATLAS_W * FONT_ATLAS_H; i++) {
            rgba[i * 4 + 0] = 255;
            rgba[i * 4 + 1] = 255;
            rgba[i * 4 + 2] = 255;
            rgba[i * 4 + 3] = font_atlas[i];
        }
        glGenTextures(1, &font_tex);
        glBindTexture(GL_TEXTURE_2D, font_tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, FONT_ATLAS_W, FONT_ATLAS_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        free(rgba);
    }

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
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
    glBindTexture(GL_TEXTURE_2D, font_tex);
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
void p_mirror_begin(int x, int y, int w, int h)
{
    /* Converte coordenadas logicas 400x240 para 960x544 do Vita (Y invertido no GL) */
    int vx = (x * 960) / 400;
    int vw = (w * 960) / 400;
    int vh = (h * 544) / 240;
    int vy = 544 - ((y * 544) / 240) - vh;

    glEnable(GL_SCISSOR_TEST);
    glScissor(vx, vy, vw, vh);
    glViewport(vx, vy, vw, vh);
    glClear(GL_DEPTH_BUFFER_BIT);
}

void p_mirror_end(void)
{
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, 960, 544);
}


void p_draw_mesh(const Mesh *m, int first, int count, const Mat34 *modelview, uint32_t tint) {
    if (!m || count <= 0 || first < 0 || first + count > m->count) return;
    if (cur_screen == SCR_TOP_RIGHT) return;
    if (cur_screen == SCR_BOTTOM && !pip_bottom) return;

    glPushMatrix();
    apply_mat34(modelview);
    glBindTexture(GL_TEXTURE_2D, atlas_tex);
    render_vertices(&m->v[first], count, tint);
    glPopMatrix();
}

void p_draw_stream(const Vertex *v, int count, const Mat34 *modelview, uint32_t tint) {
    if (!v || count <= 0) return;
    if (cur_screen == SCR_TOP_RIGHT) return;
    if (cur_screen == SCR_BOTTOM && !pip_bottom) return;

    glPushMatrix();
    apply_mat34(modelview);
    glBindTexture(GL_TEXTURE_2D, font_tex);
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
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

int p_img_create(const uint8_t *rgba, int w, int h) {
    if (img_count >= 64) return -1;
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    img_tex[img_count] = tex;
    return img_count++;
}

void p_img_draw(int img, float x, float y, float w, float h, uint32_t tint) {
    if (img < 0 || img >= img_count) return;
    if (cur_screen == SCR_TOP_RIGHT) return;
    if (cur_screen == SCR_BOTTOM && !pip_bottom) return;

    glBindTexture(GL_TEXTURE_2D, img_tex[img]);
    glColor4ub(tint & 0xFF, (tint >> 8) & 0xFF, (tint >> 16) & 0xFF, (tint >> 24) & 0xFF);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(x, y);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(x + w, y);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(x + w, y + h);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(x, y + h);
    glEnd();
    glBindTexture(GL_TEXTURE_2D, font_tex);}

static int16_t ring_buf[32768 * 2];
static volatile int ring_r = 0, ring_w = 0;
static float stream_vol = 1.0f;
static volatile bool audio_running = true;

static volatile float eng_pitch = 0.0f, eng_vol = 0.0f;
static volatile int eng_elec = 0;
static volatile float skid_vol = 0.0f;
static volatile float beep_freq = 0.0f, beep_vol = 0.0f;
static volatile int beep_samples = 0;

static int audio_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, 1024, 22050, SCE_AUDIO_OUT_MODE_STEREO);
    if (port < 0) return 0;
    int16_t out[1024 * 2];
    float eng_ph = 0.0f, beep_ph = 0.0f;
    uint32_t rng = 123456789u;

    while (audio_running) {
        for (int i = 0; i < 1024; i++) {
            int32_t l = 0, r = 0;
            if (ring_r != ring_w) {
                l += ring_buf[ring_r * 2];
                r += ring_buf[ring_r * 2 + 1];
                ring_r = (ring_r + 1) & 32767;
            }
            if (eng_vol > 0.01f && eng_pitch > 0.01f) {
                float hz = eng_elec ? (90.0f + eng_pitch * 260.0f) : (35.0f + eng_pitch * 115.0f);
                eng_ph += hz / 22050.0f;
                if (eng_ph >= 1.0f) eng_ph -= 1.0f;
                float s = eng_elec ? sinf(eng_ph * 6.28318f) : ((eng_ph < 0.5f ? 1.0f : -1.0f) * 0.6f + (eng_ph * 2.0f - 1.0f) * 0.4f);
                int32_t es = (int32_t)(s * eng_vol * 6500.0f);
                l += es; r += es;
            }
            if (skid_vol > 0.01f) {
                rng = rng * 1664525u + 1013904223u;
                float nz = ((int32_t)(rng >> 16) / 32768.0f);
                int32_t ss = (int32_t)(nz * skid_vol * 5000.0f);
                l += ss; r += ss;
            }
            if (beep_samples > 0) {
                beep_ph += beep_freq / 22050.0f;
                if (beep_ph >= 1.0f) beep_ph -= 1.0f;
                int32_t bs = (int32_t)(sinf(beep_ph * 6.28318f) * beep_vol * 9000.0f);
                l += bs; r += bs;
                beep_samples--;
            }
            if (l > 32767) l = 32767; if (l < -32768) l = -32768;
            if (r > 32767) r = 32767; if (r < -32768) r = -32768;
            out[i * 2] = (int16_t)l;
            out[i * 2 + 1] = (int16_t)r;
        }
        sceAudioOutOutput(port, out);
    }
    sceAudioOutReleasePort(port);
    return 0;
}

bool p_audio_ok(void) { return true; }
void p_audio_engine(float pitch, float volume, int electric) { eng_pitch = pitch; eng_vol = volume; eng_elec = electric; }
void p_audio_skid(float volume) { skid_vol = volume; }
void p_audio_beep(float freq, float seconds, float volume) { beep_freq = freq; beep_vol = volume; beep_samples = (int)(seconds * 22050.0f); }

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
    scePowerSetArmClockFrequency(444);
scePowerSetBusClockFrequency(222);
scePowerSetGpuClockFrequency(222);
scePowerSetGpuXbarClockFrequency(166);
vglWaitVblankStart(GL_TRUE);
sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
SceUID thid = sceKernelCreateThread("audio_thread", audio_thread, 0x10000100, 0x10000, 0, 0, NULL);
if (thid >= 0) sceKernelStartThread(thid, 0, NULL);
        SceAppUtilInitParam init_param;
    SceAppUtilBootParam boot_param;
    memset(&init_param, 0, sizeof(init_param));
    memset(&boot_param, 0, sizeof(boot_param));
    sceAppUtilInit(&init_param, &boot_param);

    int sys_lang = 0;
    sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG, &sys_lang);
    switch (sys_lang) {
        case SCE_SYSTEM_PARAM_LANG_PORTUGUESE_BR:
        case SCE_SYSTEM_PARAM_LANG_PORTUGUESE_PT:
            lang_set(LANG_PT);
            break;
        case SCE_SYSTEM_PARAM_LANG_SPANISH:
            lang_set(LANG_ES);
            break;
        case SCE_SYSTEM_PARAM_LANG_FRENCH:
            lang_set(LANG_FR);
            break;
        default:
            lang_set(LANG_EN);
            break;
    }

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
//if (pad.buttons & SCE_CTRL_SELECT)   held |= K_SELECT;
if (pad.buttons & SCE_CTRL_UP)       held |= K_UP;
if (pad.buttons & SCE_CTRL_DOWN)     held |= K_DOWN;
if (pad.buttons & SCE_CTRL_LEFT)     held |= K_LEFT;
if (pad.buttons & SCE_CTRL_RIGHT)    held |= K_RIGHT;

/* Analógico esquerdo: navega nos menus e vira o carro na corrida */
if (pad.lx < 85)  held |= K_LEFT;
if (pad.lx > 170) held |= K_RIGHT;
if (pad.ly < 85)  held |= K_UP;
if (pad.ly > 170) held |= K_DOWN;

        static int trava_radio = 0;
        if (pad.rx < 60 && !trava_radio) { held |= K_CLEFT; trava_radio = 1; }
        else if (pad.rx > 195 && !trava_radio) { held |= K_CRIGHT; trava_radio = 1; }
        else if (pad.rx >= 90 && pad.rx <= 165) { trava_radio = 0; }

        Input in;
        memset(&in, 0, sizeof(in));
        in.held = held;
        in.down = held & ~prev_held;
        prev_held = held;
        in.stick_x = (pad.lx - 128) / 128.0f;
        in.stick_y = -(pad.ly - 128) / 128.0f;

        SceTouchData touch;
        memset(&touch, 0, sizeof(touch));
        sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1);
        if (touch.reportNum > 0) {
            SceTouchReport *rep = &touch.report[0];
            in.touch_held = true;
            in.touch_down = !prev_touch;
            in.tx = ((rep->x - 1320) * 320) / 576;
            in.ty = ((rep->y - 624) * 240) / 432;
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

