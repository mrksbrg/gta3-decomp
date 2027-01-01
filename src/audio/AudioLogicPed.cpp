#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "Automobile.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Ped.h"
#include "Physical.h"
#include "PlayerPed.h"
#include "SurfaceTable.h"
#include "Vehicle.h"
#include "World.h"
#include "sampman.h"
#include "AudioLogicPedOneShot.h"

void
cAudioManager::ProcessPed(CPhysical *ped)
{
	cPedParams params;

	m_sQueueSample.m_vecPos = ped->GetPosition();

	params.m_bDistanceCalculated = FALSE;
	params.m_pPed = (CPed *)ped;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (ped->GetModelIndex() == MI_FATMALE02)
		ProcessPedHeadphones(params);
	ProcessPedOneShots(params);
}

static bool
IsDoorOpenOrMissing(CAutomobile *veh, int32 i)
{
	return !veh->IsDoorClosed((eDoors)i) || veh->IsDoorMissing((eDoors)i);
}

static void
RaiseVolumeIfDoorOpen(CAutomobile *veh, uint8 &Vol)
{
	for (int32 i = DOOR_FRONT_LEFT; i < ARRAY_SIZE(veh->Doors); i++) {
		if (!(IsDoorOpenOrMissing(veh, i)))
			continue;

		Vol = PED_HEADPHONES_VOLUME;
		break;
	}
}

static bool
IsDriving(CPed *ped)
{
	return ped->bInVehicle && ped->m_nPedState == PED_DRIVING;
}

void
cAudioManager::ProcessPedHeadphones(cPedParams &params)
{
	CPed *ped;
	CAutomobile *veh;
	uint8 Vol;

	if (!(params.m_fDistance < SQR(PED_HEADPHONES_MAX_DIST)))
		return;

	ped = params.m_pPed;
	if (ped->bBodyPartJustCameOff && ped->m_bodyPartBleeding == PED_HEAD)
		return;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	if (IsDriving(ped)) {
		Vol = PED_HEADPHONES_IN_CAR_VOLUME;
		veh = (CAutomobile *)ped->m_pMyVehicle;
		if (veh && veh->IsCar()) {
			RaiseVolumeIfDoorOpen(veh, Vol);
		}
	} else
		Vol = PED_HEADPHONES_VOLUME;

	m_sQueueSample.m_nVolume = ComputeVolume(Vol, PED_HEADPHONES_MAX_DIST, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nCounter = 64;
	m_sQueueSample.m_nSampleIndex = SFX_HEADPHONES;
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 5;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_HEADPHONES);
	m_sQueueSample.m_nLoopCount = 0;
	SET_EMITTING_VOLUME(Vol);
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	m_sQueueSample.m_fSpeedMultiplier = 4.0f;
	m_sQueueSample.m_MaxDistance = PED_HEADPHONES_MAX_DIST;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_nFramesToPlay = 5;
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
}

struct tPedOneShot
{
	CWeapon *weapon;
	float maxDist;
	uint8 volume;
	bool8 narrowSoundRange;
	bool8 stereo;
};

void
cAudioManager::SetVolume(uint8 volume)
{
	SET_EMITTING_VOLUME(volume);
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_bStatic = TRUE;
}

float
cAudioManager::SetRange(uint8 priority, int32 maxDistance)
{
	m_sQueueSample.m_nPriority = priority;
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	m_sQueueSample.m_MaxDistance = maxDistance;
	m_sQueueSample.m_nLoopCount = 1;
	RESET_LOOP_OFFSETS
	return SQR(maxDistance);
}

static void
StartSound(cAudioManager *audio, uint32 sample, uint8 &iSound, tPedOneShot &shot)
{
	audio->m_sQueueSample.m_nSampleIndex = sample;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = iSound++;
	shot.narrowSoundRange = TRUE;
}

static void
SetFrequency(cAudioManager *audio, uint32 sample, uint8 shift)
{
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(sample);
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> shift);
}

