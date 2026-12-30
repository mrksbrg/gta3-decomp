#include "common.h"
#include "harness.h"
#include "AudioManager.h"
#include "audio_enums.h"
#include "AudioScriptObject.h"
#include "MusicManager.h"
#include "Timer.h"
#include "DMAudio.h"
#include "sampman.h"
#include "Camera.h"
#include "World.h"
#include "Entity.h"

static void
InitEntity(cAudioManager *manager, uint32 i, eAudioType type, void *entity)
{
	manager->m_asAudioEntities[i].m_bIsUsed = TRUE;
	manager->m_asAudioEntities[i].m_bStatus = FALSE;
	manager->m_asAudioEntities[i].m_nType = type;
	manager->m_asAudioEntities[i].m_pEntity = entity;
	manager->m_asAudioEntities[i].m_awAudioEvent[0] = SOUND_NO_SOUND;
	manager->m_asAudioEntities[i].m_awAudioEvent[1] = SOUND_NO_SOUND;
	manager->m_asAudioEntities[i].m_awAudioEvent[2] = SOUND_NO_SOUND;
	manager->m_asAudioEntities[i].m_awAudioEvent[3] = SOUND_NO_SOUND;
	manager->m_asAudioEntities[i].m_AudioEvents = 0;
	manager->m_aAudioEntityOrderList[manager->m_nAudioEntitiesCount++] = i;
}

#ifdef FIX_BUGS
static bool
IsInList(const int32 *entities, uint32 count, int32 entity)
{
	bool found = false;
	for (uint8 k = 0; k < count; k++) {
		if (entities[k] == entity) {
			found = true;
			break;
		}
	}
	return found;
}
#endif

#ifdef FIX_BUGS
static void
ListStillUsedEntities(cAudioManager *manager, int32 *stillUsedEntities, uint32 &stillUsedEntitiesCount)
{
	for (uint8 i = 0; i < NUM_SOUND_QUEUES; i++)
		for (uint8 j = 0; j < manager->m_nRequestedCount[i]; j++) {
			tSound &sound = manager->m_aRequestedQueue[i][manager->m_aRequestedOrderList[i][j]];
			if (sound.m_nEntityIndex < 0) continue;
			if (manager->m_asAudioEntities[sound.m_nEntityIndex].m_bIsUsed) continue;

			bool found = IsInList(stillUsedEntities, stillUsedEntitiesCount, sound.m_nEntityIndex);
			if (!found)
				stillUsedEntities[stillUsedEntitiesCount++] = sound.m_nEntityIndex;
		}
}
#endif

int32
cAudioManager::CreateEntity(eAudioType type, void *entity)
{
	if (!m_bIsInitialised)
		return AEHANDLE_ERROR_NOAUDIOSYS;
	if (!entity)
		return AEHANDLE_ERROR_NOENTITY;
	if (type >= TOTAL_AUDIO_TYPES)
		return AEHANDLE_ERROR_BADAUDIOTYPE;

#ifdef FIX_BUGS
	// since sound could still play after entity deletion let's make sure we don't override one that is in use
	// find all the free entity IDs that are being used by queued samples
	int32 stillUsedEntities[NUM_CHANNELS_GENERIC * NUM_SOUND_QUEUES];
	uint32 stillUsedEntitiesCount = 0;

	ListStillUsedEntities(this, stillUsedEntities, stillUsedEntitiesCount);
#endif

	for (uint32 i = 0; i < NUM_AUDIOENTITIES; i++) {
		if (!m_asAudioEntities[i].m_bIsUsed) {
#ifdef FIX_BUGS
			// skip if ID is still used by queued sample
			bool skip = IsInList(stillUsedEntities, stillUsedEntitiesCount, i);
			if (skip)
				continue;
#endif

			InitEntity(this, i, type, entity);
			return i;
		}
	}
	return AEHANDLE_ERROR_NOFREESLOT;
}

