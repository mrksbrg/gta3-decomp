#pragma once

void SetCollisionSample(cAudioManager *audio, uint32 sample);
void SetGlassSmashSample(cAudioManager *audio);
void SetShellOnHardGroundSample(cAudioManager *audio);
void SetShellOnSoftGroundSample(cAudioManager *audio);
uint8 SetShellRangeAndChooseVolume(cAudioManager *audio);
uint8 SetLightBreakSampleAndChooseVolume(cAudioManager *audio);
void SetGateClunkSample(cAudioManager *self, uint8 sound);
bool CanHearScriptObject(cAudioManager *audio, uint8 Vol);