static uint32
FindFootstepSampleOnMetal(cAudioManager *audio, uint8 surface)
{
	switch (surface) {
	case SURFACE_FIRE_HYDRANT:
	case SURFACE_GIRDER:
	case SURFACE_METAL_CHAIN_FENCE:
	case SURFACE_CONTAINER:
	case SURFACE_NEWS_VENDOR:
		return audio->m_anRandomTable[0] % 5 + SFX_FOOTSTEP_METAL_1;
	default:
		return audio->m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
	}
}

static uint32
FindHardFootstepSample(cAudioManager *audio, uint8 surface)
{
	switch (surface) {
	case SURFACE_CAR:
	case SURFACE_GARAGE_DOOR:
	case SURFACE_CAR_PANEL:
	case SURFACE_THICK_METAL_PLATE:
	case SURFACE_SCAFFOLD_POLE:
	case SURFACE_LAMP_POST:
		return audio->m_anRandomTable[0] % 5 + SFX_FOOTSTEP_METAL_1;
	default:
		return FindFootstepSampleOnMetal(audio, surface);
	}
}

static uint32
FindFootstepSampleOnPlants(cAudioManager *audio, uint8 surface)
{
	switch (surface) {
	case SURFACE_WOOD_CRATES:
	case SURFACE_WOOD_BENCH:
	case SURFACE_WOOD_SOLID:
		return audio->m_anRandomTable[2] % 5 + SFX_FOOTSTEP_WOOD_1;
	case SURFACE_HEDGE:
		return audio->m_anRandomTable[2] % 5 + SFX_COL_VEG_1;
	default:
		return FindHardFootstepSample(audio, surface);
	}
}

static uint32
FindFootstepSample(cAudioManager *audio, uint8 surface)
{
	switch (surface) {
	case SURFACE_GRASS:
		return audio->m_anRandomTable[1] % 5 + SFX_FOOTSTEP_GRASS_1;
	case SURFACE_GRAVEL:
	case SURFACE_MUD_DRY:
		return audio->m_anRandomTable[4] % 5 + SFX_FOOTSTEP_GRAVEL_1;
	case SURFACE_SAND:
		return (audio->m_anRandomTable[4] & 3) + SFX_FOOTSTEP_SAND_1;
	case SURFACE_WATER:
		return (audio->m_anRandomTable[3] & 3) + SFX_FOOTSTEP_WATER_1;
	default:
		return FindFootstepSampleOnPlants(audio, surface);
	}
}

struct tReloadSound
{
	eWeaponType weapon;
	uint32 sample;
};

static const tReloadSound aReloadSounds[] = {
	{ WEAPONTYPE_AK47, SFX_AK47_RELOAD },
	{ WEAPONTYPE_M16, SFX_M16_RELOAD },
	{ WEAPONTYPE_ROCKETLAUNCHER, SFX_ROCKET_RELOAD },
	{ WEAPONTYPE_SNIPERRIFLE, SFX_RIFLE_RELOAD },
};

static bool
SetReloadSample(cAudioManager *audio, CWeapon *weapon)
{
	for (const tReloadSound &reload : aReloadSounds)
		if (reload.weapon == weapon->m_eWeaponType) {
			audio->m_sQueueSample.m_nSampleIndex = reload.sample;
			audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(reload.sample);
			return false;
		}

	switch (weapon->m_eWeaponType) {
	case WEAPONTYPE_COLT45:
		audio->m_sQueueSample.m_nSampleIndex = SFX_PISTOL_RELOAD;
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PISTOL_RELOAD) + audio->RandomDisplacement(300);
		break;
	case WEAPONTYPE_UZI:
		audio->m_sQueueSample.m_nSampleIndex = SFX_M16_RELOAD;
		audio->m_sQueueSample.m_nFrequency = 39243;
		break;
	case WEAPONTYPE_SHOTGUN:
		audio->m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
		audio->m_sQueueSample.m_nFrequency = 30290;
		break;
	default:
		return true;
	}
	return false;
}

