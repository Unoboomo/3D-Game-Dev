#ifndef __SOUND_H__
#define __SOUND_H__

/**
 * @brief initialize the internal management system for sounds, auto-cleaned up on program exit
 */
void sound_system_init();

/**
 * @brief plays a sound
 * @param sound_name the name of the sound to play
 */
void sound_play(const char* sound_name);

#endif