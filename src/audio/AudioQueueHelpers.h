#pragma once

#ifdef AUDIO_REFLECTIONS
bool8 TakeReflectionRequest(cAudioManager *manager);
#endif
void FindInActiveQueue(cAudioManager *manager, tSound &sample, bool8 *toProcess, uint8 i);
void LowerReleasingPriority(cAudioManager *manager, tSound &sample);
#ifdef ATTACH_RELEASING_SOUNDS_TO_ENTITIES
void FollowEntityWhileReleasing(cAudioManager *manager, tSound &sample);
#endif
#ifdef FIX_BUGS
void StartFadingOut(tSound &sample);
#endif