void
cAudioManager::SetFlamethrowerLoop(void)
{
	m_sQueueSample.m_nLoopCount = 0;
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	SET_EMITTING_VOLUME(PED_ONE_SHOT_WEAPON_FLAMETHROWER_VOLUME);
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_nFramesToPlay = 6;
}

static void
SetShot(cAudioManager *audio, uint32 sample, uint8 &iSound, tPedOneShot &shot)
{
	StartSound(audio, sample, iSound, shot);
	SetFrequency(audio, sample, 5);
}

static bool
SetSoundOfAutomatic(cAudioManager *audio, uint8 &iSound, tPedOneShot &shot)
{
	switch (shot.weapon->m_eWeaponType) {
	case WEAPONTYPE_AK47:
		SetShot(audio, SFX_AK47_LEFT, iSound, shot);
		shot.maxDist = audio->SetRange(3, PED_ONE_SHOT_WEAPON_AK47_MAX_DIST);
		shot.volume = audio->m_anRandomTable[1] % 15 + PED_ONE_SHOT_WEAPON_AK47_VOLUME;
		audio->SetVolume(shot.volume);
		break;
	case WEAPONTYPE_UZI:
		SetShot(audio, SFX_UZI_LEFT, iSound, shot);
		shot.maxDist = audio->SetRange(3, PED_ONE_SHOT_WEAPON_UZI_MAX_DIST);
		shot.volume = audio->m_anRandomTable[3] % 15 + PED_ONE_SHOT_WEAPON_UZI_VOLUME;
		audio->SetVolume(shot.volume);
		break;
	case WEAPONTYPE_M16:
		SetShot(audio, SFX_M16_LEFT, iSound, shot);
		shot.maxDist = audio->SetRange(3, PED_ONE_SHOT_WEAPON_M16_MAX_DIST);
		shot.volume = audio->m_anRandomTable[4] % 15 + PED_ONE_SHOT_WEAPON_M16_VOLUME;
		audio->SetVolume(shot.volume);
		break;
	default:
		return true;
	}
	return false;
}

static bool
SetSoundOfShot(cAudioManager *audio, uint8 &iSound, tPedOneShot &shot)
{
	switch (shot.weapon->m_eWeaponType) {
	case WEAPONTYPE_COLT45:
		SetShot(audio, SFX_COLT45_LEFT, iSound, shot);
		shot.maxDist = audio->SetRange(3, PED_ONE_SHOT_WEAPON_COLT45_MAX_DIST);
		shot.volume = audio->m_anRandomTable[1] % 10 + PED_ONE_SHOT_WEAPON_COLT45_VOLUME;
		audio->SetVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(audio, shot.stereo);
		break;
	case WEAPONTYPE_ROCKETLAUNCHER:
		SetShot(audio, SFX_ROCKET_LEFT, iSound, shot);
		shot.maxDist = audio->SetRange(1, PED_ONE_SHOT_WEAPON_ROCKETLAUNCHER_MAX_DIST);
		shot.volume = audio->m_anRandomTable[0] % 20 + PED_ONE_SHOT_WEAPON_ROCKETLAUNCHER_VOLUME;
		audio->SetVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(audio, shot.stereo);
		break;
	case WEAPONTYPE_SNIPERRIFLE:
		SetShot(audio, SFX_SNIPER_LEFT, iSound, shot);
		shot.maxDist = audio->SetRange(3, PED_ONE_SHOT_WEAPON_SNIPERRIFLE_MAX_DIST);
		shot.volume = audio->m_anRandomTable[4] % 10 + PED_ONE_SHOT_WEAPON_SNIPERRIFLE_VOLUME;
		audio->SetVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(audio, shot.stereo);
		break;
	case WEAPONTYPE_SHOTGUN:
		SetShot(audio, SFX_SHOTGUN_LEFT, iSound, shot);
		shot.maxDist = audio->SetRange(3, PED_ONE_SHOT_WEAPON_SHOTGUN_MAX_DIST);
		shot.volume = audio->m_anRandomTable[2] % 10 + PED_ONE_SHOT_WEAPON_SHOTGUN_VOLUME;
		audio->SetVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(audio, shot.stereo);
		break;
	case WEAPONTYPE_FLAMETHROWER:
		SetSampleOfFlamethrower(audio, shot.volume, shot.maxDist);
		audio->SetFlamethrowerLoop();
		shot.stereo = SetReflectionsOrStereo(audio, shot.stereo);
		break;
	default:
		return SetSoundOfAutomatic(audio, iSound, shot);
	}
	return false;
}

