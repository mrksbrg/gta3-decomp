#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarGen.h"
#include "DMAudio.h"
#include "General.h"
#include "Pools.h"
#include "Radar.h"
#include "Shadows.h"
#include "World.h"
#include "Zones.h"

static cAudioScriptObject*
CreateAudioScriptObject(void)
{
	cAudioScriptObject* obj = new cAudioScriptObject();
	obj->Posn = *(CVector*)&ScriptParams[0];
	obj->AudioId = ScriptParams[3];
	return obj;
}

static int8
PlayScriptSound(int32 sound)
{
	switch (sound) {
	case SCRIPT_SOUND_EVIDENCE_PICKUP:
		DMAudio.PlayFrontEndSound(SOUND_EVIDENCE_PICKUP, 0);
		return 0;
	case SCRIPT_SOUND_UNLOAD_GOLD:
		DMAudio.PlayFrontEndSound(SOUND_UNLOAD_GOLD, 0);
		return 0;
	case SCRIPT_SOUND_PART_MISSION_COMPLETE:
		DMAudio.PlayFrontEndSound(SOUND_PART_MISSION_COMPLETE, 0);
		return 0;
	case SCRIPT_SOUND_RACE_START_3:
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_3, 0);
		return 0;
	case SCRIPT_SOUND_RACE_START_2:
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_2, 0);
		return 0;
	case SCRIPT_SOUND_RACE_START_1:
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_1, 0);
		return 0;
	case SCRIPT_SOUND_RACE_START_GO:
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_GO, 0);
		return 0;
	default:
		break;
	}
#ifdef FIX_BUGS
	/* BUG: if audio is not initialized, this object will not be freed. */
	if (!DMAudio.IsAudioInitialised())
		return 0;
#endif
	cAudioScriptObject* obj = CreateAudioScriptObject();
	obj->AudioEntity = AEHANDLE_NONE;
	DMAudio.CreateOneShotScriptObject(obj);
	return 0;
}

int8 CRunningScript::AddOneOffSound()
{
	CollectParameters(&m_nIp, 4);
	return PlayScriptSound(ScriptParams[3]);
}
