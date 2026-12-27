#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "CopPed.h"
#include "Cranes.h"
#include "EmergencyPed.h"
#include "General.h"
#include "Messages.h"
#include "PedRoutes.h"
#include "Pools.h"
#include "Population.h"
#include "Wanted.h"
#include "Weather.h"
#include "World.h"
#include "Zones.h"
#include "Script2SelectWeapon.h"

void
SelectWeaponOfPlayer(CPlayerPed *pPed)
{
	for (int i = 0; i < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; i++){
		if (pPed->m_weapons[i].m_eWeaponType == ScriptParams[1])
			pPed->m_nSelectedWepSlot = i;
	}
}

void
SelectWeaponOfPed(CPed *pPed)
{
	for (int i = 0; i < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; i++) {
		if (pPed->m_weapons[i].m_eWeaponType == ScriptParams[1])
			pPed->SetCurrentWeapon(i);
	}
}