struct tFightSound
{
	int16 sound;
	uint32 sample;
	uint32 frequency;
};

static const tFightSound aFightSounds[] = {
	{ SOUND_FIGHT_PUNCH_33, SFX_FIGHT_1, 18000 },
	{ SOUND_FIGHT_KICK_34, SFX_FIGHT_1, 16500 },
	{ SOUND_FIGHT_HEADBUTT_35, SFX_FIGHT_1, 20000 },
	{ SOUND_FIGHT_PUNCH_36, SFX_FIGHT_2, 18000 },
	{ SOUND_FIGHT_PUNCH_37, SFX_FIGHT_2, 16500 },
	{ SOUND_FIGHT_CLOSE_PUNCH_38, SFX_FIGHT_2, 20000 },
	{ SOUND_FIGHT_PUNCH_39, SFX_FIGHT_4, 18000 },
	{ SOUND_FIGHT_PUNCH_OR_KICK_BELOW_40, SFX_FIGHT_4, 16500 },
	{ SOUND_FIGHT_PUNCH_41, SFX_FIGHT_4, 20000 },
	{ SOUND_FIGHT_PUNCH_FROM_BEHIND_42, SFX_FIGHT_5, 18000 },
	{ SOUND_FIGHT_KNEE_OR_KICK_43, SFX_FIGHT_5, 16500 },
	{ SOUND_FIGHT_KICK_44, SFX_FIGHT_5, 20000 },
};

bool
cAudioManager::SetSoundOfFight(int16 sound, uint8 &iSound, tPedOneShot &shot)
{
	for (const tFightSound &fight : aFightSounds)
		if (fight.sound == sound) {
			m_sQueueSample.m_nSampleIndex = fight.sample;
			m_sQueueSample.m_nFrequency = fight.frequency;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound;
			shot.narrowSoundRange = TRUE;
			iSound++;
			shot.maxDist = SetRange(3, PED_ONE_SHOT_PUNCH_MAX_DIST);
			shot.volume = m_anRandomTable[3] % 26 + PED_ONE_SHOT_PUNCH_VOLUME;
			SetVolume(shot.volume);
			SET_SOUND_REFLECTION(TRUE);
			return true;
		}
	return false;
}

void
cAudioManager::SetSoundOfFall(CPed *ped, int16 sound, tPedOneShot &shot)
{
	shot.maxDist = SQR(PED_ONE_SHOT_FALL_MAX_DIST);
	shot.volume = m_anRandomTable[3] % 20 + PED_ONE_SHOT_FALL_VOLUME;
	SetSampleOfFall(this, ped, sound);
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_nCounter = 1;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
	m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 17);
	m_sQueueSample.m_nPriority = 2;
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	m_sQueueSample.m_MaxDistance = PED_ONE_SHOT_FALL_MAX_DIST;
	m_sQueueSample.m_nLoopCount = 1;
	RESET_LOOP_OFFSETS
	SetVolume(shot.volume);
	SET_SOUND_REFLECTION(TRUE);
}

