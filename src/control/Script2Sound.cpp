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

struct tFrontEndSoundOfScript
{
	int32 scriptSound;
	uint16 sound;
};

static const tFrontEndSoundOfScript aFrontEndSoundsOfScript[] = {
	{ SCRIPT_SOUND_EVIDENCE_PICKUP, SOUND_EVIDENCE_PICKUP },
	{ SCRIPT_SOUND_UNLOAD_GOLD, SOUND_UNLOAD_GOLD },
	{ SCRIPT_SOUND_PART_MISSION_COMPLETE, SOUND_PART_MISSION_COMPLETE },
	{ SCRIPT_SOUND_RACE_START_3, SOUND_RACE_START_3 },
	{ SCRIPT_SOUND_RACE_START_2, SOUND_RACE_START_2 },
	{ SCRIPT_SOUND_RACE_START_1, SOUND_RACE_START_1 },
	{ SCRIPT_SOUND_RACE_START_GO, SOUND_RACE_START_GO },
};

static int8
PlayScriptSound(int32 sound)
{
	for (const tFrontEndSoundOfScript &row : aFrontEndSoundsOfScript) {
		if (row.scriptSound == sound) {
			DMAudio.PlayFrontEndSound(row.sound, 0);
			return 0;
		}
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
