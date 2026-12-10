/*
 * The SDL2 pieces of compat/SDL2/SDL.h that need code: the full-screen DOS
 * window, the software renderer, SDL2-style events and SDL2 queued audio
 * devices, all on SDL3.
 */
#define SDL2_COMPAT_IMPL
#include "compat/SDL2/SDL.h"
/* Here the names mean SDL3's own functions and types again. */
#undef SDL_Event
#undef SDL_PollEvent
#undef SDL_StartTextInput
#undef SDL_StopTextInput
#undef SDL_ShowCursor
#undef SDL_CreateWindow
#undef SDL_CreateRenderer
#undef SDL_RenderFillRect
#undef SDL_RenderDrawLine
#undef SDL_RenderCopy
#include <stdio.h>
#include <stdlib.h>

static SDL_Window* bb_window;
static SDL_Renderer* bb_renderer;

/* ---------------------------------------------------------------- window */
static int bpp_rank(SDL_PixelFormat f)
{
	switch (SDL_BITSPERPIXEL(f)) {
		case 16: return 4;  /* least to copy to the card, fast blending */
		case 32: return 3;
		case 15: return 2;
		case 24: return 1;
		default: return 0;
	}
}

/* The video mode: BB_VIDEO=WIDTHxHEIGHTxBITS if set; otherwise the game's own
 * size (800x600) if the card has it, else the smallest hicolor mode that
 * holds it, else the biggest one there is (the picture is scaled to fit). */
static const SDL_DisplayMode* pick_mode(int want_w, int want_h)
{
	static SDL_DisplayMode chosen;
	int count = 0, env_w = 0, env_h = 0, env_bpp = 0;
	SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(SDL_GetPrimaryDisplay(), &count);
	const SDL_DisplayMode* best = NULL;
	long best_score = -1;
	const char* env = getenv("BB_VIDEO");
	if (!modes || count == 0) { SDL_free(modes); return NULL; }
	if (env && *env && sscanf(env, "%dx%dx%d", &env_w, &env_h, &env_bpp) >= 2) {
		want_w = env_w;
		want_h = env_h;
	}
	for (int i = 0; i < count; ++i) {
		const SDL_DisplayMode* m = modes[i];
		long score;
		if (SDL_ISPIXELFORMAT_INDEXED(m->format)) continue; /* the software renderer needs hicolor */
		if (m->w < 320 || m->h < 200) continue;
		if (m->w == want_w && m->h == want_h) score = 3000000;
		else if (m->w >= want_w && m->h >= want_h) score = 2000000 - ((long)m->w * m->h) / 16;
		else score = 1000000 + ((long)m->w * m->h) / 16;
		if (env_bpp) score += (SDL_BITSPERPIXEL(m->format) == env_bpp) ? 10 : 0;
		else score += bpp_rank(m->format);
		if (score > best_score) { best_score = score; best = m; }
	}
	if (best) chosen = *best;
	SDL_free(modes);
	return best ? &chosen : NULL;
}

SDL_Window* SDL2_CreateWindow(const char* title, int x, int y, int w, int h, Uint32 flags)
{
	(void)x; (void)y; (void)flags;
	const SDL_DisplayMode* mode = pick_mode(w, h);
	if (!mode) {
		fprintf(stderr, "No VESA hicolor (15/16/24/32-bit) video mode found.\n"
		                "Baby Bounce Rescue needs a VESA BIOS (or UniVBE).\n");
		return NULL;
	}
	bb_window = SDL_CreateWindow(title, mode->w, mode->h, SDL_WINDOW_FULLSCREEN);
	if (!bb_window) return NULL;
	SDL_SetWindowFullscreenMode(bb_window, mode);
	SDL_SyncWindow(bb_window);
	printf("Video: %dx%d, %d bits\n", mode->w, mode->h, SDL_BITSPERPIXEL(mode->format));
	return bb_window;
}

/* ---------------------------------------------------------------- renderer */
SDL_Renderer* SDL2_CreateRenderer(SDL_Window* w, int index, Uint32 flags)
{
	(void)index; (void)flags;
	bb_renderer = SDL_CreateRenderer(w, SDL_SOFTWARE_RENDERER);
	if (!bb_renderer) bb_renderer = SDL_CreateRenderer(w, NULL);
	return bb_renderer;
}

