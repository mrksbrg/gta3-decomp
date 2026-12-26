#include "common.h"

#include "DMAudio.h"

#include "AudioManager.h"

#include "AudioSamples.h"
#include "MusicManager.h"
#include "PlayerPed.h"
#include "PolRadio.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"
#include "Zones.h"
#include "sampman.h"
#include "Wanted.h"

struct tPoliceRadioZone {
	char m_aName[8];
	uint32 m_nSampleIndex;
	int32 field_12;
};

tPoliceRadioZone ZoneSfx[NUMAUDIOZONES];
char SubZo2Label[8];
char SubZo3Label[8];

uint32 g_nMissionAudioSfx = TOTAL_AUDIO_SAMPLES;
int8 g_nMissionAudioPlayingStatus = PLAY_STATUS_FINISHED;
bool8 gSpecialSuspectLastSeenReport;
uint32 gMinTimeToNextReport[NUM_CRIME_TYPES];

static void
ClearZoneNames()
{
	for (int32 i = 0; i < NUMAUDIOZONES; i++)
		memset(ZoneSfx[i].m_aName, 0, 8);
}

static void
SetShoresideValeLabels()
{
	strcpy(SubZo2Label, "SUB_ZO2");
	strcpy(SubZo3Label, "SUB_ZO3");
}

void
cAudioManager::InitialisePoliceRadioZones()
{
	ClearZoneNames();

#define SETZONESFX(i, name, sample) \
	strcpy(ZoneSfx[i].m_aName, name); \
	ZoneSfx[i].m_nSampleIndex = sample;

	SETZONESFX(0, "HOSPI_2", SFX_POLICE_RADIO_ROCKFORD);
	SETZONESFX(1, "CONSTRU", SFX_POLICE_RADIO_FORT_STAUNTON);
	SETZONESFX(2, "STADIUM", SFX_POLICE_RADIO_ASPATRIA);
	SETZONESFX(3, "YAKUSA", SFX_POLICE_RADIO_TORRINGTON);
	SETZONESFX(4, "SHOPING", SFX_POLICE_RADIO_BEDFORD_POINT);
	SETZONESFX(5, "COM_EAS", SFX_POLICE_RADIO_NEWPORT);
	SETZONESFX(6, "PARK", SFX_POLICE_RADIO_BELLEVILLE_PARK);
	SETZONESFX(7, "UNIVERS", SFX_POLICE_RADIO_LIBERTY_CAMPUS);
	SETZONESFX(8, "BIG_DAM", SFX_POLICE_RADIO_COCHRANE_DAM);
	SETZONESFX(9, "SUB_IND", SFX_POLICE_RADIO_PIKE_CREEK);
	SETZONESFX(10, "SWANKS", SFX_POLICE_RADIO_CEDAR_GROVE);
	SETZONESFX(11, "PROJECT", SFX_POLICE_RADIO_WICHITA_GARDENS);
	SETZONESFX(12, "AIRPORT", SFX_POLICE_RADIO_FRANCIS_INTERNATIONAL_AIRPORT);
	SETZONESFX(13, "PORT_W", SFX_POLICE_RADIO_CALLAHAN_POINT);
	SETZONESFX(14, "PORT_S", SFX_POLICE_RADIO_ATLANTIC_QUAYS);
	SETZONESFX(15, "PORT_E", SFX_POLICE_RADIO_PORTLAND_HARBOUR);
	SETZONESFX(16, "PORT_I", SFX_POLICE_RADIO_TRENTON);
	SETZONESFX(17, "CHINA", SFX_POLICE_RADIO_CHINATOWN);
	SETZONESFX(18, "REDLIGH", SFX_POLICE_RADIO_RED_LIGHT_DISTRICT);
	SETZONESFX(19, "TOWERS", SFX_POLICE_RADIO_HEPBURN_HEIGHTS);
	SETZONESFX(20, "LITTLEI", SFX_POLICE_RADIO_SAINT_MARKS);
	SETZONESFX(21, "HARWOOD", SFX_POLICE_RADIO_HARWOOD);
	SETZONESFX(22, "EASTBAY", SFX_POLICE_RADIO_PORTLAND_BEACH);
	SETZONESFX(23, "S_VIEW", SFX_POLICE_RADIO_PORTLAND_STRAIGHTS);
	SETZONESFX(24, "CITYZON", SFX_POLICE_RADIO_LIBERTY_CITY);
	SETZONESFX(25, "IND_ZON", SFX_POLICE_RADIO_PORTLAND);
	SETZONESFX(26, "COM_ZON", SFX_POLICE_RADIO_STAUNTON_ISLAND);
	SETZONESFX(27, "SUB_ZON", SFX_POLICE_RADIO_SHORESIDE_VALE);
	SETZONESFX(28, "SUB_ZO2", SFX_POLICE_RADIO_SHORESIDE_VALE);
	SETZONESFX(29, "SUB_ZO3", SFX_POLICE_RADIO_SHORESIDE_VALE);
	SETZONESFX(30, "A", SFX_POLICE_RADIO_ROCKFORD);
	SETZONESFX(31, "A", SFX_POLICE_RADIO_ROCKFORD);
	SETZONESFX(32, "A", SFX_POLICE_RADIO_ROCKFORD);
	SETZONESFX(33, "A", SFX_POLICE_RADIO_ROCKFORD);
	SETZONESFX(34, "A", SFX_POLICE_RADIO_ROCKFORD);

#undef SETZONESFX

	SetShoresideValeLabels();
}

