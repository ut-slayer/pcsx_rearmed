> **About this fork (`sdl3` branch)**
>
> This is a fork of [notaz/pcsx_rearmed](https://github.com/notaz/pcsx_rearmed)
> whose only purpose is to port the **standalone frontend to SDL3**. The
> emulation core, the dynarec and the GPU/SPU plugins are untouched. All credit
> for PCSX-ReARMed goes to its authors; for the official project, use upstream.
>
> What the SDL3 frontend covers:
> - video through `SDL_Renderer` (streaming RGB565 texture; runs on GLES2,
>   Wayland and KMSDRM), fullscreen toggle;
> - input through `SDL_Gamepad` with hotplug, rumble, and standard mappings
>   (`SDL_GAMECONTROLLERCONFIG_FILE` is honoured); Guide or Select+Start opens
>   the menu; the left stick also drives the d-pad by default;
> - audio through `SDL_AudioStream`;
> - portable mode: if a `.pcsx` directory sits next to the executable, the whole
>   profile (config, memory cards, save states, BIOS) is kept there.
>
> The SDL 1.2 frontend is still there and builds as before. The frontend library
> side of the port lives in [ut-slayer/libpicofe](https://github.com/ut-slayer/libpicofe)
> (`sdl3` branch), already referenced by `.gitmodules`.
>
> Build (Linux):
>
> ```
> git clone --recursive -b sdl3 https://github.com/ut-slayer/pcsx_rearmed
> cd pcsx_rearmed
> ./configure --enable-sdl3 --sound-drivers=sdl
> make
> ```
>
> Status: working. Tested on two aarch64 Linux handhelds (Cortex-A55,
> Mali GPUs, Wayland) and on x86-64 desktop Linux. Issues found in this
> fork should be reported here, not upstream.

PCSX-ReARMed - yet another PCSX fork
====================================

![CI (Linux)](https://github.com/notaz/pcsx_rearmed/workflows/CI%20(Linux)/badge.svg)

PCSX ReARMed is yet another PCSX fork based on the PCSX-Reloaded project,
which itself contains code from PCSX, PCSX-df and PCSX-Revolution. This
version was originally ARM architecture oriented (hence the name) with
its MIPS->ARM dynamic recompilation and assembly optimizations, but more
recently it targets other architectures too. A fork of this emulator was
used in [PS Classic](https://en.wikipedia.org/wiki/PlayStation_Classic)
(without any coordination or even notification).

## Features
* ARM/ARM64 dynamic recompiler by Ari64
* [lightrec](https://github.com/pcercuei/lightrec/) dynamic recompiler for other architectures
* NEON GPU by Exophase for ARM NEON and x86 SSE2+
* PCSX4ALL GPU by Una-i/senquack for other architectures
* heavily modified P.E.Op.S. SPU
* BIOS HLE emulation (most games run without proprietary BIOS)
* libretro support