static bool8
IsEntityUsed(cAudioManager *manager, int32 id)
{
	return manager->m_bIsInitialised && id >= 0 && id < NUM_AUDIOENTITIES && manager->m_asAudioEntities[id].m_bIsUsed;
}

static void
RemoveFromOrderList(cAudioManager *manager, uint32 i)
{
	if (i < NUM_AUDIOENTITIES - 1)
		memmove(&manager->m_aAudioEntityOrderList[i], &manager->m_aAudioEntityOrderList[i + 1], sizeof(uint32) * (manager->m_nAudioEntitiesCount - (i + 1)));
	manager->m_aAudioEntityOrderList[--manager->m_nAudioEntitiesCount] = NUM_AUDIOENTITIES;
}

void
cAudioManager::DestroyEntity(int32 id)
{
	if (IsEntityUsed(this, id)) {
		m_asAudioEntities[id].m_bIsUsed = FALSE;
		for (uint32 i = 0; i < m_nAudioEntitiesCount; i++) {
			if (id == m_aAudioEntityOrderList[i]) {
				RemoveFromOrderList(this, i);
				return;
			}
		}
	}
}

bool8
cAudioManager::GetEntityStatus(int32 id)
{
	if (IsEntityUsed(this, id))
		return m_asAudioEntities[id].m_bStatus;
	return FALSE;
}

void
cAudioManager::SetEntityStatus(int32 id, bool8 status)
{
	if (IsEntityUsed(this, id))
		m_asAudioEntities[id].m_bStatus = status;
}

void *
cAudioManager::GetEntityPointer(int32 id)
{
	if (IsEntityUsed(this, id))
		return m_asAudioEntities[id].m_pEntity;
	return NULL;
}

static Const uint8 OneShotPriority[] = {
										3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 5, 5, 5, 3, 5, 2, 2, 1, 1, 3, 1, 3, 3, 1, 1, 1, 4, 4, 3, 1, 1,
										1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 6, 1, 1, 3, 2, 2, 2, 2, 0, 0, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
										1, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 3, 1, 1, 1, 9,
										2, 2, 0, 0, 0, 0, 3, 3, 5, 1, 1, 1, 1, 3, 4, 7, 6, 6, 6, 6, 1, 3, 4, 3, 4, 2, 1, 3, 5, 4, 6, 6, 1, 3,
										1, 1, 1, 0, 0, 0, 0, 0, 0, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
										};

static bool
CanAddEvent(tAudioEntity &entity)
{
	return entity.m_AudioEvents < NUM_AUDIOENTITY_EVENTS;
}

static void
AddAudioEvent(uint16 sound, float vol, int32 i, tAudioEntity &entity)
{
	if (CanAddEvent(entity)) {
		entity.m_awAudioEvent[i] = sound;
		entity.m_afVolume[i] = vol;
		entity.m_AudioEvents++;
	}
}

static void
MoveAudioEvents(int32 i, tAudioEntity &entity)
{
	if (i < NUM_AUDIOENTITY_EVENTS - 1) {
		memmove(&entity.m_awAudioEvent[i + 1], &entity.m_awAudioEvent[i], (NUM_AUDIOENTITY_EVENTS - 1 - i) * sizeof(int16));
		memmove(&entity.m_afVolume[i + 1], &entity.m_afVolume[i], (NUM_AUDIOENTITY_EVENTS - 1 - i) * sizeof(float));
	}
}

static void
InsertAudioEvent(uint16 sound, float vol, int32 i, tAudioEntity &entity)
{
	MoveAudioEvents(i, entity);
	entity.m_awAudioEvent[i] = sound;
	entity.m_afVolume[i] = vol;
	if (CanAddEvent(entity))
		entity.m_AudioEvents++;
}

static bool
IsEntityIndex(int32 index)
{
	return index >= 0 && index < NUM_AUDIOENTITIES;
}