void
cAudioManager::InitialisePoliceRadio()
{
	m_sPoliceRadioQueue.Reset();
	for (int32 i = 0; i < ARRAY_SIZE(m_aCrimes); i++)
		m_aCrimes[i].type = CRIME_NONE;

	SampleManager.SetChannelReverbFlag(CHANNEL_POLICE_RADIO, FALSE);
	gSpecialSuspectLastSeenReport = FALSE;
	for (int32 i = 0; i < ARRAY_SIZE(gMinTimeToNextReport); i++)
		gMinTimeToNextReport[i] = m_FrameCounter;
}

static void
StopPoliceRadioChannel()
{
	if (SampleManager.GetChannelUsedFlag(CHANNEL_POLICE_RADIO)) SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
}

void
cAudioManager::ResetPoliceRadio()
{
	if (!m_bIsInitialised) return;
	StopPoliceRadioChannel();
	InitialisePoliceRadio();
}

void
cAudioManager::SetMissionScriptPoliceAudio(uint32 sfx)
{
	if (!m_bIsInitialised) return;
	if (g_nMissionAudioPlayingStatus != PLAY_STATUS_PLAYING) {
		g_nMissionAudioPlayingStatus = PLAY_STATUS_STOPPED;
		g_nMissionAudioSfx = sfx;
	}
}

int8
cAudioManager::GetMissionScriptPoliceAudioPlayingStatus()
{
	return g_nMissionAudioPlayingStatus;
}

static void
ReplaceCrimeForRadio(cAMCrime &crime)
{
	switch (crime.type) {
	case CRIME_PED_BURNED: crime.type = CRIME_HIT_PED; break;
	case CRIME_COP_BURNED: crime.type = CRIME_HIT_COP; break;
	case CRIME_VEHICLE_BURNED: crime.type = CRIME_STEAL_CAR; break;
	case CRIME_DESTROYED_CESSNA: crime.type = CRIME_SHOOT_HELI; break;
	default: break;
	}
}

static void
AnnounceCrime(cAudioManager *manager, cAMCrime &crime)
{
	manager->m_sPoliceRadioQueue.Add(manager->m_anRandomTable[4] % 3 + SFX_POLICE_RADIO_MESSAGE_NOISE_1);
	manager->m_sPoliceRadioQueue.Add(manager->m_anRandomTable[0] % 3 + SFX_WEVE_GOT);
	manager->m_sPoliceRadioQueue.Add(manager->m_anRandomTable[1] % 2 + SFX_A_10_1);
	ReplaceCrimeForRadio(crime);
	manager->m_sPoliceRadioQueue.Add(crime.type + SFX_CRIME_1 - 1);
	manager->m_sPoliceRadioQueue.Add(SFX_IN);
}

static bool
IsKnownAudioZone(int16 audioZoneId)
{
	return audioZoneId >= 0 && audioZoneId < NUMAUDIOZONES;
}

static bool
IsSecondOrThirdZoneOfShoresideVale(uint32 sampleIndex, CZone *zone)
{
	return sampleIndex == SFX_POLICE_RADIO_SHORESIDE_VALE &&
	       (strcmp(zone->name, SubZo2Label) == 0 || strcmp(zone->name, SubZo3Label) == 0);
}

