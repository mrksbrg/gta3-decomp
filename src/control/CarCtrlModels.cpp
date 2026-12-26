#include "common.h"

#include "CarCtrl.h"

#include "Gangs.h"
#include "General.h"
#include "ModelIndices.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Streaming.h"
#include "Zones.h"

static bool
IsModelMissing(int32 model)
{
	return model == -1 || !CStreaming::HasModelLoaded(model);
}

static void
ChooseGangModelByShares(CZoneInfo* pZone, int rnd, int* pClass, int32& model)
{
	if (rnd < pZone->gangThreshold[0])
		model = CCarCtrl::ChooseGangCarModel((*pClass = CCarCtrl::MAFIA) - CCarCtrl::MAFIA);
	else if (rnd < pZone->gangThreshold[1])
		model = CCarCtrl::ChooseGangCarModel((*pClass = CCarCtrl::TRIAD) - CCarCtrl::MAFIA);
	else if (rnd < pZone->gangThreshold[2])
		model = CCarCtrl::ChooseGangCarModel((*pClass = CCarCtrl::DIABLO) - CCarCtrl::MAFIA);
	else if (rnd < pZone->gangThreshold[3])
		model = CCarCtrl::ChooseGangCarModel((*pClass = CCarCtrl::YAKUZA) - CCarCtrl::MAFIA);
	else if (rnd < pZone->gangThreshold[4])
		model = CCarCtrl::ChooseGangCarModel((*pClass = CCarCtrl::YARDIE) - CCarCtrl::MAFIA);
	else if (rnd < pZone->gangThreshold[5])
		model = CCarCtrl::ChooseGangCarModel((*pClass = CCarCtrl::COLOMB) - CCarCtrl::MAFIA);
	else if (rnd < pZone->gangThreshold[6])
		model = CCarCtrl::ChooseGangCarModel((*pClass = CCarCtrl::NINES) - CCarCtrl::MAFIA);
	else if (rnd < pZone->gangThreshold[7])
		model = CCarCtrl::ChooseGangCarModel((*pClass = CCarCtrl::GANG8) - CCarCtrl::MAFIA);
	else if (rnd < pZone->gangThreshold[8])
		model = CCarCtrl::ChooseGangCarModel((*pClass = CCarCtrl::GANG9) - CCarCtrl::MAFIA);
	else
		model = CCarCtrl::ChooseCarModel((*pClass = CCarCtrl::TAXI));
}

static void
ChooseModelByShares(CZoneInfo* pZone, int* pClass, int32& model)
{
	int rnd = CGeneral::GetRandomNumberInRange(0, 1000);
	if (rnd < pZone->carThreshold[0])
		model = CCarCtrl::ChooseCarModel((*pClass = CCarCtrl::POOR));
	else if (rnd < pZone->carThreshold[1])
		model = CCarCtrl::ChooseCarModel((*pClass = CCarCtrl::RICH));
	else if (rnd < pZone->carThreshold[2])
		model = CCarCtrl::ChooseCarModel((*pClass = CCarCtrl::EXEC));
	else if (rnd < pZone->carThreshold[3])
		model = CCarCtrl::ChooseCarModel((*pClass = CCarCtrl::WORKER));
	else if (rnd < pZone->carThreshold[4])
		model = CCarCtrl::ChooseCarModel((*pClass = CCarCtrl::SPECIAL));
	else if (rnd < pZone->carThreshold[5])
		model = CCarCtrl::ChooseCarModel((*pClass = CCarCtrl::BIG));
	else if (rnd < pZone->copThreshold)
		*pClass = CCarCtrl::COPS, model = CCarCtrl::ChoosePoliceCarModel();
	else
		ChooseGangModelByShares(pZone, rnd, pClass, model);
}

int32
CCarCtrl::ChooseModel(CZoneInfo* pZone, CVector* pPos, int* pClass) {
	int32 model = -1;
	while (IsModelMissing(model)){
		ChooseModelByShares(pZone, pClass, model);
	}
	return model;
}

static void
AdvanceNextCarOfRating(int32 vehclass)
{
	int32 total = CCarCtrl::TotalNumOfCarsOfRating[vehclass];
	CCarCtrl::NextCarOfRating[vehclass] += CGeneral::GetRandomNumberInRange(1, total);
	while (CCarCtrl::NextCarOfRating[vehclass] >= total)
		CCarCtrl::NextCarOfRating[vehclass] -= total;
	//NextCarOfRating[vehclass] %= total;
	CCarCtrl::TotalNumOfCarsOfRating[vehclass] = total; /* why... */
}

static int32
TakeNextCarOfRating(int32 vehclass)
{
	int32 model;
	if (CCarCtrl::TotalNumOfCarsOfRating[vehclass] == 0)
		debug("ChooseCarModel : No cars of type %d have been declared\n", vehclass);
	model = CCarCtrl::CarArrays[vehclass][CCarCtrl::NextCarOfRating[vehclass]];
	AdvanceNextCarOfRating(vehclass);
	return model;
}

int32
CCarCtrl::ChooseCarModel(int32 vehclass)
{
	int32 model = -1;
	switch (vehclass) {
	case POOR:
	case RICH:
	case EXEC:
	case WORKER:
	case SPECIAL:
	case BIG:
	case TAXI:
	{
		model = TakeNextCarOfRating(vehclass);
	}
	default:
		break;
	}
	return model;
}

static bool
CanSendArmy(void)
{
	return FindPlayerPed()->m_pWanted->AreArmyRequired() &&
		CStreaming::HasModelLoaded(MI_RHINO) &&
		CStreaming::HasModelLoaded(MI_BARRACKS) &&
		CStreaming::HasModelLoaded(MI_ARMY);
}

static bool
CanSendSwat(void)
{
	return FindPlayerPed()->m_pWanted->AreSwatRequired() &&
		CStreaming::HasModelLoaded(MI_ENFORCER) &&
		CStreaming::HasModelLoaded(MI_POLICE);
}

static bool
CanSendFbi(void)
{
	return FindPlayerPed()->m_pWanted->AreFbiRequired() &&
		CStreaming::HasModelLoaded(MI_FBICAR) &&
		CStreaming::HasModelLoaded(MI_FBI);
}

static int32
ChooseSwatCarModel(void)
{
	return ((CGeneral::GetRandomNumber() & 0xF) == 0) ? MI_ENFORCER : MI_POLICE;
}

static int32
ChooseArmyCarModel(void)
{
	return CGeneral::GetRandomTrueFalse() ? MI_BARRACKS : MI_RHINO;
}

int32
CCarCtrl::ChoosePoliceCarModel(void)
{
	if (CanSendSwat())
		return ChooseSwatCarModel();
	if (CanSendFbi())
		return MI_FBICAR;
	if (CanSendArmy())
		return ChooseArmyCarModel();
	return MI_POLICE;
}

static bool
AreGangCarsLoaded(int32 gang)
{
	return CStreaming::HasModelLoaded(MI_GANG01 + 2 * gang) &&
		CStreaming::HasModelLoaded(MI_GANG02 + 2 * gang);
}

int32
CCarCtrl::ChooseGangCarModel(int32 gang)
{
	if (AreGangCarsLoaded(gang))
		return CGangs::GetGangVehicleModel(gang);
	return -1;
}

void
CCarCtrl::AddToCarArray(int32 id, int32 vehclass)
{
	CarArrays[vehclass][TotalNumOfCarsOfRating[vehclass]++] = id;
}
