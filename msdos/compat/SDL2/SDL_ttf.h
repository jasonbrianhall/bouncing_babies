/*
 * SDL2/SDL_ttf.h for the MS-DOS build of Baby Bounce Rescue.
 *
 * SDL_ttf needs FreeType, which isn't built here; this is the handful of
 * SDL_ttf calls the game makes (open the embedded DejaVu font, render a line
 * of text to an ARGB surface), done with stb_truetype (msdos/stb/) in
 * ttf_compat.c. Glyphs are rasterized once per font and size, then cached.
 */
#ifndef BB_SDL2_TTF_COMPAT_H
#define BB_SDL2_TTF_COMPAT_H

#include "SDL.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TTF_Font TTF_Font;

int       TTF_Init(void);
void      TTF_Quit(void);
TTF_Font* TTF_OpenFontRW(SDL_IOStream* src, int freesrc, int ptsize);
void      TTF_CloseFont(TTF_Font* font);
SDL_Surface* TTF_RenderText_Blended(TTF_Font* font, const char* text, SDL_Color fg);
#define TTF_RenderUTF8_Blended TTF_RenderText_Blended
#define TTF_GetError SDL_GetError

#ifdef __cplusplus
}
#endif

#endif /* BB_SDL2_TTF_COMPAT_H */