static void
FindNextCrime(cAudioManager *audio, int &i)
{
	for (i = 0; i < ARRAY_SIZE(audio->m_aCrimes); i++) {
		if (audio->m_aCrimes[i].type != CRIME_NONE)
			break;
	}
}

static void
AddPlaceInZone(cAudioManager *audio, CZone *zone, const CVector &pos)
{
	float rangeX;
	float rangeY;
	float halfX;
	float halfY;
	float quarterX;
	float quarterY;
	bool8 processed = FALSE;

	rangeX = zone->maxx - zone->minx;
	rangeY = zone->maxy - zone->miny;
	halfX = 0.5f * rangeX + zone->minx;
	halfY = 0.5f * rangeY + zone->miny;
	quarterX = 0.25f * rangeX;
	quarterY = 0.25f * rangeY;

	if (pos.y > halfY + quarterY) {
		audio->m_sPoliceRadioQueue.Add(SFX_NORTH);
		processed = TRUE;
	} else if (pos.y < halfY - quarterY) {
		audio->m_sPoliceRadioQueue.Add(SFX_SOUTH);
		processed = TRUE;
	}

	if (pos.x > halfX + quarterX)
		audio->m_sPoliceRadioQueue.Add(SFX_EAST);
	else if (pos.x < halfX - quarterX)
		audio->m_sPoliceRadioQueue.Add(SFX_WEST);
	else if (!processed)
		audio->m_sPoliceRadioQueue.Add(SFX_CENTRAL);
}

bool8
cAudioManager::SetupCrimeReport()
{
	int16 audioZoneId;
	CZone *zone;
	int i;
	uint32 sampleIndex;

	if (MusicManager.m_nMusicMode == MUSICMODE_CUTSCENE) return FALSE;

	if (POLICE_RADIO_QUEUE_MAX_SAMPLES - m_sPoliceRadioQueue.m_nSamplesInQueue <= 9) {
		AgeCrimes();
		return TRUE;
	}

	FindNextCrime(this, i);

	if (i == ARRAY_SIZE(m_aCrimes)) return FALSE;
	audioZoneId = CTheZones::FindAudioZone(&m_aCrimes[i].position);
	if (IsKnownAudioZone(audioZoneId)) {
		zone = CTheZones::GetAudioZone(audioZoneId);
		for (int j = 0; j < NUMAUDIOZONES; j++) {
			if (strcmp(zone->name, ZoneSfx[j].m_aName) == 0) {
				sampleIndex = ZoneSfx[j].m_nSampleIndex;
				AnnounceCrime(this, m_aCrimes[i]);
				if (IsSecondOrThirdZoneOfShoresideVale(sampleIndex, zone)) {
					m_sPoliceRadioQueue.Add(SFX_NORTH);
					m_sPoliceRadioQueue.Add(SFX_EAST);
				} else {
					AddPlaceInZone(this, zone, m_aCrimes[i].position);

					m_sPoliceRadioQueue.Add(sampleIndex);
					m_sPoliceRadioQueue.Add(m_anRandomTable[2] % 3 + SFX_POLICE_RADIO_MESSAGE_NOISE_1);
					m_sPoliceRadioQueue.Add(TOTAL_AUDIO_SAMPLES);
				}
				break;
			}
		}
	}
	m_aCrimes[i].type = CRIME_NONE;
	AgeCrimes();
	return TRUE;
}

static bool
CanReportCrime(bool8 isInitialised)
{
	return isInitialised && MusicManager.m_nMusicMode != MUSICMODE_CUTSCENE && FindPlayerPed()->m_pWanted->GetWantedLevel() > 0;
}

static bool
IsTimeToReportCrime(cAudioManager *manager, eCrimeType type)
{
	return CanReportCrime(manager->m_bIsInitialised) &&
		(type > CRIME_NONE || type < NUM_CRIME_TYPES) && manager->m_FrameCounter >= gMinTimeToNextReport[type];
}

void
cAudioManager::ReportCrime(eCrimeType type, const CVector &pos)
{
	int32 lastCrime = ARRAY_SIZE(m_aCrimes);
	if (IsTimeToReportCrime(this, type)) {
		for (int32 i = 0; i < ARRAY_SIZE(m_aCrimes); i++) {
			if (m_aCrimes[i].type != CRIME_NONE) {
				if (m_aCrimes[i].type == type) {
					m_aCrimes[i].position = pos;
					m_aCrimes[i].timer = 0;
					return;
				}
			} else {
				lastCrime = i;
			}
		}

		if (lastCrime < ARRAY_SIZE(m_aCrimes)) {
			m_aCrimes[lastCrime].type = type;
			m_aCrimes[lastCrime].position = pos;
			m_aCrimes[lastCrime].timer = 0;
			gMinTimeToNextReport[type] = m_FrameCounter + 500;
		}
	}
}

