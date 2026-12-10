/*
 * SDL2/SDL.h for the MS-DOS build of Baby Bounce Rescue -- the slice of the
 * SDL2 API the game uses, on top of SDL3.
 *
 * SDL3 runs on MS-DOS (DJGPP, 32-bit DPMI: VESA/VGA video, Sound Blaster,
 * keyboard, mouse, gameport); SDL2 does not. msdos/Makefile puts this folder
 * first on the include path, so the unchanged "#include <SDL2/SDL.h>" in the
 * game sources lands here and the SDL2 names map onto SDL3.
 *
 * Based on WarpNES's msdos/compat/SDL2/SDL.h (itself from SDLPoP-DOS), plus
 * the renderer, queued-audio and SDL2-style event pieces this game needs.
 */
#ifndef BB_SDL2_COMPAT_H
#define BB_SDL2_COMPAT_H

/* Our own SDL2 names below, not SDL3's "renamed" error markers. */
#define SDL_oldnames_h_
#include <SDL3/SDL.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------- basics */
#define SDL_TRUE  true
#define SDL_FALSE false
#define SDL_ENABLE  1
#define SDL_DISABLE 0
#define SDL_bool bool
#define SDL_INIT_GAMECONTROLLER SDL_INIT_GAMEPAD
#define SDL_INIT_TIMER 0

static inline int SDL2_rc(bool ok) { return ok ? 0 : -1; }
#define SDL_Init(f)            SDL2_rc(SDL_Init(f))
#define SDL_InitSubSystem(f)   SDL2_rc(SDL_InitSubSystem(f))

/* ---------------------------------------------------------------- I/O */
#define SDL_RWops            SDL_IOStream
#define SDL_RWFromConstMem   SDL_IOFromConstMem
#define SDL_FreeSurface      SDL_DestroySurface

/* ---------------------------------------------------------------- keys */
/* SDL3 renamed the letter keycodes to upper case. */
#define SDLK_a SDLK_A
#define SDLK_b SDLK_B
#define SDLK_c SDLK_C
#define SDLK_d SDLK_D
#define SDLK_e SDLK_E
#define SDLK_f SDLK_F
#define SDLK_g SDLK_G
#define SDLK_h SDLK_H
#define SDLK_i SDLK_I
#define SDLK_j SDLK_J
#define SDLK_k SDLK_K
#define SDLK_l SDLK_L
#define SDLK_m SDLK_M
#define SDLK_n SDLK_N
#define SDLK_o SDLK_O
#define SDLK_p SDLK_P
#define SDLK_q SDLK_Q
#define SDLK_r SDLK_R
#define SDLK_s SDLK_S
#define SDLK_t SDLK_T
#define SDLK_u SDLK_U
#define SDLK_v SDLK_V
#define SDLK_w SDLK_W
#define SDLK_x SDLK_X
#define SDLK_y SDLK_Y
#define SDLK_z SDLK_Z

/* ---------------------------------------------------------------- events */
/* SDL3's event structs differ from SDL2's (key.keysym.sym is key.key, mouse
 * coordinates are floats, ...), so SDL_Event here is an SDL2-shaped struct
 * with just the members the game reads; SDL2_PollEvent fills it in from the
 * real SDL3 event (with mouse coordinates already in the renderer's logical
 * 800x600 space, as SDL2's SDL_RenderSetLogicalSize gave them). */
#define SDL_QUIT            SDL_EVENT_QUIT
#define SDL_KEYDOWN         SDL_EVENT_KEY_DOWN
#define SDL_KEYUP           SDL_EVENT_KEY_UP
#define SDL_TEXTINPUT       SDL_EVENT_TEXT_INPUT
#define SDL_MOUSEMOTION     SDL_EVENT_MOUSE_MOTION
#define SDL_MOUSEBUTTONDOWN SDL_EVENT_MOUSE_BUTTON_DOWN
#define SDL_MOUSEBUTTONUP   SDL_EVENT_MOUSE_BUTTON_UP
#define SDL_JOYAXISMOTION   SDL_EVENT_JOYSTICK_AXIS_MOTION
#define SDL_JOYHATMOTION    SDL_EVENT_JOYSTICK_HAT_MOTION
#define SDL_JOYBUTTONDOWN   SDL_EVENT_JOYSTICK_BUTTON_DOWN
#define SDL_JOYBUTTONUP     SDL_EVENT_JOYSTICK_BUTTON_UP

