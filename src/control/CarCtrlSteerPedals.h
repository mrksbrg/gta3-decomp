#pragma once

struct CarPedals
{
	float accel;
	float brake;
	bool handbrake;
};

void EndTempActionWhenTimeIsOver(CVehicle* pVehicle);
void SetPedalsToReverse(CVehicle* pVehicle, float& accel, float& brake);
void EndWaitingWhenTimeIsOver(CVehicle* pVehicle);
void UseOnlyHandbrake(float& accel, float& brake, bool& handbrake);
void UseOnlyFullGas(float& accel, float& brake, bool& handbrake);
float FindSwerveToSideAndBack(CVehicle* pVehicle);
void ApplyPedalsAndHandbrake(CVehicle* pVehicle, const CarPedals& pedals);