/* ---------------------------------------------------------------- events */
int SDL2_PollEvent(SDL2_Event* out)
{
	SDL_Event e;
	if (!SDL_PollEvent(&e)) return 0;
	if (bb_renderer) SDL_ConvertEventToRenderCoordinates(bb_renderer, &e);
	memset(out, 0, sizeof(*out));
	out->type = e.type;
	switch (e.type) {
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
			out->key.keysym.sym = e.key.key;
			out->key.keysym.scancode = e.key.scancode;
			out->key.keysym.mod = e.key.mod;
			out->key.repeat = e.key.repeat;
			break;
		case SDL_EVENT_TEXT_INPUT:
			if (e.text.text) SDL_strlcpy(out->text.text, e.text.text, sizeof(out->text.text));
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
			out->button.button = e.button.button;
			out->button.x = (Sint32)e.button.x;
			out->button.y = (Sint32)e.button.y;
			break;
		case SDL_EVENT_MOUSE_MOTION:
			out->motion.x = (Sint32)e.motion.x;
			out->motion.y = (Sint32)e.motion.y;
			break;
		case SDL_EVENT_JOYSTICK_AXIS_MOTION:
			out->jaxis.which = (Uint8)e.jaxis.which;
			out->jaxis.axis = e.jaxis.axis;
			out->jaxis.value = e.jaxis.value;
			break;
		case SDL_EVENT_JOYSTICK_HAT_MOTION:
			out->jhat.which = (Uint8)e.jhat.which;
			out->jhat.hat = e.jhat.hat;
			out->jhat.value = e.jhat.value;
			break;
		case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
		case SDL_EVENT_JOYSTICK_BUTTON_UP:
			out->jbutton.which = (Uint8)e.jbutton.which;
			out->jbutton.button = e.jbutton.button;
			break;
	}
	return 1;
}

void SDL2_StartTextInput(void) { if (bb_window) SDL_StartTextInput(bb_window); }
void SDL2_StopTextInput(void)  { if (bb_window) SDL_StopTextInput(bb_window); }

/* ---------------------------------------------------------------- queued audio */
#define MAX_DEVS 8
static SDL_AudioStream* devs[MAX_DEVS + 1];   /* index = SDL2 device ID; 0 is "none" */

static SDL_AudioStream* dev_stream(SDL_AudioDeviceID id)
{
	return (id >= 1 && id <= MAX_DEVS) ? devs[id] : NULL;
}

SDL_AudioDeviceID SDL2_OpenAudioDevice(const char* device, int iscapture, const SDL2_AudioSpec* desired,
                                       SDL2_AudioSpec* obtained, int allowed_changes)
{
	(void)device; (void)allowed_changes;
	if (iscapture || !desired) return 0;
	if (!SDL_WasInit(SDL_INIT_AUDIO) && !(SDL_InitSubSystem)(SDL_INIT_AUDIO)) return 0;
	SDL_AudioDeviceID id = 0;
	for (SDL_AudioDeviceID i = 1; i <= MAX_DEVS; ++i)
		if (!devs[i]) { id = i; break; }
	if (!id) return 0;

	SDL_AudioSpec spec;
	spec.format = desired->format;
	spec.channels = desired->channels;
	spec.freq = desired->freq;
	/* Opened paused, as SDL2 devices were. */
	SDL_AudioStream* s = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
	if (!s) {
		fprintf(stderr, "Audio: %s\n", SDL_GetError());
		return 0;
	}
	devs[id] = s;
	if (obtained) {
		*obtained = *desired;
		obtained->silence = desired->format == SDL_AUDIO_U8 ? 0x80 : 0;
		if (!obtained->samples) obtained->samples = 1024;
		obtained->size = obtained->samples * desired->channels * SDL_AUDIO_BYTESIZE(desired->format);
	}
	return id;
}

void SDL2_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on)
{
	SDL_AudioStream* s = dev_stream(dev);
	if (!s) return;
	if (pause_on) SDL_PauseAudioStreamDevice(s);
	else SDL_ResumeAudioStreamDevice(s);
}

int SDL2_QueueAudio(SDL_AudioDeviceID dev, const void* data, Uint32 len)
{
	SDL_AudioStream* s = dev_stream(dev);
	if (!s) return -1;
	return SDL2_rc(SDL_PutAudioStreamData(s, data, (int)len));
}

Uint32 SDL2_GetQueuedAudioSize(SDL_AudioDeviceID dev)
{
	SDL_AudioStream* s = dev_stream(dev);
	int n = s ? SDL_GetAudioStreamQueued(s) : 0;
	return n > 0 ? (Uint32)n : 0;
}

void SDL2_ClearQueuedAudio(SDL_AudioDeviceID dev)
{
	SDL_AudioStream* s = dev_stream(dev);
	if (s) SDL_ClearAudioStream(s);
}

void SDL2_CloseAudioDevice(SDL_AudioDeviceID dev)
{
	SDL_AudioStream* s = dev_stream(dev);
	if (!s) return;
	SDL_DestroyAudioStream(s);
	devs[dev] = NULL;
}