typedef struct SDL2_Keysym { SDL_Scancode scancode; SDL_Keycode sym; Uint16 mod; } SDL2_Keysym;
typedef struct SDL2_Event {
	Uint32 type;
	struct { SDL2_Keysym keysym; Uint8 repeat; } key;
	struct { char text[32]; } text;
	struct { Uint8 button; Sint32 x, y; } button;
	struct { Sint32 x, y; } motion;
	struct { Uint8 which, axis; Sint16 value; } jaxis;
	struct { Uint8 which, hat, value; } jhat;
	struct { Uint8 which, button; } jbutton;
} SDL2_Event;
#define SDL_Event SDL2_Event

int SDL2_PollEvent(SDL2_Event* e);
#define SDL_PollEvent SDL2_PollEvent

void SDL2_StartTextInput(void);
void SDL2_StopTextInput(void);
#define SDL_StartTextInput SDL2_StartTextInput
#define SDL_StopTextInput  SDL2_StopTextInput

#define SDL_ShowCursor(on) ((on) ? SDL_ShowCursor() : SDL_HideCursor())

/* ---------------------------------------------------------------- joysticks */
static inline SDL_JoystickID SDL2_joystick_id(int index) {
	int n = 0;
	SDL_JoystickID* ids = SDL_GetJoysticks(&n);
	SDL_JoystickID id = (ids && index >= 0 && index < n) ? ids[index] : 0;
	SDL_free(ids);
	return id;
}
static inline int SDL_NumJoysticks(void) {
	int n = 0;
	SDL_JoystickID* ids = SDL_GetJoysticks(&n);
	SDL_free(ids);
	return n;
}
#define SDL_GameController         SDL_Gamepad
#define SDL_JoystickOpen(i)        SDL_OpenJoystick(SDL2_joystick_id(i))
#define SDL_JoystickClose          SDL_CloseJoystick
#define SDL_JoystickName           SDL_GetJoystickName

/* ---------------------------------------------------------------- window */
#define SDL_WINDOW_SHOWN              0
#define SDL_WINDOW_FULLSCREEN_DESKTOP SDL_WINDOW_FULLSCREEN
/* On DOS the window is the whole screen: a VESA mode as close to the asked
 * size as the card has (see sdl2_compat.c). */
SDL_Window* SDL2_CreateWindow(const char* title, int x, int y, int w, int h, Uint32 flags);
#define SDL_CreateWindow SDL2_CreateWindow
/* Already fullscreen; F11 does nothing. */
#define SDL_SetWindowFullscreen(w, f) ((void)(w), (void)(f), 0)

/* ---------------------------------------------------------------- renderer */
#define SDL_RENDERER_ACCELERATED  0
#define SDL_RENDERER_PRESENTVSYNC 0
SDL_Renderer* SDL2_CreateRenderer(SDL_Window* w, int index, Uint32 flags);
#define SDL_CreateRenderer SDL2_CreateRenderer
#define SDL_RenderSetLogicalSize(r, w, h) \
	SDL2_rc(SDL_SetRenderLogicalPresentation(r, w, h, SDL_LOGICAL_PRESENTATION_LETTERBOX))

static inline int SDL2_RenderFillRect(SDL_Renderer* r, const SDL_Rect* rect) {
	if (!rect) return SDL2_rc(SDL_RenderFillRect(r, NULL));
	SDL_FRect f = { (float)rect->x, (float)rect->y, (float)rect->w, (float)rect->h };
	return SDL2_rc(SDL_RenderFillRect(r, &f));
}
#define SDL_RenderFillRect(r, rect) SDL2_RenderFillRect(r, rect)

