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

void
cAudioManager::SetPedSoundRange(uint8 priority, int32 maxDistance, float &maxDist)
{
	m_sQueueSample.m_nPriority = priority;
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	m_sQueueSample.m_MaxDistance = maxDistance;
	maxDist = SQR(maxDistance);
	m_sQueueSample.m_nLoopCount = 1;
	RESET_LOOP_OFFSETS
}

void
cAudioManager::SetSoundOnGround(int32 maxDistance, uint8 volume)
{
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	m_sQueueSample.m_MaxDistance = maxDistance;
	m_sQueueSample.m_nLoopCount = 1;
	RESET_LOOP_OFFSETS
	SET_EMITTING_VOLUME(volume);
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_bStatic = TRUE;
	SET_SOUND_REFLECTION(TRUE);
}

void
cAudioManager::SetPedSoundVolume(uint8 volume)
{
	SET_EMITTING_VOLUME(volume);
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_bStatic = TRUE;
}

void
cAudioManager::SetReflectedPedVolume(uint8 volume)
{
	SetPedSoundVolume(volume);
	SET_SOUND_REFLECTION(TRUE);
}

void
cAudioManager::SetRangeOfFire(float &maxDist, uint8 &Vol)
{
	m_sQueueSample.m_nPriority = 3;
	m_sQueueSample.m_fSpeedMultiplier = 4.0f;
	m_sQueueSample.m_MaxDistance = PED_ONE_SHOT_WEAPON_FLAMETHROWER_FIRE_MAX_DIST;
	maxDist = SQR(PED_ONE_SHOT_WEAPON_FLAMETHROWER_FIRE_MAX_DIST);
	m_sQueueSample.m_nLoopCount = 1;
	RESET_LOOP_OFFSETS
	Vol = PED_ONE_SHOT_WEAPON_FLAMETHROWER_FIRE_VOLUME;
	SetPedSoundVolume(PED_ONE_SHOT_WEAPON_FLAMETHROWER_FIRE_VOLUME);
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
StartPedSound(cAudioManager *audio, uint32 sample, uint8 &iSound, bool8 &narrowSoundRange)
{
	audio->m_sQueueSample.m_nSampleIndex = sample;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = iSound++;
	narrowSoundRange = TRUE;
}

static void
SetPedSoundFrequency(cAudioManager *audio, uint32 sample, uint8 shift)
{
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(sample);
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> shift);
}

// The first of five samples for a surface, and which random number chooses among them
struct tFootstepSound
{
	uint8 surface;
	int32 random;
	int32 sample;
};

static const tFootstepSound aFootstepSounds[] = {
	{ SURFACE_GRASS, 1, SFX_FOOTSTEP_GRASS_1 },
	{ SURFACE_GRAVEL, 4, SFX_FOOTSTEP_GRAVEL_1 },
	{ SURFACE_MUD_DRY, 4, SFX_FOOTSTEP_GRAVEL_1 },
	{ SURFACE_CAR, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_GARAGE_DOOR, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_CAR_PANEL, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_THICK_METAL_PLATE, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_SCAFFOLD_POLE, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_LAMP_POST, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_FIRE_HYDRANT, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_GIRDER, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_METAL_CHAIN_FENCE, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_CONTAINER, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_NEWS_VENDOR, 0, SFX_FOOTSTEP_METAL_1 },
	{ SURFACE_WOOD_CRATES, 2, SFX_FOOTSTEP_WOOD_1 },
	{ SURFACE_WOOD_BENCH, 2, SFX_FOOTSTEP_WOOD_1 },
	{ SURFACE_WOOD_SOLID, 2, SFX_FOOTSTEP_WOOD_1 },
	{ SURFACE_HEDGE, 2, SFX_COL_VEG_1 },
};

static uint32
FindFootstepSample(cAudioManager *audio, uint8 surface)
{
	for (const tFootstepSound &step : aFootstepSounds)
		if (step.surface == surface)
			return audio->m_anRandomTable[step.random] % 5 + step.sample;

	switch (surface) {
	case SURFACE_SAND:
		return (audio->m_anRandomTable[4] & 3) + SFX_FOOTSTEP_SAND_1;
	case SURFACE_WATER:
		return (audio->m_anRandomTable[3] & 3) + SFX_FOOTSTEP_WATER_1;
	default:
		return audio->m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
	}
}