void
cAudioManager::SetSoundOfStep(CPed *ped, int16 sound, tPedOneShot &shot)
{
	shot.volume = m_anRandomTable[3] % 15 + PED_ONE_SHOT_STEP_VOLUME;
	HalveVolumeUnlessPlayer(this, shot.volume);
	shot.maxDist = SQR(PED_ONE_SHOT_STEP_MAX_DIST);
	m_sQueueSample.m_nSampleIndex = FindFootstepSample(this, ped->m_nSurfaceTouched);
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_nCounter = sound - SOUND_STEP_START + 1;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
	m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 17);
	AdjustFootstepToMoveState(this, ped->m_nMoveState, shot.volume);
	m_sQueueSample.m_nPriority = 5;
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	m_sQueueSample.m_MaxDistance = PED_ONE_SHOT_STEP_MAX_DIST;
	m_sQueueSample.m_nLoopCount = 1;
	RESET_LOOP_OFFSETS
	SetVolume(shot.volume);
	SET_SOUND_REFLECTION(TRUE);
}

void
cAudioManager::SetSoundOfFire(uint8 &iSound, tPedOneShot &shot)
{
	m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER_START_LEFT;
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_nCounter = iSound++;
	SetFrequency(this, SFX_FLAMETHROWER_START_LEFT, 4);
	m_sQueueSample.m_nPriority = 3;
	m_sQueueSample.m_fSpeedMultiplier = 4.0f;
	m_sQueueSample.m_MaxDistance = PED_ONE_SHOT_WEAPON_FLAMETHROWER_FIRE_MAX_DIST;
	shot.maxDist = SQR(PED_ONE_SHOT_WEAPON_FLAMETHROWER_FIRE_MAX_DIST);
	m_sQueueSample.m_nLoopCount = 1;
	RESET_LOOP_OFFSETS
	shot.volume = PED_ONE_SHOT_WEAPON_FLAMETHROWER_FIRE_VOLUME;
	SetVolume(PED_ONE_SHOT_WEAPON_FLAMETHROWER_FIRE_VOLUME);
}

void
cAudioManager::SetSoundOfReload(uint8 &iSound, tPedOneShot &shot)
{
	shot.volume = PED_ONE_SHOT_WEAPON_RELOAD_VOLUME;
	m_sQueueSample.m_nCounter = iSound++;
	shot.narrowSoundRange = TRUE;
	m_sQueueSample.m_nFrequency += RandomDisplacement(300);
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	shot.maxDist = SetRange(5, PED_ONE_SHOT_WEAPON_RELOAD_MAX_DIST);
	SetVolume(PED_ONE_SHOT_WEAPON_RELOAD_VOLUME);
	SET_SOUND_REFLECTION(TRUE);
}

bool
cAudioManager::ChooseOtherPedOneShot(cPedParams &params, int16 sound, uint8 &iSound, tPedOneShot &shot)
{
	switch (sound) {
	case SOUND_WEAPON_RELOAD:
		shot.weapon = &params.m_pPed->m_weapons[params.m_pPed->m_currentWeapon];
		if (SetReloadSample(this, shot.weapon))
			return true;
		SetSoundOfReload(iSound, shot);
		break;
	case SOUND_WEAPON_HIT_PED:
		StartSound(this, SFX_BULLET_PED, iSound, shot);
		SetFrequency(this, SFX_BULLET_PED, 3);
		shot.maxDist = SetRange(7, PED_ONE_SHOT_WEAPON_HIT_PED_MAX_DIST);
		shot.volume = m_anRandomTable[0] % 20 + PED_ONE_SHOT_WEAPON_HIT_PED_VOLUME;
		SetVolume(shot.volume);
		break;
	case SOUND_WEAPON_BAT_ATTACK:
		StartSound(this, SFX_BAT_HIT_LEFT, iSound, shot);
		m_sQueueSample.m_nFrequency = RandomDisplacement(2000) + 22000;
		shot.maxDist = SetRange(3, PED_ONE_SHOT_PUNCH_MAX_DIST);
		shot.volume = m_anRandomTable[2] % 20 + PED_ONE_SHOT_PUNCH_VOLUME;
		SetVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(this, shot.stereo);
		break;
	case SOUND_SPLASH:
		StartSound(this, SFX_SPLASH_1, iSound, shot);
		m_sQueueSample.m_nFrequency = RandomDisplacement(1400) + 20000;
		shot.maxDist = SetRange(1, PED_ONE_SHOT_SPLASH_MAX_DIST);
		shot.volume = m_anRandomTable[2] % 30 + PED_ONE_SHOT_SPLASH_PED_VOLUME;
		SetVolume(shot.volume);
		SET_SOUND_REFLECTION(TRUE);
		break;
	default:
		if (SetSoundOfFight(sound, iSound, shot))
			break;
		SetupPedComments(params, sound);
		return true;
	}
	return false;
}

