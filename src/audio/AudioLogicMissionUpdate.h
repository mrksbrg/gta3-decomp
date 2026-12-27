#pragma once

bool HasMissionAudio(cAudioManager *audio);
void PretendToPlayMissionAudio(cAudioManager *audio, uint8 &nFrames);
void UpdateMissionAudio(cAudioManager *audio, uint8 &nCheckPlayingDelay);
