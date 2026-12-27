#include "common.h"

#include "AudioManager.h"
#include "Automobile.h"
#include "ModelIndices.h"
#include "Vehicle.h"
#include "sampman.h"
#include "AudioLogicVehicleShared.h"
#include "AudioLogicVehicleSettings.h"

bool8
cAudioManager::UsesSiren(uint32 model)
{
	switch (model) {
	case FIRETRUK:
	case AMBULAN:
	case FBICAR:
	case POLICE:
	case ENFORCER:
	case PREDATOR:
		return TRUE;
	default:
		return FALSE;
	}
}

bool8
cAudioManager::UsesSirenSwitching(uint32 model)
{
	switch (model) {
	case AMBULAN:
	case POLICE:
	case ENFORCER:
	case PREDATOR:
		return TRUE;
	default:
		return FALSE;
	}
}