static void
AddScriptObjectSound(cAudioManager *manager, tAudioEntity &entity, int32 index, uint16 sound)
{
	if (manager->m_sAudioScriptObjectManager.m_nScriptObjectEntityTotal < ARRAY_SIZE(manager->m_sAudioScriptObjectManager.m_anScriptObjectEntityIndices)) {
		entity.m_awAudioEvent[0] = sound;
		entity.m_AudioEvents = 1;
		manager->m_sAudioScriptObjectManager.m_anScriptObjectEntityIndices[manager->m_sAudioScriptObjectManager.m_nScriptObjectEntityTotal++] = index;
	}
}

static bool
HasLessPriority(uint16 other, uint16 sound)
{
	return OneShotPriority[other] > OneShotPriority[sound];
}

static void
AddEventByPriority(tAudioEntity &entity, uint16 sound, float vol)
{
	int32 i = 0;
	while (TRUE) {
		if (i >= entity.m_AudioEvents) {
			AddAudioEvent(sound, vol, i, entity);
			return;
		}
		if (HasLessPriority(entity.m_awAudioEvent[i], sound))
			break;
		i++;
	}
	InsertAudioEvent(sound, vol, i, entity);
}

void
cAudioManager::PlayOneShot(int32 index, uint16 sound, float vol)
{
	if (!m_bIsInitialised)
		return;

	if (!IsEntityIndex(index))
		return;

	tAudioEntity &entity = m_asAudioEntities[index];
	if (!entity.m_bIsUsed)
		return;

	if (sound >= SOUND_TOTAL_SOUNDS)
		return;

	if (entity.m_nType == AUDIOTYPE_SCRIPTOBJECT) {
		AddScriptObjectSound(this, entity, index, sound);
	} else {
		AddEventByPriority(entity, sound, vol);
	}
}

static void
DeleteScriptObject(cAudioManager *manager, uint32 i, cAudioScriptObject *entity)
{
	if (entity) {
		delete entity;
		manager->m_asAudioEntities[i].m_pEntity = nil;
	}
}

static void
DestroyEntityOfPlace(cAudioManager *manager, uint32 i)
{
	switch (manager->m_asAudioEntities[i].m_nType) {
	case AUDIOTYPE_PHYSICAL:
	case AUDIOTYPE_EXPLOSION:
	case AUDIOTYPE_WEATHER:
	case AUDIOTYPE_CRANE:
	case AUDIOTYPE_GARAGE:
	case AUDIOTYPE_FIREHYDRANT:
		manager->DestroyEntity(i);
		break;
	default:
		break;
	}
}

static void
DestroyGameCreatedEntity(cAudioManager *manager, uint32 i)
{
	cAudioScriptObject *entity;

	switch (manager->m_asAudioEntities[i].m_nType) {
	case AUDIOTYPE_SCRIPTOBJECT:
		entity = (cAudioScriptObject *)manager->m_asAudioEntities[i].m_pEntity;
		DeleteScriptObject(manager, i, entity);
		manager->DestroyEntity(i);
		break;
	default:
		DestroyEntityOfPlace(manager, i);
		break;
	}
}

void
cAudioManager::DestroyAllGameCreatedEntities()
{

	if (m_bIsInitialised) {
		for (uint32 i = 0; i < NUM_AUDIOENTITIES; i++) {
			if (m_asAudioEntities[i].m_bIsUsed) {
				DestroyGameCreatedEntity(this, i);
			}
		}
		m_sAudioScriptObjectManager.m_nScriptObjectEntityTotal = 0;
	}
}

void
cAudioManager::InterrogateAudioEntities()
{
	for (uint32 i = 0; i < m_nAudioEntitiesCount; i++) {
		ProcessEntity(m_aAudioEntityOrderList[i]);
		m_asAudioEntities[m_aAudioEntityOrderList[i]].m_AudioEvents = 0;
	}
}
