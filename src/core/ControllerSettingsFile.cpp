#define WITHDINPUT
#include "common.h"
#include "platform.h"
#include "crossplatform.h"
#include "ControllerConfig.h"
#include "Pad.h"
#include "FileMgr.h"
#include "Text.h"
#include "Font.h"
#include "Messages.h"
#include "Frontend.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Vehicle.h"
#include "World.h"
#include "ModelIndices.h"
#include "Camera.h"
#include "GenericGameStorage.h"

#ifdef GTA_PC_CONTROLS
void CControllerConfigManager::SaveSettings(int32 file)
{
	if (file)
	{
		for (int32 i = 0; i < MAX_CONTROLLERTYPES; i++)
		{
			for (int32 j = 0; j < MAX_CONTROLLERACTIONS; j++)
			{
				CFileMgr::Write(file, (char *)&ControlsManager.m_aSettings[j][i], sizeof(tControllerConfigBind));
			}
		}
	}
}
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static void
CheckForOldSettingsFile(int32 file, bool &skipVehicleFireWeapon)
{
	// HACK!
	// All of this is hacky as fuck.
	// We are checking the file size to read the .set file correctly.
	// But because .set file is opened in text mode we have to read
	// the WHOLE file to get the size we should be working with.
	// Joy, ain't it?
	char tempBuf[0x1000];
	size_t fileSize = 0, blockSize;
	do
	{
		blockSize = CFileMgr::Read(file, tempBuf, sizeof(tempBuf));
		fileSize += blockSize;
	} while (blockSize == sizeof(tempBuf));

	CFileMgr::Seek(file, 0, 0);

	if (fileSize == 0x671)
		skipVehicleFireWeapon = true;
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static void
SetDefaultVehicleFireWeapon(CControllerConfigManager *self)
{
	self->SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON, rsPADINS, KEYBOARD);
	self->SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON, rsLCTRL, OPTIONAL_EXTRA);
	if (self->m_bMouseAssociated)
		self->SetMouseButtonAssociatedWithAction(VEHICLE_FIREWEAPON, 1);
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static bool
IsSkippedAction(bool skipVehicleFireWeapon, int32 action)
{
	return skipVehicleFireWeapon && action == VEHICLE_FIREWEAPON;
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static void
SetVehicleFireWeaponIfSkipped(CControllerConfigManager *manager, bool skipVehicleFireWeapon)
{
	if (skipVehicleFireWeapon) {
		SetDefaultVehicleFireWeapon(manager);
	}
}
#endif

static void
ReadBinds(int32 file, bool skipVehicleFireWeapon)
{
	for (int32 i = 0; i < MAX_CONTROLLERTYPES; i++)
	{
		for (int32 j = 0; j < MAX_CONTROLLERACTIONS; j++)
		{
#ifdef BIND_VEHICLE_FIREWEAPON
			// Skip file read
			if (IsSkippedAction(skipVehicleFireWeapon, j))
				continue;
#endif
			CFileMgr::Read(file, (char *)&ControlsManager.m_aSettings[j][i], sizeof(CControllerConfigManager::tControllerConfigBind));
		}
	}
}

void CControllerConfigManager::LoadSettings(int32 file)
{
	bool bValid = true;

#ifdef BIND_VEHICLE_FIREWEAPON
	bool skipVehicleFireWeapon = false;
#endif

	if (file)
	{
		char buff[29];
		CFileMgr::Read(file, buff, sizeof(buff));

		if (!strncmp(buff, TopLineEmptyFile, sizeof(TopLineEmptyFile)-1))
			bValid = false;
		else {
			CFileMgr::Seek(file, 0, 0);
			
#ifdef BIND_VEHICLE_FIREWEAPON
			CheckForOldSettingsFile(file, skipVehicleFireWeapon);
#endif
		}
	}

	if (!bValid)
		return;

	ControlsManager.MakeControllerActionsBlank();

#ifdef BIND_VEHICLE_FIREWEAPON
	// Set the default settings of VEHICLE_FIREWEAPON
	SetVehicleFireWeaponIfSkipped(this, skipVehicleFireWeapon);
#endif

#ifdef BIND_VEHICLE_FIREWEAPON
	ReadBinds(file, skipVehicleFireWeapon);
#else
	ReadBinds(file, false);
#endif
}
#endif
