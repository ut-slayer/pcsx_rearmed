> **Fork note (`sdl3` branch):** this is a work-in-progress fork of
> [notaz/pcsx_rearmed](https://github.com/notaz/pcsx_rearmed). The goal is to port
> the standalone frontend from SDL 1.2 to **SDL3** (video, input/gamepads and
> audio), for Linux handhelds running Wayland (AurealNix). The emulation core
> is untouched. The frontend library is ported in
> [ut-slayer/libpicofe](https://github.com/ut-slayer/libpicofe) (`sdl3` branch).
> All credit for PCSX-ReARMed goes to its authors; for the official project use
> upstream.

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

