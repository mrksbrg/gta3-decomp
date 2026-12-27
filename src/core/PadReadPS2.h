#pragma once

#ifdef GTA_PS2
void UpdateNoControllerMessage(CPad *controller, int16 state);
#endif
#ifdef GTA_PS2
void ReadDualShock(CControllerState &NewState, const unsigned char *rdata, unsigned short paddata, int rterm_id);
#endif
#ifdef GTA_PS2
void ChoosePhaseByController(CPad *controller, int16 id);
#endif
#ifdef GTA_PS2
void UpdateShake(CPad *controller, int16 pad);
#endif
#ifdef GTA_PS2
void FinishLockRequest(CPad *controller, int16 pad, int16 nextPhase);
#endif
#ifdef GTA_PS2
void AlignMotors(CPad *controller, int16 pad);
#endif
