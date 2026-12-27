#include "common.h"
#include "DMAudio.h"
#include "Entity.h"
#include "AudioCollision.h"
#include "AudioManager.h"
#include "AudioSamples.h"
#include "SurfaceTable.h"
#include "sampman.h"

static const uint32 gOneShotCol[] = {SFX_COL_TARMAC_1,
                                    SFX_COL_TARMAC_1,
                                    SFX_COL_GRASS_1,
                                    SFX_COL_GRAVEL_1,
                                    SFX_COL_MUD_1,
                                    SFX_COL_TARMAC_1,
                                    SFX_COL_CAR_1,
                                    SFX_COL_GRASS_1,
                                    SFX_COL_SCAFFOLD_POLE_1,
                                    SFX_COL_GARAGE_DOOR_1,
                                    SFX_COL_CAR_PANEL_1,
                                    SFX_COL_THICK_METAL_PLATE_1,
                                    SFX_COL_SCAFFOLD_POLE_1,
                                    SFX_COL_LAMP_POST_1,
                                    SFX_COL_HYDRANT_1,
                                    SFX_COL_HYDRANT_1,
                                    SFX_COL_METAL_CHAIN_FENCE_1,
                                    SFX_COL_PED_1,
                                    SFX_COL_SAND_1,
                                    SFX_SPLASH_1,
                                    SFX_COL_WOOD_CRATES_1,
                                    SFX_COL_WOOD_BENCH_1,
                                    SFX_COL_WOOD_SOLID_1,
                                    SFX_COL_GRASS_1,
                                    SFX_COL_GRASS_1,
                                    SFX_COL_VEG_1,
                                    SFX_COL_TARMAC_1,
                                    SFX_COL_CONTAINER_1,
                                    SFX_COL_NEWS_VENDOR_1,
                                    SFX_TYRE_BUMP,
                                    SFX_COL_CARDBOARD_1,
                                    SFX_COL_TARMAC_1,
                                    SFX_COL_GATE};

static void
SetCollisionFrequency(tSound &sample, uint16 surface)
{
	switch(surface) {
	case SURFACE_GLASS: sample.m_nFrequency = 13500; break;
	case SURFACE_GIRDER: sample.m_nFrequency = 8819; break;
	case SURFACE_WATER:
		sample.m_nFrequency =
		    2 * SampleManager.GetSampleBaseFrequency(sample.m_nSampleIndex);
		break;
	case SURFACE_RUBBER: sample.m_nFrequency = 6000; break;
	case SURFACE_PLASTIC: sample.m_nFrequency = 8000; break;
	default:
		sample.m_nFrequency =
		    SampleManager.GetSampleBaseFrequency(sample.m_nSampleIndex);
		break;
	}
}

static bool
IsCarHittingPed(uint16 s1, uint16 s2)
{
	return s1 == SURFACE_CAR && s2 == SURFACE_PED;
}

static void
UseCarPanelForLightHit(uint16 &s1, float &ratio)
{
	if(s1 == SURFACE_CAR && ratio < 0.6f) {
		s1 = SURFACE_CAR_PANEL;
		ratio = Min(1.f, 2.f * ratio);
	}
}

static void
ChooseSurfaces(const cAudioCollision &col, int32 i, uint16 &s1, uint16 &s2)
{
	if(i) {
		s1 = col.m_bSurface2;
		s2 = col.m_bSurface1;
	} else {
		s1 = col.m_bSurface1;
		s2 = col.m_bSurface2;
	}
}

static void
PickCollisionSampleVariant(cAudioManager *manager)
{
	switch(manager->m_sQueueSample.m_nSampleIndex) {
	case SFX_COL_TARMAC_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[3] % 5;
		break;
	case SFX_COL_CAR_PANEL_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[0] % 6;
		break;
	case SFX_COL_LAMP_POST_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[1] % 2;
		break;
	case SFX_COL_METAL_CHAIN_FENCE_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[3] % 4;
		break;
	case SFX_COL_PED_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[4] % 5;
		break;
	case SFX_COL_WOOD_CRATES_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[4] % 4;
		break;
	case SFX_COL_WOOD_BENCH_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[1] % 4;
		break;
	case SFX_COL_VEG_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[2] % 5;
		break;
	case SFX_COL_NEWS_VENDOR_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[2] % 3;
		break;
	case SFX_COL_CAR_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[1] % 5;
		break;
	case SFX_COL_CARDBOARD_1:
		manager->m_sQueueSample.m_nSampleIndex += manager->m_anRandomTable[3] % 2;
		break;
	default: break;
	}
}

void
cAudioManager::SetUpOneShotCollisionSound(const cAudioCollision &col)
{
	uint16 s1;
	uint16 s2;

	uint32 emittingVol;
	float ratio;

	static uint16 counter = 28;

	for(int32 i = 0; i < 2; i++) {
		ChooseSurfaces(col, i, s1, s2);
		ratio = GetCollisionOneShotRatio(s1, col.m_fIntensity1);
		if(IsCarHittingPed(s1, s2)) ratio /= 4.0f;
		UseCarPanelForLightHit(s1, ratio);
		emittingVol = 40 * ratio;
		if(!emittingVol)
			continue;

		m_sQueueSample.m_fDistance = Sqrt(col.m_fDistance);
		m_sQueueSample.m_nVolume =
		    ComputeVolume(emittingVol, COLLISION_MAX_DIST, m_sQueueSample.m_fDistance);
		if(m_sQueueSample.m_nVolume == 0)
			continue;

		m_sQueueSample.m_nSampleIndex = gOneShotCol[s1];
		PickCollisionSampleVariant(this);
		SetCollisionFrequency(m_sQueueSample, s1);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 16);
		m_sQueueSample.m_nCounter = counter++;
		if(counter >= 255) counter = 28;
		m_sQueueSample.m_vecPos = col.m_vecPosition;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 11;
		m_sQueueSample.m_nLoopCount = 1;
		SET_EMITTING_VOLUME(emittingVol);
		RESET_LOOP_OFFSETS
		m_sQueueSample.m_fSpeedMultiplier = 4.0f;
		m_sQueueSample.m_MaxDistance = COLLISION_MAX_DIST;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}
