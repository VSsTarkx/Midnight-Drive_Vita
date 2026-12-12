#pragma once
#define FONT_ATLAS_W 512
#define FONT_ATLAS_H 512
#define FONT_COUNT 3
typedef struct { unsigned short cp, x, y, w, h; signed char left; unsigned char adv; } Glyph;
typedef struct { const Glyph *g; int count, line, ascent; } Font;
extern const unsigned char font_atlas[FONT_ATLAS_W*FONT_ATLAS_H];
extern const Font fonts[FONT_COUNT];
