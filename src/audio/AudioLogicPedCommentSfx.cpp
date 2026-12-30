#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "Camera.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Ped.h"
#include "World.h"
#include "sampman.h"
#include "PedCommentQueue.h"

typedef uint32 (cAudioManager::*GetSfxFunction)(uint16 sound);
typedef uint32 (cAudioManager::*GetSfxOfModelFunction)(uint16 sound, uint32 model);

struct tVoiceOfModel
{
	int16 model;
	GetSfxFunction getSfx;
};

// A voice that sounds different for each model that has it
struct tVoiceForModels
{
	int16 model;
	GetSfxOfModelFunction getSfx;
};

static const tVoiceOfModel aVoicesOfModels[] = {
	{ MI_COP, &cAudioManager::GetCopTalkSfx },
	{ MI_SWAT, &cAudioManager::GetSwatTalkSfx },
	{ MI_FBI, &cAudioManager::GetFBITalkSfx },
	{ MI_ARMY, &cAudioManager::GetArmyTalkSfx },
	{ MI_MEDIC, &cAudioManager::GetMedicTalkSfx },
	{ MI_FIREMAN, &cAudioManager::GetFiremanTalkSfx },
	{ MI_MALE01, &cAudioManager::GetNormalMaleTalkSfx },
	{ MI_TAXI_D, &cAudioManager::GetAsianTaxiDriverTalkSfx },
	{ MI_PIMP, &cAudioManager::GetPimpTalkSfx },
	{ MI_GANG01, &cAudioManager::GetMafiaTalkSfx },
	{ MI_GANG02, &cAudioManager::GetMafiaTalkSfx },
	{ MI_GANG03, &cAudioManager::GetTriadTalkSfx },
	{ MI_GANG04, &cAudioManager::GetTriadTalkSfx },
	{ MI_GANG05, &cAudioManager::GetDiabloTalkSfx },
	{ MI_GANG06, &cAudioManager::GetDiabloTalkSfx },
	{ MI_GANG07, &cAudioManager::GetYakuzaTalkSfx },
	{ MI_GANG08, &cAudioManager::GetYakuzaTalkSfx },
	{ MI_GANG09, &cAudioManager::GetYardieTalkSfx },
	{ MI_GANG10, &cAudioManager::GetYardieTalkSfx },
	{ MI_GANG11, &cAudioManager::GetColumbianTalkSfx },
	{ MI_GANG12, &cAudioManager::GetColumbianTalkSfx },
	{ MI_GANG13, &cAudioManager::GetHoodTalkSfx },
	{ MI_GANG14, &cAudioManager::GetHoodTalkSfx },
	{ MI_CRIMINAL01, &cAudioManager::GetBlackCriminalTalkSfx },
	{ MI_CRIMINAL02, &cAudioManager::GetWhiteCriminalTalkSfx },
	{ MI_MALE02, &cAudioManager::GetCasualMaleOldTalkSfx },
	{ MI_FATMALE01, &cAudioManager::GetWhiteFatMaleTalkSfx },
	{ MI_FATMALE02, &cAudioManager::GetBlackFatMaleTalkSfx },
	{ MI_FEMALE01, &cAudioManager::GetBlackCasualFemaleTalkSfx },
	{ MI_FEMALE02, &cAudioManager::GetWhiteCasualFemaleTalkSfx },
	{ MI_CAS_WOM, &cAudioManager::GetWhiteCasualFemaleTalkSfx },
	{ MI_FEMALE03, &cAudioManager::GetFemaleNo3TalkSfx },
	{ MI_FATFEMALE01, &cAudioManager::GetBlackFatFemaleTalkSfx },
	{ MI_FATFEMALE02, &cAudioManager::GetWhiteFatFemaleTalkSfx },
	{ MI_PROSTITUTE, &cAudioManager::GetBlackFemaleProstituteTalkSfx },
	{ MI_PROSTITUTE2, &cAudioManager::GetWhiteFemaleProstituteTalkSfx },
	{ MI_P_WOM1, &cAudioManager::GetBlackProjectFemaleOldTalkSfx },
	{ MI_P_WOM2, &cAudioManager::GetBlackProjectFemaleYoungTalkSfx },
	{ MI_CT_MAN1, &cAudioManager::GetChinatownMaleOldTalkSfx },
	{ MI_CT_MAN2, &cAudioManager::GetChinatownMaleYoungTalkSfx },
	{ MI_CT_WOM1, &cAudioManager::GetChinatownFemaleOldTalkSfx },
	{ MI_CT_WOM2, &cAudioManager::GetChinatownFemaleYoungTalkSfx },
	{ MI_LI_MAN1, &cAudioManager::GetLittleItalyMaleTalkSfx },
	{ MI_LI_MAN2, &cAudioManager::GetLittleItalyMaleTalkSfx },
	{ MI_LI_WOM1, &cAudioManager::GetLittleItalyFemaleOldTalkSfx },
	{ MI_LI_WOM2, &cAudioManager::GetLittleItalyFemaleYoungTalkSfx },
	{ MI_DOCKER1, &cAudioManager::GetWhiteDockerMaleTalkSfx },
	{ MI_DOCKER2, &cAudioManager::GetBlackDockerMaleTalkSfx },
	{ MI_SCUM_MAN, &cAudioManager::GetScumMaleTalkSfx },
	{ MI_SCUM_WOM, &cAudioManager::GetScumFemaleTalkSfx },
	{ MI_WORKER1, &cAudioManager::GetWhiteWorkerMaleTalkSfx },
	{ MI_WORKER2, &cAudioManager::GetBlackWorkerMaleTalkSfx },
	{ MI_B_MAN2, &cAudioManager::GetBusinessMaleOldTalkSfx },
	{ MI_B_WOM3, &cAudioManager::GetBlackBusinessFemaleTalkSfx },
	{ MI_MOD_MAN, &cAudioManager::GetSupermodelMaleTalkSfx },
	{ MI_MOD_WOM, &cAudioManager::GetSupermodelFemaleTalkSfx },
	{ MI_ST_MAN, &cAudioManager::GetStewardMaleTalkSfx },
	{ MI_ST_WOM, &cAudioManager::GetStewardFemaleTalkSfx },
	{ MI_FAN_WOM, &cAudioManager::GetFanFemaleTalkSfx },
	{ MI_HOS_MAN, &cAudioManager::GetHospitalMaleTalkSfx },
	{ MI_HOS_WOM, &cAudioManager::GetHospitalFemaleTalkSfx },
	{ MI_CONST1, &cAudioManager::GetWhiteConstructionWorkerTalkSfx },
	{ MI_CONST2, &cAudioManager::GetBlackConstructionWorkerTalkSfx },
	{ MI_STUD_MAN, &cAudioManager::GetStudentMaleTalkSfx },
	{ MI_STUD_WOM, &cAudioManager::GetStudentFemaleTalkSfx },
	{ MI_CAS_MAN, &cAudioManager::GetCasualMaleYoungTalkSfx },
};

