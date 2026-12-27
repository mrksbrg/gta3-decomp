#pragma once

void ChooseFirstPersonWeaponMode(CCamera *cam, int16 &ReqMode);
void ChooseModeWhenAimingAtTarget(CCamera *cam, int16 &ReqMode, bool &PlaceForFixedWhenSniperFound);
void ChooseModeOfArrestedPlayer(CCamera *cam, int16 &ReqMode);
void ChangePedZoom(CCamera *cam);
