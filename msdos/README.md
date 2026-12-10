Baby Bounce Rescue for MS-DOS
=============================

The same game as the Windows/Linux SDL version, built for MS-DOS as a 32-bit
protected-mode (DPMI) program on SDL3, whose DOS port provides the video
(VESA), the Sound Blaster, the keyboard, the mouse and a gameport joystick. Everything it needs to build
is in this folder.


Running it
----------

    C:\BBOUNCE> BBOUNCE.EXE
    C:\BBOUNCE> BBOUNCE.EXE > LOG.TXT     keep the messages (video mode)

The DPMI host (CWSDPMI) is built into the EXE; under Windows 9x or with
HDPMI32 loaded, that one is used instead.

Requirements:

  * 486DX or better; a Pentium is comfortable. In DOSBox, `cycles=max`.
  * 16 MB of RAM; 32 MB or more is better. The music is synthesized to
    about 15 MB of sound at startup. With less memory, CWSDPMI swaps to
    CWSDPMI.SWP on disk, which works but is slow.
  * A VESA BIOS (or UniVBE) with a hicolor (15/16/24/32-bit) mode. The game
    is drawn at 800x600; with that mode it fills the screen, otherwise it
    is scaled to the mode the card has.
  * Optional: Sound Blaster (1.x/2.0, Pro, 16) or compatible, with the BLASTER
    environment variable set (e.g. `SET BLASTER=A220 I7 D1 H5 T6`).
  * Optional: mouse (CuteMouse or any INT 33h driver), gameport joystick.

The first start renders the two music tracks through the built-in OPL3
synthesizer ("Preparing music..."): a minute or two on a fast machine or in
DOSBox, longer on a real Pentium. The result is cached in BOUNCING\ next to
BBOUNCE.EXE, so later starts take seconds. High scores and sound settings
are kept there too.

To pick the video mode, set BB_VIDEO to WIDTHxHEIGHTxBITS before starting:

    SET BB_VIDEO=640x480x16      less to draw (faster on slow machines)
    SET BB_VIDEO=800x600x32


Keys
----

    LEFT / RIGHT   move the stretcher between zones
    1 / 2 / 3      jump straight to a zone (UP = zone 2)
    ENTER          start / restart
    P              pause
    M / S          mute music / sound effects
    [ ]            music volume
    , .            sound volume
    N              next music track
    H              high scores (C there clears them)
    ESC            quit

A mouse click on a zone moves there; a joystick moves with its stick or hat,
and any button starts a game.


DOSBox
------

    [cpu]
    cycles=max
    [dosbox]
    machine=svga_s3
    memsize=32
    [sblaster]
    sbtype=sb16


Building
--------

Everything is in this folder; no CMake. The compiler is a DJGPP cross
compiler on the PATH (`i586-pc-msdosdjgpp-gcc`/`g++`; prebuilt ones:
https://github.com/andrewwutw/build-djgpp/releases) when there is one,
otherwise the `djfdyuruiry/djgpp` Docker image (pulled automatically). Force
either with `make DOCKER=1` / `make DOCKER=0`. Plus GNU make, and sh and xxd
for ../generate_midi_headers.sh, which embeds the music.

    cd msdos
    make           # SDL3 (into build/libSDL3.a), the game, bbounce.exe with CWSDPMI inside
    make run       # play it in DOSBox, this folder as C:
    make dist      # build/dist/BBOUNCE: the files to copy to a DOS machine
    make clean

`make msdos_original` makes a bbounce.exe that needs CWSDPMI.EXE (copied
next to it) or another DPMI host.

What is here:

  * SDL3/ -- SDL3 source (https://libsdl.org, commit 4ca1b1c) with its DOS
    port (tests, examples and the IDE project folders are left out), with
    small DOS fixes marked "SDLPoP-DOS" and "DOS fix" in the source: keyboard
    and Sound Blaster interrupt handlers not chained to the BIOS, the mouse
    polled at most 100 times a second, a time-stamp-counter clock that keeps
    running under hypervisors, steadier gameport readings, and Gravis
    GamePad Pro (GrIP) support (SET BB_GRIP=0 skips its probe at startup).
  * sdl3-config/ -- SDL_build_config.h and SDL_revision.h, which SDL's CMake
    would generate; made once for DJGPP.
  * cwsdpmi/ -- CWSDPMI r7 by Charles W. Sandmann (binaries, source and
    documentation), the DPMI host. CWSDSTUB.EXE is put in front of the program.
  * compat/SDL2/SDL.h and sdl2_compat.c -- the game is written for SDL2;
    SDL3 is the one that runs on DOS. compat/ is first on the include path,
    so `#include <SDL2/SDL.h>` gets the SDL2 names the game uses mapped onto
    SDL3: an SDL2-shaped SDL_Event, the renderer calls (SDL3's software
    renderer, drawing to the VESA screen), and SDL2's queued audio devices
    (each an SDL3 audio stream; SDL3 mixes them, so music and sound effects
    still play together).
  * compat/SDL2/SDL_ttf.h and ttf_compat.c -- SDL_ttf needs FreeType, so the
    few SDL_ttf calls the game makes are done with stb_truetype (stb/,
    public domain / MIT, https://github.com/nothings/stb) on the same
    embedded DejaVu Sans Bold font. Glyphs are rasterized once and cached.

The game source is shared with the other builds; the DOS differences are
under `#ifdef __DJGPP__`: SDL3's SDL_main.h, sound at 22050 Hz instead of
44100 (half the memory for the rendered music), a "Preparing music..."
screen, no F11 fullscreen hint, the MIDI renderer's temp file in %TEMP% and
no std::mutex (DJGPP has no threads).
