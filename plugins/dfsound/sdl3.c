/* SDL3 Driver for P.E.Op.S Sound Plugin
 *
 * Based on the SDL 1.2 driver (sdl.c),
 * Copyright (c) 2010, Wei Mingzhi <whistler_wmz@users.sf.net>.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02111-1307 USA
 */

#include <stdio.h>
#include <SDL3/SDL.h>
#include "out.h"

// same amount the SDL 1.2 driver's ring buffer could hold:
// 22050 samples = 1/4 s of 44.1kHz stereo
#define MAX_QUEUED_BYTES	(22050 * 2)

static SDL_AudioStream *stream;

static int sdl_init(void) {
	SDL_AudioSpec spec;

	if (stream != NULL) return -1;

	if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
		return -1;

	spec.format = SDL_AUDIO_S16;
	spec.channels = 2;
	spec.freq = 44100;

	// small device buffer like the 1.2 driver had (512 samples);
	// the environment variable of the same name still wins
	SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");

	stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
			&spec, NULL, NULL);
	if (stream == NULL) {
		fprintf(stderr, "SDL_OpenAudioDeviceStream: %s\n", SDL_GetError());
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
		return -1;
	}

	SDL_ResumeAudioStreamDevice(stream);
	return 0;
}

static void sdl_finish(void) {
	if (stream == NULL) return;

	SDL_DestroyAudioStream(stream);
	stream = NULL;
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

static int sdl_busy(void) {
	if (stream == NULL) return 1;

	// busy while more than half of the allowed amount is queued
	return SDL_GetAudioStreamQueued(stream) >= MAX_QUEUED_BYTES / 2;
}

static void sdl_feed(void *pSound, int lBytes) {
	int left;

	if (stream == NULL) return;

	// drop what doesn't fit, like the 1.2 driver did
	left = MAX_QUEUED_BYTES - SDL_GetAudioStreamQueued(stream);
	if (lBytes > left)
		lBytes = left;
	lBytes &= ~3;
	if (lBytes <= 0)
		return;

	SDL_PutAudioStreamData(stream, pSound, lBytes);
}

void out_register_sdl(struct out_driver *drv)
{
	drv->name = "sdl3";
	drv->init = sdl_init;
	drv->finish = sdl_finish;
	drv->busy = sdl_busy;
	drv->feed = sdl_feed;
}
