#pragma once

#ifdef GTA_SCENE_EDIT
void ProcessGetOutCommand(void);
void ProcessGetInCommand(void);
void ProcessDeleteActorCommand(void);
void ProcessKillCommand(void);
void ProcessDeleteVehicleCommand(void);
void ProcessMoveActorCommand(void);
void ProcessCameraTargetCommand(void);
void ProcessWaitCommand(void);
void ProcessPositionCameraCommand(void);
void ProcessGiveWeaponCommand(void);
void ChooseWhoFlees(void);
void PutNewActorInWorld(void);
void PutNewVehicleInWorld(void);
void ChooseCommand(void);
void PlaceNewVehicle(void);
void PlaceNewActor(void);
void PlaceGotoPosition(void);
void PlaceMovedVehicle(void);
void CancelFleeOnCircle(void);
#endif
