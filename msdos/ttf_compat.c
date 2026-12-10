/*
 * The SDL_ttf calls Baby Bounce Rescue makes, with stb_truetype instead of
 * FreeType, for the MS-DOS build (see compat/SDL2/SDL_ttf.h).
 */
#include "compat/SDL2/SDL_ttf.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb/stb_truetype.h"

#define FIRST_CP 32
#define LAST_CP  126

typedef struct Glyph {
	unsigned char* bitmap;  /* 8-bit coverage, w*h */
	int w, h, xoff, yoff;
	int advance;            /* in pixels, rounded */
	int ready;
} Glyph;

struct TTF_Font {
	unsigned char* data;
	stbtt_fontinfo info;
	float scale;
	int ascent, height;
	Glyph glyphs[LAST_CP - FIRST_CP + 2];  /* the last slot is for anything outside ASCII */
};

int TTF_Init(void) { return 0; }
void TTF_Quit(void) {}

TTF_Font* TTF_OpenFontRW(SDL_IOStream* src, int freesrc, int ptsize)
{
	size_t size = 0;
	TTF_Font* font;
	int asc, desc, gap;
	if (!src) { SDL_SetError("TTF_OpenFontRW: no stream"); return NULL; }
	font = (TTF_Font*)SDL_calloc(1, sizeof(TTF_Font));
	if (!font) { if (freesrc) SDL_CloseIO(src); return NULL; }
	font->data = (unsigned char*)SDL_LoadFile_IO(src, &size, freesrc != 0);
	if (!font->data || !stbtt_InitFont(&font->info, font->data, stbtt_GetFontOffsetForIndex(font->data, 0))) {
		SDL_SetError("TTF_OpenFontRW: not a usable TrueType font");
		SDL_free(font->data);
		SDL_free(font);
		return NULL;
	}
	/* SDL_ttf: the point size is the em size in pixels (72 dpi). */
	font->scale = stbtt_ScaleForMappingEmToPixels(&font->info, (float)(ptsize > 0 ? ptsize : 1));
	stbtt_GetFontVMetrics(&font->info, &asc, &desc, &gap);
	font->ascent = (int)ceilf(asc * font->scale);
	font->height = font->ascent + (int)ceilf(-desc * font->scale);
	return font;
}

void TTF_CloseFont(TTF_Font* font)
{
	if (!font) return;
	for (size_t i = 0; i < sizeof(font->glyphs) / sizeof(font->glyphs[0]); ++i)
		if (font->glyphs[i].bitmap) stbtt_FreeBitmap(font->glyphs[i].bitmap, NULL);
	SDL_free(font->data);
	SDL_free(font);
}

static const Glyph* get_glyph(TTF_Font* font, int cp)
{
	int slot = (cp >= FIRST_CP && cp <= LAST_CP) ? cp - FIRST_CP : LAST_CP - FIRST_CP + 1;
	Glyph* g = &font->glyphs[slot];
	if (slot == LAST_CP - FIRST_CP + 1) cp = '?';
	if (!g->ready) {
		int adv, lsb;
		stbtt_GetCodepointHMetrics(&font->info, cp, &adv, &lsb);
		g->advance = (int)lroundf(adv * font->scale);
		g->bitmap = stbtt_GetCodepointBitmap(&font->info, font->scale, font->scale, cp,
		                                     &g->w, &g->h, &g->xoff, &g->yoff);
		g->ready = 1;
	}
	return g;
}

/* Next code point of a UTF-8 string (anything malformed counts as one byte). */
static int next_cp(const unsigned char** p)
{
	const unsigned char* s = *p;
	int cp = *s++;
	if (cp >= 0xC0 && cp < 0xE0 && (s[0] & 0xC0) == 0x80) { cp = ((cp & 0x1F) << 6) | (s[0] & 0x3F); s += 1; }
	else if (cp >= 0xE0 && cp < 0xF0 && (s[0] & 0xC0) == 0x80 && (s[1] & 0xC0) == 0x80) {
		cp = ((cp & 0x0F) << 12) | ((s[0] & 0x3F) << 6) | (s[1] & 0x3F); s += 2;
	}
	*p = s;
	return cp;
}

SDL_Surface* TTF_RenderText_Blended(TTF_Font* font, const char* text, SDL_Color fg)
{
	const unsigned char* p;
	int width = 0;
	SDL_Surface* surf;
	if (!font || !text) { SDL_SetError("TTF_RenderText_Blended: no font or text"); return NULL; }

	for (p = (const unsigned char*)text; *p;) width += get_glyph(font, next_cp(&p))->advance;
	if (width <= 0) { SDL_SetError("Text has zero width"); return NULL; }

	surf = SDL_CreateSurface(width, font->height, SDL_PIXELFORMAT_ARGB8888);
	if (!surf) return NULL;
	{
		/* Colour everywhere, coverage in alpha (as SDL_ttf's "blended"). */
		Uint32 rgb = ((Uint32)fg.r << 16) | ((Uint32)fg.g << 8) | fg.b;
		for (int y = 0; y < surf->h; ++y) {
			Uint32* row = (Uint32*)((Uint8*)surf->pixels + y * surf->pitch);
			for (int x = 0; x < surf->w; ++x) row[x] = rgb;
		}
	}
	{
		int pen = 0;
		for (p = (const unsigned char*)text; *p;) {
			const Glyph* g = get_glyph(font, next_cp(&p));
			for (int gy = 0; gy < g->h; ++gy) {
				int y = font->ascent + g->yoff + gy;
				Uint32* row;
				if (y < 0 || y >= surf->h) continue;
				row = (Uint32*)((Uint8*)surf->pixels + y * surf->pitch);
				for (int gx = 0; gx < g->w; ++gx) {
					int x = pen + g->xoff + gx;
					Uint32 a, old;
					if (x < 0 || x >= surf->w) continue;
					a = (Uint32)g->bitmap[gy * g->w + gx] * fg.a / 255;
					old = row[x] >> 24;
					if (a > old) row[x] = (row[x] & 0x00FFFFFF) | (a << 24);
				}
			}
			pen += g->advance;
		}
	}
	SDL_SetSurfaceBlendMode(surf, SDL_BLENDMODE_BLEND);
	return surf;
}
