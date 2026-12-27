#ifndef WORLD_SOUND_H
#define WORLD_SOUND_H

#include "world_private.h"

#define MUSIC_WORDS 0x2000

extern s32 g_WorldPreviousMusic;

extern u32 g_WorldMusic[MUSIC_WORDS];
extern s32 g_WorldMusicTracks[NUM_WORLD_TRACKS];
extern s32 g_WorldMusicForced; // without it PlayMusicTrack only stores the track
extern s32 g_WorldMusicTrack;
extern s32 g_WorldAmbientSound;

void WorldInitMusicData(WorldDataHeader* file);
void WorldSetMusicForced(s32 on);
void PlayMusicTrack(s32 track);
void WorldPlayCurrentMusicTrack(void);
s32 WorldGetCurrentMusicTrack(void);
void WorldPlaySound(u32 sound);
void WorldStopSounds(void);
void WorldSetMusicVolume(u32 volume);
void WorldSlideSoundPitch(u32 time, s32 pitch);
void ToggleAmbientSound(s32 sound);

#endif