static bool
IsNorthernShoresideVale(CZone *zone, uint32 sample)
{
	return sample == SFX_POLICE_RADIO_SHORESIDE_VALE &&
		(strcmp(zone->name, SubZo2Label) == 0 ||
		strcmp(zone->name, SubZo3Label) == 0);
}

static bool
IsPoliceRadioBusy(cAudioManager *audio)
{
	return MusicManager.m_nMusicMode == MUSICMODE_CUTSCENE || POLICE_RADIO_QUEUE_MAX_SAMPLES - audio->m_sPoliceRadioQueue.m_nSamplesInQueue <= 9;
}

static bool
IsZoneUnknown(int16 audioZone)
{
	return audioZone < 0 || audioZone >= NUMAUDIOZONES;
}

void
cAudioManager::PlaySuspectLastSeen(float x, float y, float z)
{
	int16 audioZone;
	CZone *zone;
	float rangeX;
	float rangeY;
	float halfX;
	float halfY;
	float quarterX;
	float quarterY;
	uint32 sample;
	bool8 processed = FALSE;
	CVector vec = CVector(x, y, z);

	if (!m_bIsInitialised) return;

	if (IsPoliceRadioBusy(this))
		return;

	audioZone = CTheZones::FindAudioZone(&vec);
	if (IsZoneUnknown(audioZone))
		return;

	zone = CTheZones::GetAudioZone(audioZone);
	for (int i = 0; i < NUMAUDIOZONES; i++) {
		if (strcmp(zone->name, ZoneSfx[i].m_aName) != 0)
			continue;

		sample = ZoneSfx[i].m_nSampleIndex;
		m_sPoliceRadioQueue.Add(m_anRandomTable[4] % 3 + SFX_POLICE_RADIO_MESSAGE_NOISE_1);
		m_sPoliceRadioQueue.Add(SFX_POLICE_RADIO_SUSPECT);
		m_sPoliceRadioQueue.Add(SFX_POLICE_RADIO_LAST_SEEN);
		m_sPoliceRadioQueue.Add(SFX_IN);
		if (IsNorthernShoresideVale(zone, sample)) {
			m_sPoliceRadioQueue.Add(SFX_NORTH);
			m_sPoliceRadioQueue.Add(SFX_EAST);
		} else {
			rangeX = zone->maxx - zone->minx;
			rangeY = zone->maxy - zone->miny;
			halfX = 0.5f * rangeX + zone->minx;
			halfY = 0.5f * rangeY + zone->miny;
			quarterX = 0.25f * rangeX;
			quarterY = 0.25f * rangeY;

			if (vec.y > halfY + quarterY) {
				m_sPoliceRadioQueue.Add(SFX_NORTH);
				processed = TRUE;
			} else if (vec.y < halfY - quarterY) {
				m_sPoliceRadioQueue.Add(SFX_SOUTH);
				processed = TRUE;
			}

			if (vec.x > halfX + quarterX)
				m_sPoliceRadioQueue.Add(SFX_EAST);
			else if (vec.x < halfX - quarterX)
				m_sPoliceRadioQueue.Add(SFX_WEST);
			else if (!processed)
				m_sPoliceRadioQueue.Add(SFX_CENTRAL);
		}
		m_sPoliceRadioQueue.Add(sample);
		m_sPoliceRadioQueue.Add(m_anRandomTable[2] % 3 + SFX_POLICE_RADIO_MESSAGE_NOISE_1);
		m_sPoliceRadioQueue.Add(TOTAL_AUDIO_SAMPLES);
		gSpecialSuspectLastSeenReport = TRUE;
		break;
	}
}

static void
AgeCrime(cAMCrime &crime)
{
	if (crime.type != CRIME_NONE) {
		if (++crime.timer > 1500) crime.type = CRIME_NONE;
	}
}

void
cAudioManager::AgeCrimes()
{
	for (uint8 i = 0; i < ARRAY_SIZE(m_aCrimes); i++) {
		AgeCrime(m_aCrimes[i]);
	}
}
