#pragma once
#include <math.h>

#define PI_F 3.14159265f
typedef struct { float x, y, z; } V3;
typedef struct { float m[3][4]; } Mat34;

static inline V3 v3(float x, float y, float z) { V3 r = { x, y, z }; return r; }
static inline V3 vadd(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 vsub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 vmul(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static inline float vdot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 vcross(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float vlen(V3 a) { return sqrtf(vdot(a, a)); }
static inline V3 vnorm(V3 a) { float l = vlen(a); return l > 1e-6f ? vmul(a, 1.0f / l) : v3(0, 0, 0); }
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float wrap_angle(float a) { while (a > PI_F) a -= 2 * PI_F; while (a < -PI_F) a += 2 * PI_F; return a; }

static inline Mat34 m_identity(void) { Mat34 r = { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } } }; return r; }

static inline Mat34 m_mul(const Mat34 *a, const Mat34 *b)
{
    Mat34 r;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 4; j++)
            r.m[i][j] = a->m[i][0] * b->m[0][j] + a->m[i][1] * b->m[1][j] + a->m[i][2] * b->m[2][j];
        r.m[i][3] += a->m[i][3];
    }
    return r;
}

static inline V3 m_apply(const Mat34 *m, V3 p)
{
    return v3(m->m[0][0] * p.x + m->m[0][1] * p.y + m->m[0][2] * p.z + m->m[0][3],
              m->m[1][0] * p.x + m->m[1][1] * p.y + m->m[1][2] * p.z + m->m[1][3],
              m->m[2][0] * p.x + m->m[2][1] * p.y + m->m[2][2] * p.z + m->m[2][3]);
}

static inline Mat34 m_translate(float x, float y, float z) { Mat34 r = m_identity(); r.m[0][3] = x; r.m[1][3] = y; r.m[2][3] = z; return r; }
static inline Mat34 m_scale(float x, float y, float z) { Mat34 r = m_identity(); r.m[0][0] = x; r.m[1][1] = y; r.m[2][2] = z; return r; }
static inline Mat34 m_rot_y(float a) { Mat34 r = m_identity(); float c = cosf(a), s = sinf(a); r.m[0][0] = c; r.m[0][2] = s; r.m[2][0] = -s; r.m[2][2] = c; return r; }
static inline Mat34 m_rot_x(float a) { Mat34 r = m_identity(); float c = cosf(a), s = sinf(a); r.m[1][1] = c; r.m[1][2] = -s; r.m[2][1] = s; r.m[2][2] = c; return r; }
static inline Mat34 m_rot_z(float a) { Mat34 r = m_identity(); float c = cosf(a), s = sinf(a); r.m[0][0] = c; r.m[0][1] = -s; r.m[1][0] = s; r.m[1][1] = c; return r; }

/* matrice de vue (repère caméra : -Z devant) */
static inline Mat34 m_lookat(V3 eye, V3 at)
{
    V3 f = vnorm(vsub(at, eye));
    V3 s = vnorm(vcross(f, v3(0, 1, 0)));
    V3 u = vcross(s, f);
    Mat34 r = { { { s.x, s.y, s.z, -vdot(s, eye) }, { u.x, u.y, u.z, -vdot(u, eye) }, { -f.x, -f.y, -f.z, vdot(f, eye) } } };
    return r;
}
