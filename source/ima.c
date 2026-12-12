#include "ima.h"
#include <string.h>

static const int16_t step_tab[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552,
    1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
    12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
static const signed char idx_tab[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static inline void ima_step(int code, int *pred, int *idx)
{
    int step = step_tab[*idx];
    int diff = step >> 3;
    if (code & 1) diff += step >> 2;
    if (code & 2) diff += step >> 1;
    if (code & 4) diff += step;
    if (code & 8) diff = -diff;
    int p = *pred + diff;
    if (p > 32767) p = 32767;
    if (p < -32768) p = -32768;
    *pred = p;
    int i = *idx + idx_tab[code & 7];
    if (i < 0) i = 0;
    if (i > 88) i = 88;
    *idx = i;
}

static inline int ima_code(int sample, int pred, int idx)
{
    int step = step_tab[idx];
    int diff = sample - pred;
    int code = 0;
    if (diff < 0) { code = 8; diff = -diff; }
    if (diff >= step) { code |= 4; diff -= step; }
    step >>= 1;
    if (diff >= step) { code |= 2; diff -= step; }
    step >>= 1;
    if (diff >= step) code |= 1;
    return code;
}

void ima_encode_block(const int16_t *pcm, int frames, uint8_t *blk, int idx[2])
{
    int pred[2];
    int16_t first[2];
    for (int c = 0; c < 2; c++) {
        first[c] = frames > 0 ? pcm[c] : 0;
        pred[c] = first[c];
        blk[c * 4 + 0] = (uint8_t)(first[c] & 0xFF);
        blk[c * 4 + 1] = (uint8_t)((first[c] >> 8) & 0xFF);
        blk[c * 4 + 2] = (uint8_t)idx[c];
        blk[c * 4 + 3] = 0;
    }
    int last[2] = { first[0], first[1] };
    for (int g = 0; g < 255; g++) {
        for (int c = 0; c < 2; c++) {
            uint8_t *o = blk + 8 + g * 8 + c * 4;
            for (int b = 0; b < 4; b++) {
                uint8_t v = 0;
                for (int h = 0; h < 2; h++) {
                    int f = 1 + g * 8 + b * 2 + h;
                    int s = f < frames ? pcm[f * 2 + c] : last[c];
                    last[c] = s;
                    int code = ima_code(s, pred[c], idx[c]);
                    ima_step(code, &pred[c], &idx[c]);
                    v |= (uint8_t)(code << (4 * h));
                }
                o[b] = v;
            }
        }
    }
}

void ima_decode_block(const uint8_t *blk, int16_t *out)
{
    int pred[2], idx[2];
    for (int c = 0; c < 2; c++) {
        pred[c] = (int16_t)(blk[c * 4] | (blk[c * 4 + 1] << 8));
        idx[c] = blk[c * 4 + 2];
        if (idx[c] > 88) idx[c] = 88;
        out[c] = (int16_t)pred[c];
    }
    for (int g = 0; g < 255; g++) {
        for (int c = 0; c < 2; c++) {
            const uint8_t *in = blk + 8 + g * 8 + c * 4;
            for (int b = 0; b < 4; b++) {
                uint8_t v = in[b];
                for (int h = 0; h < 2; h++) {
                    ima_step((v >> (4 * h)) & 15, &pred[c], &idx[c]);
                    int f = 1 + g * 8 + b * 2 + h;
                    out[f * 2 + c] = (int16_t)pred[c];
                }
            }
        }
    }
}