bool
cAudioManager::ChooseWeaponOneShot(cPedParams &params, int16 sound, uint8 &iSound, tPedOneShot &shot)
{
	CPed *ped = params.m_pPed;

	switch (sound) {
	case SOUND_WEAPON_AK47_BULLET_ECHO:
	case SOUND_WEAPON_UZI_BULLET_ECHO:
	case SOUND_WEAPON_M16_BULLET_ECHO:
		StartSound(this, SFX_UZI_END_LEFT, iSound, shot);
		SetFrequency(this, SFX_UZI_END_LEFT, 4);
		shot.maxDist = SetRange(3, PED_ONE_SHOT_WEAPON_BULLET_ECHO_MAX_DIST);
		shot.volume = m_anRandomTable[4] % 10 + PED_ONE_SHOT_WEAPON_BULLET_ECHO_VOLUME;
		SetVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(this, shot.stereo);
		break;
	case SOUND_WEAPON_FLAMETHROWER_FIRE:
		SetSoundOfFire(iSound, shot);
		break;
	case SOUND_WEAPON_SHOT_FIRED:
		shot.weapon = ped->GetWeapon();
		if (SetSoundOfShot(this, iSound, shot))
			return true;
		break;
	default:
		return ChooseOtherPedOneShot(params, sound, iSound, shot);
	}
	return false;
}

bool
cAudioManager::ChoosePedOneShot(cPedParams &params, int16 sound, uint8 &iSound, tPedOneShot &shot)
{
	CPed *ped = params.m_pPed;

	switch (sound) {
	case SOUND_FALL_LAND:
	case SOUND_FALL_COLLAPSE:
		if (ped->bIsInTheAir)
			return true;
		SetSoundOfFall(ped, sound, shot);
		break;
	case SOUND_STEP_START:
	case SOUND_STEP_END:
		if (ped->bIsInTheAir)
			return true;
		SetSoundOfStep(ped, sound, shot);
		break;
	default:
		return ChooseWeaponOneShot(params, sound, iSound, shot);
	}
	return false;
}

void
cAudioManager::PlayPedOneShot(cPedParams &params, uint32 i, uint8 &iSound, tPedOneShot &shot)
{
	RestartCounterIfNarrow(shot.narrowSoundRange, iSound);
	if (!(params.m_fDistance < shot.maxDist))
		return;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	m_sQueueSample.m_nVolume = ComputeVolume(shot.volume, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	QueueFirstSide(this, shot.stereo);
	if (!shot.stereo)
		return;

	QueueOtherStereoSide(this, shot.weapon, m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i], iSound);
}

void
cAudioManager::ProcessPedOneShots(cPedParams &params)
{
	tPedOneShot shot;
#ifdef FIX_BUGS
	shot.maxDist = 0.0f; // uninitialized variable
#endif

	static uint8 iSound = 21;

	shot.weapon = params.m_pPed->GetWeapon();
	for (uint32 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		shot.stereo = FALSE;
		shot.narrowSoundRange = FALSE;
		SET_SOUND_REFLECTION(FALSE);
		if (ChoosePedOneShot(params, m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i], iSound, shot))
			continue;
		PlayPedOneShot(params, i, iSound, shot);
	}
}