static inline int SDL2_RenderDrawLine(SDL_Renderer* r, int x1, int y1, int x2, int y2) {
	/* Every line the game draws is horizontal (circle spans): a 1-pixel-high
	 * rectangle is the same pixels and the software renderer's fast path. */
	if (y1 == y2) {
		int x = x1 < x2 ? x1 : x2;
		int w = (x1 < x2 ? x2 - x1 : x1 - x2) + 1;
		SDL_FRect f = { (float)x, (float)y1, (float)w, 1.0f };
		return SDL2_rc((SDL_RenderFillRect)(r, &f));
	}
	return SDL2_rc(SDL_RenderLine(r, (float)x1, (float)y1, (float)x2, (float)y2));
}
#define SDL_RenderDrawLine(r, x1, y1, x2, y2) SDL2_RenderDrawLine(r, x1, y1, x2, y2)

static inline int SDL2_RenderCopy(SDL_Renderer* r, SDL_Texture* t, const SDL_Rect* src, const SDL_Rect* dst) {
	SDL_FRect fs, fd;
	if (src) { fs.x = (float)src->x; fs.y = (float)src->y; fs.w = (float)src->w; fs.h = (float)src->h; }
	if (dst) { fd.x = (float)dst->x; fd.y = (float)dst->y; fd.w = (float)dst->w; fd.h = (float)dst->h; }
	return SDL2_rc(SDL_RenderTexture(r, t, src ? &fs : NULL, dst ? &fd : NULL));
}
#define SDL_RenderCopy SDL2_RenderCopy

/* ---------------------------------------------------------------- audio (SDL2 queued devices) */
#define AUDIO_U8     SDL_AUDIO_U8
#define AUDIO_S8     SDL_AUDIO_S8
#define AUDIO_S16SYS SDL_AUDIO_S16
#define AUDIO_S16LSB SDL_AUDIO_S16LE
typedef void (*SDL2_AudioCallback)(void* userdata, Uint8* stream, int len);
typedef struct SDL2_AudioSpec {
	int freq;
	SDL_AudioFormat format;
	Uint8 channels;
	Uint8 silence;
	Uint16 samples;
	Uint16 padding;
	Uint32 size;
	SDL2_AudioCallback callback;
	void* userdata;
} SDL2_AudioSpec;
#ifndef SDL2_COMPAT_IMPL
#define SDL_AudioSpec SDL2_AudioSpec
#endif

/* SDL2 device IDs (1, 2, ...) each backed by an SDL3 audio stream on the
 * default playback device; SDL3 mixes them, like separate SDL2 devices. */
SDL_AudioDeviceID SDL2_OpenAudioDevice(const char* device, int iscapture, const SDL2_AudioSpec* desired,
                                       SDL2_AudioSpec* obtained, int allowed_changes);
void   SDL2_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on);
int    SDL2_QueueAudio(SDL_AudioDeviceID dev, const void* data, Uint32 len);
Uint32 SDL2_GetQueuedAudioSize(SDL_AudioDeviceID dev);
void   SDL2_ClearQueuedAudio(SDL_AudioDeviceID dev);
void   SDL2_CloseAudioDevice(SDL_AudioDeviceID dev);
#define SDL_OpenAudioDevice    SDL2_OpenAudioDevice
#define SDL_PauseAudioDevice   SDL2_PauseAudioDevice
#define SDL_QueueAudio         SDL2_QueueAudio
#define SDL_GetQueuedAudioSize SDL2_GetQueuedAudioSize
#define SDL_ClearQueuedAudio   SDL2_ClearQueuedAudio
#define SDL_CloseAudioDevice   SDL2_CloseAudioDevice

#ifdef __cplusplus
}

/* DJGPP's libstdc++ is built without the C99 maths in namespace std. */
#include <math.h>
#include <cmath>
namespace std { using ::lround; using ::lroundf; }
#endif

#endif /* BB_SDL2_COMPAT_H */
