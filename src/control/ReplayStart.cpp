#include "common.h"
#ifdef GTA_REPLAY
#include "DMAudio.h"
#include "FileMgr.h"
#include "main.h"
#include "Replay.h"
#include "Skidmarks.h"
#include "Streaming.h"
#include "Zones.h"
#include "Camera.h"

void CReplay::TriggerPlaybackLastCoupleOfSeconds(uint32 start, const ReplayCameraPlace &place, uint32 slomo)
{
	if (Mode != MODE_RECORD)
		return;
	TriggerPlayback({ place.cam_mode, place.cam_x, place.cam_y, place.cam_z }, true);
	SlowMotion = slomo;
	bAllowLookAroundCam = false;
	if (!FastForwardToTime(CTimer::GetTimeInMilliseconds() - start))
		Mode = MODE_RECORD;
}

bool CReplay::FastForwardToTime(uint32 start)
{
	uint32 timer = 0;
	while (start > timer)
		if (PlayBackThisFrameInterpolation(&Playback, 1.0f, &timer))
			return false;
	return true;
}

void CReplay::FinishPlayback(void)
{
	if (Mode != MODE_PLAYBACK)
		return;
	EmptyAllPools();
	RestoreStuffFromMem();
	Mode = MODE_RECORD;
	if (bDoLoadSceneWhenDone){
		CVector v_ls(LoadSceneX, LoadSceneY, LoadSceneZ);
		CGame::currLevel = CTheZones::GetLevelFromPosition(&v_ls);
		CCollision::SortOutCollisionAfterLoad();
		CStreaming::LoadScene(v_ls);
	}
	bDoLoadSceneWhenDone = false;
	if (bPlayingBackFromFile){
		Init();
		MarkEverythingAsNew();
	}
	DMAudio.SetEffectsFadeVol(127);
	DMAudio.SetMusicFadeVol(127);
}

int CReplay::FindBufferBeingRecorded(void)
{
	int current;
	for (current = 0; current < NUM_REPLAYBUFFERS; current++)
		if (BufferStatus[current] == REPLAYBUFFER_RECORD)
			break;
	return current;
}

bool CReplay::HasReplayData(int first)
{
	return BufferStatus[first] == REPLAYBUFFER_RECORD || BufferStatus[first] == REPLAYBUFFER_PLAYBACK;
}

int CReplay::FindOldestBuffer(void)
{
	int current = FindBufferBeingRecorded();
	int first;
	for (first = (current + 1) % NUM_REPLAYBUFFERS; ; first = (first + 1) % NUM_REPLAYBUFFERS)
		if (HasReplayData(first))
			break;
	return first;
}

void CReplay::TriggerPlayback(const ReplayCameraPlace &place, bool load_scene)
{
	if (Mode != MODE_RECORD)
		return;
	CameraFixedX = place.cam_x;
	CameraFixedY = place.cam_y;
	CameraFixedZ = place.cam_z;
	Mode = MODE_PLAYBACK;
	FramesActiveLookAroundCam = 0;
	CameraMode = place.cam_mode;
	bAllowLookAroundCam = true;
	bPlayingBackFromFile = false;
	OldRadioStation = DMAudio.GetRadioInCar();
	DMAudio.ChangeMusicMode(MUSICMODE_FRONTEND);
	DMAudio.SetEffectsFadeVol(0);
	DMAudio.SetMusicFadeVol(0);
	int first = FindOldestBuffer();
	Playback.m_bSlot = first;
	Playback.m_nOffset = 0;
	Playback.m_pBase = Buffers[first];
	CObject::DeleteAllTempObjectsInArea(CVector(0.0f, 0.0f, 0.0f), 1000000.0f);
	StoreStuffInMem();
	EmptyPedsAndVehiclePools();
	SlowMotion = 1;
	CSkidmarks::Clear();
	StreamAllNecessaryCarsAndPeds();
	if (load_scene)
		bDoLoadSceneWhenDone = false;
	else{
		bDoLoadSceneWhenDone = true;
		LoadSceneX = TheCamera.GetPosition().x;
		LoadSceneY = TheCamera.GetPosition().y;
		LoadSceneZ = TheCamera.GetPosition().z;
		CVector ff_coord;
		FindFirstFocusCoordinate(&ff_coord);
		CGame::currLevel = CTheZones::GetLevelFromPosition(&ff_coord);
		CCollision::SortOutCollisionAfterLoad();
		CStreaming::LoadScene(ff_coord);
	}
	if (place.cam_mode == REPLAYCAMMODE_ASSTORED)
		TheCamera.CarZoomIndicator = CAM_ZOOM_CINEMATIC;
}

void
CReplay::WriteBuffers(int fw)
{
	int first = FindOldestBuffer();
	for(int i = first; ; i = (i + 1) % NUM_REPLAYBUFFERS){
		CFileMgr::Write(fw, (char*)Buffers[i], sizeof(Buffers[i]));
		if (BufferStatus[i] == REPLAYBUFFER_RECORD)
			break;
	}
}

