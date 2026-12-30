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
		model = TakeNextCarOfRating(vehclass);
		break;
	default:
		break;
	}
	return model;
}
