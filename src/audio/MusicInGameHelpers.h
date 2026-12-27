#pragma once

#ifdef GTA_PC
bool IsSwitchingToMP3Player(cMusicManager *manager);
#endif
bool CanUseRadio(cMusicManager *manager);
void SetNextStation(cMusicManager *manager, bool8 &bRadioOff);
void TurnRadioOff(cMusicManager *manager, bool8 bRadioOff);
void StartRadioInCar(cMusicManager *manager);
bool IsAnnouncementServiced(cMusicManager *manager);
void ServiceTrackOrChangeChannel(cMusicManager *manager);
void RememberRadioOfCar(cMusicManager *manager);
void ChooseStationOnEntry(cMusicManager *manager);
void CrackleWhileRetuning();
void ChangeStationOnRequest();
void CountDownRetuning(cMusicManager *manager);
void SetRadioVolume(int8 &nFramesSinceCutsceneEnded);
#ifdef GTA_PC
void SwitchToMP3Player(cMusicManager *manager);
#endif