// A sound of a pedestrian: who makes it, with which weapon, and how it is played
struct tPedOneShot
{
	CPed *ped;
	uint32 index;
	int16 sound;
	CWeapon *weapon;
	float maxDist;
	uint8 volume;
	bool8 narrowSoundRange;
	bool8 stereo;
};

static void
SetSoundOfFall(cAudioManager *audio, tPedOneShot &shot)
{
	shot.maxDist = SQR(PED_ONE_SHOT_FALL_MAX_DIST);
	shot.volume = audio->m_anRandomTable[3] % 20 + PED_ONE_SHOT_FALL_VOLUME;
	SetSampleOfFall(audio, shot.ped, shot.sound);
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 1;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex);
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency / 17);
	audio->m_sQueueSample.m_nPriority = 2;
	audio->SetSoundOnGround(PED_ONE_SHOT_FALL_MAX_DIST, shot.volume);
}

void
cAudioManager::ProcessPedOneShots(cPedParams &params)
{
	uint32 sampleIndex;

	tPedOneShot shot;
	shot.ped = params.m_pPed;
#ifdef FIX_BUGS
	shot.maxDist = 0.0f; // uninitialized variable
#else
	// shot.maxDist has no value yet
#endif

	static uint8 iSound = 21;

	shot.weapon = params.m_pPed->GetWeapon();
	for (shot.index = 0; shot.index < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; shot.index++) {
		shot.stereo = FALSE;
		shot.narrowSoundRange = FALSE;
		SET_SOUND_REFLECTION(FALSE);
		shot.sound = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[shot.index];
		switch (shot.sound) {
		case SOUND_FALL_LAND:
		case SOUND_FALL_COLLAPSE:
			if (shot.ped->bIsInTheAir)
				continue;
			SetSoundOfFall(this, shot);
			break;
		case SOUND_STEP_START:
		case SOUND_STEP_END:
			if (params.m_pPed->bIsInTheAir)
				continue;
			shot.volume = m_anRandomTable[3] % 15 + PED_ONE_SHOT_STEP_VOLUME;
			HalveVolumeUnlessPlayer(this, shot.volume);
			shot.maxDist = SQR(PED_ONE_SHOT_STEP_MAX_DIST);
			sampleIndex = FindFootstepSample(this, params.m_pPed->m_nSurfaceTouched);
			m_sQueueSample.m_nSampleIndex = sampleIndex;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[shot.index] - SOUND_STEP_START + 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 17);
			AdjustFootstepToMoveState(this, params.m_pPed->m_nMoveState, shot.volume);
			m_sQueueSample.m_nPriority = 5;
			SetSoundOnGround(PED_ONE_SHOT_STEP_MAX_DIST, shot.volume);
			break;
		case SOUND_WEAPON_AK47_BULLET_ECHO:
		case SOUND_WEAPON_UZI_BULLET_ECHO:
		case SOUND_WEAPON_M16_BULLET_ECHO:
			StartPedSound(this, SFX_UZI_END_LEFT, iSound, shot.narrowSoundRange);
			SetPedSoundFrequency(this, SFX_UZI_END_LEFT, 4);
			SetPedSoundRange(3, PED_ONE_SHOT_WEAPON_BULLET_ECHO_MAX_DIST, shot.maxDist);
			shot.volume = m_anRandomTable[4] % 10 + PED_ONE_SHOT_WEAPON_BULLET_ECHO_VOLUME;
			SetPedSoundVolume(shot.volume);
			shot.stereo = SetReflectionsOrStereo(this, shot.stereo);
			break;
		case SOUND_WEAPON_FLAMETHROWER_FIRE:
			m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER_START_LEFT;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			SetPedSoundFrequency(this, SFX_FLAMETHROWER_START_LEFT, 4);
			SetRangeOfFire(shot.maxDist, shot.volume);
			break;
		case SOUND_WEAPON_SHOT_FIRED:
			shot.weapon = shot.ped->GetWeapon();
			switch (shot.weapon->m_eWeaponType) {
			case WEAPONTYPE_COLT45:
				StartPedSound(this, SFX_COLT45_LEFT, iSound, shot.narrowSoundRange);
				SetPedSoundFrequency(this, SFX_COLT45_LEFT, 5);
				SetPedSoundRange(3, PED_ONE_SHOT_WEAPON_COLT45_MAX_DIST, shot.maxDist);
				shot.volume = m_anRandomTable[1] % 10 + PED_ONE_SHOT_WEAPON_COLT45_VOLUME;
				SetPedSoundVolume(shot.volume);
				shot.stereo = SetReflectionsOrStereo(this, shot.stereo);
				break;
			case WEAPONTYPE_ROCKETLAUNCHER:
				StartPedSound(this, SFX_ROCKET_LEFT, iSound, shot.narrowSoundRange);
				SetPedSoundFrequency(this, SFX_ROCKET_LEFT, 5);
				SetPedSoundRange(1, PED_ONE_SHOT_WEAPON_ROCKETLAUNCHER_MAX_DIST, shot.maxDist);
				shot.volume = m_anRandomTable[0] % 20 + PED_ONE_SHOT_WEAPON_ROCKETLAUNCHER_VOLUME;
				SetPedSoundVolume(shot.volume);
				shot.stereo = SetReflectionsOrStereo(this, shot.stereo);
				break;
			case WEAPONTYPE_FLAMETHROWER:
				SetSampleOfFlamethrower(this, shot.volume, shot.maxDist);
				SetFlamethrowerLoop();
				shot.stereo = SetReflectionsOrStereo(this, shot.stereo);
				break;
			case WEAPONTYPE_AK47:
				StartPedSound(this, SFX_AK47_LEFT, iSound, shot.narrowSoundRange);
				SetPedSoundFrequency(this, SFX_AK47_LEFT, 5);
				SetPedSoundRange(3, PED_ONE_SHOT_WEAPON_AK47_MAX_DIST, shot.maxDist);
				shot.volume = m_anRandomTable[1] % 15 + PED_ONE_SHOT_WEAPON_AK47_VOLUME;
				SetPedSoundVolume(shot.volume);
				break;
			case WEAPONTYPE_UZI:
				StartPedSound(this, SFX_UZI_LEFT, iSound, shot.narrowSoundRange);
				SetPedSoundFrequency(this, SFX_UZI_LEFT, 5);
				SetPedSoundRange(3, PED_ONE_SHOT_WEAPON_UZI_MAX_DIST, shot.maxDist);
				shot.volume = m_anRandomTable[3] % 15 + PED_ONE_SHOT_WEAPON_UZI_VOLUME;
				SetPedSoundVolume(shot.volume);
				break;
			case WEAPONTYPE_SNIPERRIFLE:
				StartPedSound(this, SFX_SNIPER_LEFT, iSound, shot.narrowSoundRange);
				SetPedSoundFrequency(this, SFX_SNIPER_LEFT, 5);
				SetPedSoundRange(3, PED_ONE_SHOT_WEAPON_SNIPERRIFLE_MAX_DIST, shot.maxDist);
				shot.volume = m_anRandomTable[4] % 10 + PED_ONE_SHOT_WEAPON_SNIPERRIFLE_VOLUME;
				SetPedSoundVolume(shot.volume);
				shot.stereo = SetReflectionsOrStereo(this, shot.stereo);
				break;
			case WEAPONTYPE_SHOTGUN:
				StartPedSound(this, SFX_SHOTGUN_LEFT, iSound, shot.narrowSoundRange);
				SetPedSoundFrequency(this, SFX_SHOTGUN_LEFT, 5);
				SetPedSoundRange(3, PED_ONE_SHOT_WEAPON_SHOTGUN_MAX_DIST, shot.maxDist);
				shot.volume = m_anRandomTable[2] % 10 + PED_ONE_SHOT_WEAPON_SHOTGUN_VOLUME;
				SetPedSoundVolume(shot.volume);
				shot.stereo = SetReflectionsOrStereo(this, shot.stereo);
				break;
			case WEAPONTYPE_M16:
				StartPedSound(this, SFX_M16_LEFT, iSound, shot.narrowSoundRange);
				SetPedSoundFrequency(this, SFX_M16_LEFT, 5);
				SetPedSoundRange(3, PED_ONE_SHOT_WEAPON_M16_MAX_DIST, shot.maxDist);
				shot.volume = m_anRandomTable[4] % 15 + PED_ONE_SHOT_WEAPON_M16_VOLUME;
				SetPedSoundVolume(shot.volume);
				break;
			default:
				continue;
			}

			break;
		case SOUND_WEAPON_RELOAD:
			shot.weapon = &shot.ped->m_weapons[shot.ped->m_currentWeapon];
			switch (shot.weapon->m_eWeaponType) {
			case WEAPONTYPE_COLT45:
				m_sQueueSample.m_nSampleIndex = SFX_PISTOL_RELOAD;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PISTOL_RELOAD) + RandomDisplacement(300);
				break;
			case WEAPONTYPE_UZI:
				m_sQueueSample.m_nSampleIndex = SFX_M16_RELOAD;
				m_sQueueSample.m_nFrequency = 39243;
				break;
			case WEAPONTYPE_AK47:
				m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_AK47_RELOAD);
				break;
			case WEAPONTYPE_M16:
				m_sQueueSample.m_nSampleIndex = SFX_M16_RELOAD;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_M16_RELOAD);
				break;
			case WEAPONTYPE_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
				m_sQueueSample.m_nFrequency = 30290;
				break;
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_RELOAD;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_RELOAD);
				break;
			case WEAPONTYPE_SNIPERRIFLE:
				m_sQueueSample.m_nSampleIndex = SFX_RIFLE_RELOAD;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RIFLE_RELOAD);
				break;
			default:
				continue;
			}
			shot.volume = PED_ONE_SHOT_WEAPON_RELOAD_VOLUME;
			m_sQueueSample.m_nCounter = iSound++;
			shot.narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency += RandomDisplacement(300);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			SetPedSoundRange(5, PED_ONE_SHOT_WEAPON_RELOAD_MAX_DIST, shot.maxDist);
			SetReflectedPedVolume(PED_ONE_SHOT_WEAPON_RELOAD_VOLUME);
			break;
		case SOUND_WEAPON_HIT_PED:
			StartPedSound(this, SFX_BULLET_PED, iSound, shot.narrowSoundRange);
			SetPedSoundFrequency(this, SFX_BULLET_PED, 3);
			SetPedSoundRange(7, PED_ONE_SHOT_WEAPON_HIT_PED_MAX_DIST, shot.maxDist);
			shot.volume = m_anRandomTable[0] % 20 + PED_ONE_SHOT_WEAPON_HIT_PED_VOLUME;
			SetPedSoundVolume(shot.volume);
			break;
		case SOUND_WEAPON_BAT_ATTACK:
			StartPedSound(this, SFX_BAT_HIT_LEFT, iSound, shot.narrowSoundRange);
			m_sQueueSample.m_nFrequency = RandomDisplacement(2000) + 22000;
			SetPedSoundRange(3, PED_ONE_SHOT_PUNCH_MAX_DIST, shot.maxDist);
			shot.volume = m_anRandomTable[2] % 20 + PED_ONE_SHOT_PUNCH_VOLUME;
			SetPedSoundVolume(shot.volume);
			shot.stereo = SetReflectionsOrStereo(this, shot.stereo);
			break;
		case SOUND_FIGHT_PUNCH_33:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_KICK_34:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_HEADBUTT_35:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_PUNCH_36:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_PUNCH_37:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_CLOSE_PUNCH_38:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_PUNCH_39:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_PUNCH_OR_KICK_BELOW_40:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_PUNCH_41:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_PUNCH_FROM_BEHIND_42:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_KNEE_OR_KICK_43:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_KICK_44:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 20000;
		AddFightSound:
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound;
			shot.narrowSoundRange = TRUE;
			iSound++;
			SetPedSoundRange(3, PED_ONE_SHOT_PUNCH_MAX_DIST, shot.maxDist);
			shot.volume = m_anRandomTable[3] % 26 + PED_ONE_SHOT_PUNCH_VOLUME;
			SetReflectedPedVolume(shot.volume);
			break;
		case SOUND_SPLASH:
			StartPedSound(this, SFX_SPLASH_1, iSound, shot.narrowSoundRange);
			m_sQueueSample.m_nFrequency = RandomDisplacement(1400) + 20000;
			SetPedSoundRange(1, PED_ONE_SHOT_SPLASH_MAX_DIST, shot.maxDist);
			shot.volume = m_anRandomTable[2] % 30 + PED_ONE_SHOT_SPLASH_PED_VOLUME;
			SetReflectedPedVolume(shot.volume);
			break;
		default:
			SetupPedComments(params, shot.sound);
			continue;
		}

		RestartCounterIfNarrow(shot.narrowSoundRange, iSound);
		if (!(params.m_fDistance < shot.maxDist))
			continue;

		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(shot.volume, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (!(m_sQueueSample.m_nVolume > 0))
			continue;

		QueueFirstSide(this, shot.stereo);
		if (!shot.stereo)
			continue;

		QueueOtherStereoSide(this, shot.weapon, m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[shot.index], iSound);
	}
}