static const tVoiceForModels aVoicesForModels[] = {
	{ MI_MALE03, &cAudioManager::GetBlackProjectMaleTalkSfx },
	{ MI_P_MAN1, &cAudioManager::GetBlackProjectMaleTalkSfx },
	{ MI_P_MAN2, &cAudioManager::GetBlackProjectMaleTalkSfx },
	{ MI_B_MAN1, &cAudioManager::GetBusinessMaleYoungTalkSfx },
	{ MI_B_MAN3, &cAudioManager::GetBusinessMaleYoungTalkSfx },
	{ MI_B_WOM1, &cAudioManager::GetWhiteBusinessFemaleTalkSfx },
	{ MI_B_WOM2, &cAudioManager::GetWhiteBusinessFemaleTalkSfx },
	{ MI_FAN_MAN1, &cAudioManager::GetFanMaleTalkSfx },
	{ MI_FAN_MAN2, &cAudioManager::GetFanMaleTalkSfx },
	{ MI_SHOPPER1, &cAudioManager::GetShopperFemaleTalkSfx },
	{ MI_SHOPPER2, &cAudioManager::GetShopperFemaleTalkSfx },
	{ MI_SHOPPER3, &cAudioManager::GetShopperFemaleTalkSfx },
};

static uint32
GetOtherTalkSfx(cAudioManager *manager, CPed *ped, uint16 sound)
{
	for (const tVoiceForModels &variant : aVoicesForModels)
		if (variant.model == ped->GetModelIndex())
			return (manager->*variant.getSfx)(sound, ped->GetModelIndex());

	switch (ped->GetModelIndex()) {
	case MI_SPECIAL01:
	case MI_SPECIAL02:
	case MI_SPECIAL03:
	case MI_SPECIAL04:
		return manager->GetSpecialCharacterTalkSfx(ped->GetModelIndex(), sound);
	default:
		return manager->GetGenericMaleTalkSfx(sound);
	}
}

int32
cAudioManager::GetPedCommentSfx(CPed *ped, uint16 sound)
{
	if (ped->IsPlayer())
		return GetPlayerTalkSfx(sound);

	for (const tVoiceOfModel &voice : aVoicesOfModels)
		if (voice.model == ped->GetModelIndex())
			return (this->*voice.getSfx)(sound);

	return GetOtherTalkSfx(this, ped, sound);
}
