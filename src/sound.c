#include "simple_logger.h"

#include "gfc_audio.h"

#include "sound.h"

extern int __DEBUG;

typedef struct
{
	GFC_HashMap* sound_dict;
}SoundSystem;

static SoundSystem sound_system = { 0 };



void sound_system_close();

void sound_system_init()
{
	if (sound_system.sound_dict) {
		slog("cannot initialize sound system, already initialized");
		return;
	}

	sound_system.sound_dict = gfc_sound_pack_parse_file("defs/sounds.def");
	if (!sound_system.sound_dict) {
		slog("failed to load defs/sounds.def");
		return;
	}

	if (__DEBUG)slog("sound system initialized");
	atexit(sound_system_close);
}

void sound_system_close()
{
	if (sound_system.sound_dict)
	{
		gfc_sound_pack_free(sound_system.sound_dict);
	}
	memset(&sound_system, 0, sizeof(SoundSystem));
	if (__DEBUG)slog("sound system closed");
}

void sound_play(const char* sound_name)
{
	if (!sound_system.sound_dict)
	{
		slog("cannot play sound from empty sound dict");
		return;
	}
	if (!sound_name)
	{
		slog("cannot play sound with no name");
		return;
	}
	gfc_sound_pack_play(sound_system.sound_dict, sound_name, 0, 1, -1);
}