void CReplay::SaveReplayToHD(void)
{
	CFileMgr::SetDirMyDocuments();
	int fw = CFileMgr::OpenFileForWriting("replay.rep");
#ifdef FIX_REPLAY_BUGS
	if (fw == 0) {
#else
	if (fw < 0){ // BUG?
#endif
		printf("Couldn't open replay.rep for writing");
		CFileMgr::SetDir("");
		return;
	}
	CFileMgr::Write(fw, "gta3_7f", sizeof("gta3_7f"));
	WriteBuffers(fw);
	CFileMgr::CloseFile(fw);
	CFileMgr::SetDir("");
}

void
CReplay::ReadBuffers(int fr)
{
	int slot;
	for (slot = 0; CFileMgr::Read(fr, (char*)Buffers[slot], sizeof(Buffers[slot])); slot++)
		BufferStatus[slot] = REPLAYBUFFER_PLAYBACK;
	BufferStatus[slot - 1] = REPLAYBUFFER_RECORD;
	while (slot < NUM_REPLAYBUFFERS)
		BufferStatus[slot++] = REPLAYBUFFER_UNUSED;
}

static bool
IsReplayFile(int fr)
{
	CFileMgr::Read(fr, gString, 8);
	return !strncmp(gString, "gta3_7f", sizeof("gta3_7f"));
}

void CReplay::PlayReplayFromHD(void)
{
	CFileMgr::SetDirMyDocuments();
	int fr = CFileMgr::OpenFile("replay.rep", "rb");
	if (fr == 0) {
		printf("Couldn't open replay.rep for reading");
#ifdef FIX_REPLAY_BUGS
	CFileMgr::SetDir("");
#endif
		return;
	}
	if (!IsReplayFile(fr)){
		CFileMgr::CloseFile(fr);
		printf("Wrong file type for replay");
		CFileMgr::SetDir("");
		return;
	}
	ReadBuffers(fr);
	CFileMgr::CloseFile(fr);
	CFileMgr::SetDir("");
	TriggerPlayback({ REPLAYCAMMODE_ASSTORED, 0.0f, 0.0f, 0.0f }, false);
	bPlayingBackFromFile = true;
	bAllowLookAroundCam = true;
	StreamAllNecessaryCarsAndPeds();
}

void CReplay::StreamCarsAndPedsOfBuffer(int slot)
{
	for (size_t offset = 0; Buffers[slot][offset] != REPLAYPACKET_END; offset += FindSizeOfPacket(Buffers[slot][offset])) {
		switch (Buffers[slot][offset]) {
		case REPLAYPACKET_VEHICLE:
			CStreaming::RequestModel(((tVehicleUpdatePacket*)&Buffers[slot][offset])->mi, 0);
			break;
		case REPLAYPACKET_PED_HEADER:
			CStreaming::RequestModel(((tPedHeaderPacket*)&Buffers[slot][offset])->mi, 0);
			break;
		default:
			break;
		}
	}
}

void CReplay::StreamAllNecessaryCarsAndPeds(void)
{
	for (int slot = 0; slot < NUM_REPLAYBUFFERS; slot++) {
		if (BufferStatus[slot] == REPLAYBUFFER_UNUSED)
			continue;
		StreamCarsAndPedsOfBuffer(slot);
	}
	CStreaming::LoadAllRequestedModels(false);
}

bool CReplay::FindFocusInBuffer(int slot, CVector *coord)
{
	for (size_t offset = 0; Buffers[slot][offset] != REPLAYPACKET_END; offset += FindSizeOfPacket(Buffers[slot][offset])) {
		if (Buffers[slot][offset] == REPLAYPACKET_GENERAL) {
			*coord = ((tGeneralPacket*)&Buffers[slot][offset])->player_pos;
			return true;
		}
	}
	return false;
}

void CReplay::FindFirstFocusCoordinate(CVector *coord)
{
	*coord = CVector(0.0f, 0.0f, 0.0f);
	for (int slot = 0; slot < NUM_REPLAYBUFFERS; slot++) {
		if (BufferStatus[slot] == REPLAYBUFFER_UNUSED)
			continue;
		if (FindFocusInBuffer(slot, coord))
			return;
	}
}

size_t CReplay::FindSizeOfPacket(uint8 type)
{
	struct tPacketSize
	{
		uint8 type;
		size_t size;
	};
	static const tPacketSize aPacketSizes[] = {
		{ REPLAYPACKET_END, 4 },
		{ REPLAYPACKET_VEHICLE, sizeof(tVehicleUpdatePacket) },
		{ REPLAYPACKET_PED_HEADER, sizeof(tPedHeaderPacket) },
		{ REPLAYPACKET_PED_UPDATE, sizeof(tPedUpdatePacket) },
		{ REPLAYPACKET_GENERAL, sizeof(tGeneralPacket) },
		{ REPLAYPACKET_CLOCK, sizeof(tClockPacket) },
		{ REPLAYPACKET_WEATHER, sizeof(tWeatherPacket) },
		{ REPLAYPACKET_ENDOFFRAME, 4 },
		{ REPLAYPACKET_TIMER, sizeof(tTimerPacket) },
		{ REPLAYPACKET_BULLET_TRACES, sizeof(tBulletTracePacket) },
	};

	for (const tPacketSize &packet : aPacketSizes) {
		if (packet.type == type)
			return packet.size;
	}
	assert(false);
	return 0;
}
#endif
