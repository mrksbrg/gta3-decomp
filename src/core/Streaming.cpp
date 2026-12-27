#include "common.h"

#include "General.h"
#include "Pad.h"
#include "Hud.h"
#include "Text.h"
#include "Clock.h"
#include "Renderer.h"
#include "ModelInfo.h"
#include "TxdStore.h"
#include "ModelIndices.h"
#include "Pools.h"
#include "Wanted.h"
#include "Directory.h"
#include "RwHelper.h"
#include "World.h"
#include "Entity.h"
#include "FileMgr.h"
#include "FileLoader.h"
#include "Zones.h"
#include "ZoneCull.h"
#include "Radar.h"
#include "Camera.h"
#include "Record.h"
#include "CarCtrl.h"
#include "Population.h"
#include "Gangs.h"
#include "CutsceneMgr.h"
#include "CdStream.h"
#include "Streaming.h"
#ifdef FIX_BUGS
#include "Replay.h"
#endif
#include "main.h"
#include "Frontend.h"
#include "Font.h"
#include "MemoryMgr.h"
#include "MemoryHeap.h"

bool CStreaming::ms_disableStreaming;
bool CStreaming::ms_bLoadingBigModel;
int32 CStreaming::ms_numModelsRequested;
CStreamingInfo CStreaming::ms_aInfoForModel[NUMSTREAMINFO];
CStreamingInfo CStreaming::ms_startLoadedList;
CStreamingInfo CStreaming::ms_endLoadedList;
CStreamingInfo CStreaming::ms_startRequestedList;
CStreamingInfo CStreaming::ms_endRequestedList;
int32 CStreaming::ms_oldSectorX;
int32 CStreaming::ms_oldSectorY;
int32 CStreaming::ms_streamingBufferSize;
#ifndef ONE_THREAD_PER_CHANNEL
int8 *CStreaming::ms_pStreamingBuffer[2];
#else
int8 *CStreaming::ms_pStreamingBuffer[4];
#endif
size_t CStreaming::ms_memoryUsed;
CStreamingChannel CStreaming::ms_channel[2];
int32 CStreaming::ms_channelError;
int32 CStreaming::ms_numVehiclesLoaded;
int32 CStreaming::ms_vehiclesLoaded[MAXVEHICLESLOADED];
int32 CStreaming::ms_lastVehicleDeleted;
CDirectory *CStreaming::ms_pExtraObjectsDir;
int32 CStreaming::ms_numPriorityRequests;
bool CStreaming::ms_hasLoadedLODs;
int32 CStreaming::ms_currentPedGrp;
int32 CStreaming::ms_currentPedLoading;
int32 CStreaming::ms_lastCullZone;
uint16 CStreaming::ms_loadedGangs;
uint16 CStreaming::ms_loadedGangCars;
int32 CStreaming::ms_imageOffsets[NUMCDIMAGES];
int32 CStreaming::ms_lastImageRead;
int32 CStreaming::ms_imageSize;
size_t CStreaming::ms_memoryAvailable;

int32 desiredNumVehiclesLoaded = 12;

CEntity *pIslandLODindustEntity;
CEntity *pIslandLODcomIndEntity;
CEntity *pIslandLODcomSubEntity;
CEntity *pIslandLODsubIndEntity;
CEntity *pIslandLODsubComEntity;
int32 islandLODindust;
int32 islandLODcomInd;
int32 islandLODcomSub;
int32 islandLODsubInd;
int32 islandLODsubCom;

bool
CStreamingInfo::GetCdPosnAndSize(uint32 &posn, uint32 &size)
{
	if(m_size == 0)
		return false;
	posn = m_position;
	size = m_size;
	return true;
}

void
CStreamingInfo::SetCdPosnAndSize(uint32 posn, uint32 size)
{
	m_position = posn;
	m_size = size;
}

void
CStreamingInfo::AddToList(CStreamingInfo *link)
{
	// Insert this after link
	m_next = link->m_next;
	m_prev = link;
	link->m_next = this;
	m_next->m_prev = this;
}

void
CStreamingInfo::RemoveFromList(void)
{
	m_next->m_prev = m_prev;
	m_prev->m_next = m_next;
	m_next = nil;
	m_prev = nil;
}

static void
RememberIslandLOD(CBuilding *building)
{
	if(building->GetModelIndex() == islandLODindust) pIslandLODindustEntity = building;
	if(building->GetModelIndex() == islandLODcomInd) pIslandLODcomIndEntity = building;
	if(building->GetModelIndex() == islandLODcomSub) pIslandLODcomSubEntity = building;
	if(building->GetModelIndex() == islandLODsubInd) pIslandLODsubIndEntity = building;
	if(building->GetModelIndex() == islandLODsubCom) pIslandLODsubComEntity = building;
}

static void
InitStreamInfoAndLists(void)
{
	int i;

	for(i = 0; i < NUMSTREAMINFO; i++){
		CStreaming::ms_aInfoForModel[i].m_loadState = STREAMSTATE_NOTLOADED;
		CStreaming::ms_aInfoForModel[i].m_next = nil;
		CStreaming::ms_aInfoForModel[i].m_prev = nil;
		CStreaming::ms_aInfoForModel[i].m_nextID = -1;
		CStreaming::ms_aInfoForModel[i].m_size = 0;
		CStreaming::ms_aInfoForModel[i].m_position = 0;
	}

	CStreaming::ms_channelError = -1;

	// init lists

	CStreaming::ms_startLoadedList.m_next = &CStreaming::ms_endLoadedList;
	CStreaming::ms_startLoadedList.m_prev = nil;
	CStreaming::ms_endLoadedList.m_prev = &CStreaming::ms_startLoadedList;
	CStreaming::ms_endLoadedList.m_next = nil;

	CStreaming::ms_startRequestedList.m_next = &CStreaming::ms_endRequestedList;
	CStreaming::ms_startRequestedList.m_prev = nil;
	CStreaming::ms_endRequestedList.m_prev = &CStreaming::ms_startRequestedList;
	CStreaming::ms_endRequestedList.m_next = nil;
}

static void
InitChannels(void)
{
	int i;

	CStreaming::ms_channel[0].state = CHANNELSTATE_IDLE;
	CStreaming::ms_channel[1].state = CHANNELSTATE_IDLE;
	for(i = 0; i < 4; i++){
		CStreaming::ms_channel[0].streamIds[i] = -1;
		CStreaming::ms_channel[0].offsets[i] = -1;
		CStreaming::ms_channel[1].streamIds[i] = -1;
		CStreaming::ms_channel[1].offsets[i] = -1;
	}
}

static void
MarkLoadedModelInfos(void)
{
	int i;

	for(i = 0; i < MODELINFOSIZE; i++){
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(i);
		if(mi && mi->GetRwObject()){
			CStreaming::ms_aInfoForModel[i].m_loadState = STREAMSTATE_LOADED;
			CStreaming::ms_aInfoForModel[i].m_flags = STREAMFLAGS_DONT_REMOVE;
			if(mi->IsSimple())
				((CSimpleModelInfo*)mi)->m_alpha = 255;
		}
	}
}

static void
MarkLoadedModels(void)
{
	int i;

	MarkLoadedModelInfos();

	for(i = 0; i < TXDSTORESIZE; i++)
		if(CTxdStore::GetSlot(i) && CTxdStore::GetSlot(i)->texDict)
			CStreaming::ms_aInfoForModel[i + STREAM_OFFSET_TXD].m_loadState = STREAMSTATE_LOADED;

}

static void
FindIslandLODs(void)
{
	int i;

	pIslandLODindustEntity = nil;
	pIslandLODcomIndEntity = nil;
	pIslandLODcomSubEntity = nil;
	pIslandLODsubIndEntity = nil;
	pIslandLODsubComEntity = nil;
	islandLODindust = -1;
	islandLODcomInd = -1;
	islandLODcomSub = -1;
	islandLODsubInd = -1;
	islandLODsubCom = -1;
        CModelInfo::GetModelInfo("IslandLODInd", &islandLODindust);
        CModelInfo::GetModelInfo("IslandLODcomIND", &islandLODcomInd);
        CModelInfo::GetModelInfo("IslandLODcomSUB", &islandLODcomSub);
        CModelInfo::GetModelInfo("IslandLODsubIND", &islandLODsubInd);
        CModelInfo::GetModelInfo("IslandLODsubCOM", &islandLODsubCom);

	for(i = CPools::GetBuildingPool()->GetSize()-1; i >= 0; i--){
		CBuilding *building = CPools::GetBuildingPool()->GetSlot(i);
		if(building == nil)
			continue;
		RememberIslandLOD(building);
	}
}

void
CStreaming::Init2(void)
{
	int i;

	InitStreamInfoAndLists();

	// init misc

	ms_oldSectorX = 0;
	ms_oldSectorY = 0;
	ms_streamingBufferSize = 0;
	ms_disableStreaming = false;
	ms_memoryUsed = 0;
	ms_bLoadingBigModel = false;

	// init channels

	InitChannels();

	// init stream info, mark things that are already loaded

	MarkLoadedModels();

	for(i = 0; i < MAXVEHICLESLOADED; i++)
		ms_vehiclesLoaded[i] = -1;
	ms_numVehiclesLoaded = 0;

	ms_pExtraObjectsDir = new CDirectory(EXTRADIRSIZE);
	ms_numPriorityRequests = 0;
	ms_hasLoadedLODs = true;
	ms_currentPedGrp = -1;
	ms_lastCullZone = -1;		// unused because RemoveModelsNotVisibleFromCullzone is gone
	ms_loadedGangs = 0;
	ms_currentPedLoading = 8;	// unused, whatever it is

	LoadCdDirectory();

	// allocate streaming buffers
	if(ms_streamingBufferSize & 1) ms_streamingBufferSize++;
#ifndef ONE_THREAD_PER_CHANNEL
	ms_pStreamingBuffer[0] = (int8*)RwMallocAlign(ms_streamingBufferSize*CDSTREAM_SECTOR_SIZE, CDSTREAM_SECTOR_SIZE);
	ms_streamingBufferSize /= 2;
	ms_pStreamingBuffer[1] = ms_pStreamingBuffer[0] + ms_streamingBufferSize*CDSTREAM_SECTOR_SIZE;
#else
	ms_pStreamingBuffer[0] = (int8*)RwMallocAlign(ms_streamingBufferSize*2*CDSTREAM_SECTOR_SIZE, CDSTREAM_SECTOR_SIZE);
	ms_streamingBufferSize /= 2;
	ms_pStreamingBuffer[1] = ms_pStreamingBuffer[0] + ms_streamingBufferSize*CDSTREAM_SECTOR_SIZE;
	ms_pStreamingBuffer[2] = ms_pStreamingBuffer[1] + ms_streamingBufferSize*CDSTREAM_SECTOR_SIZE;
	ms_pStreamingBuffer[3] = ms_pStreamingBuffer[2] + ms_streamingBufferSize*CDSTREAM_SECTOR_SIZE;
#endif
	debug("Streaming buffer size is %d sectors", ms_streamingBufferSize);

	// PC only, figure out how much memory we got
#ifdef GTA_PC
#define MB (1024*1024)

	extern size_t _dwMemAvailPhys;
	ms_memoryAvailable = (_dwMemAvailPhys - 10*MB)/2;
	if(ms_memoryAvailable < 50*MB)
		ms_memoryAvailable = 50*MB;
	desiredNumVehiclesLoaded = (int32)((ms_memoryAvailable / MB - 50) / 3 + 12);
	if(desiredNumVehiclesLoaded > MAXVEHICLESLOADED)
		desiredNumVehiclesLoaded = MAXVEHICLESLOADED;
	debug("Memory allocated to Streaming is %zuMB", ms_memoryAvailable/MB); // original modifier was %d
#undef MB
#endif

	// find island LODs

	FindIslandLODs();
}

void
CStreaming::Init(void)
{
#ifdef USE_TXD_CDIMAGE
	int txdHandle = CFileMgr::OpenFile("MODELS\\TXD.IMG", "r");
	if (txdHandle)
		CFileMgr::CloseFile(txdHandle);
	if (!CheckVideoCardCaps() && txdHandle) {
		CdStreamAddImage("MODELS\\TXD.IMG");
		CStreaming::Init2();
	} else {
		CStreaming::Init2();
		if (CreateTxdImageForVideoCard()) {
			CStreaming::Shutdown();
			CdStreamAddImage("MODELS\\TXD.IMG");
			CStreaming::Init2();
		}
	}
#else
	CStreaming::Init2();
#endif
}

void
CStreaming::Shutdown(void)
{
	RwFreeAlign(ms_pStreamingBuffer[0]);
	ms_streamingBufferSize = 0;
	if(ms_pExtraObjectsDir){
		delete ms_pExtraObjectsDir;
#ifdef FIX_BUGS
		ms_pExtraObjectsDir = nil;
#endif
	}
}

#ifndef MASTER
uint64 timeProcessingTXD;
uint64 timeProcessingDFF;
#endif

static bool
CanStreamTraffic(bool requestedSubway)
{
	return !CStreaming::ms_disableStreaming &&
		!CCutsceneMgr::IsRunning() &&
		!requestedSubway &&
		!CGame::playingIntro &&
		CStreaming::ms_numModelsRequested < 5 &&
		!CRenderer::m_loadingPriority;
}

static bool
IsTrainUnderground(CEntity *train)
{
	return train && train->GetPosition().z < 0.0f;
}

#ifndef MASTER
static bool
IsBufferStateWanted(void)
{
	return CPad::GetPad(1)->GetLeftShoulder1JustDown() && CPad::GetPad(1)->GetRightShoulder1() && CPad::GetPad(1)->GetRightShoulder2();
}
#endif

static void
StreamAroundPlayer(bool requestedSubway)
{
	if(CanStreamTraffic(requestedSubway)
#ifdef FIX_BUGS
		&& !CReplay::IsPlayingBack()
#endif
		){
		CStreaming::StreamVehiclesAndPeds();
		CStreaming::StreamZoneModels(FindPlayerCoors());
	}
}

void
CStreaming::Update(void)
{
	CEntity *train;
	CStreamingInfo *si, *prev;
	bool requestedSubway = false;

#ifndef MASTER
	timeProcessingTXD = 0;
	timeProcessingDFF = 0;
#endif

	UpdateMemoryUsed();

	if(ms_channelError != -1){
		RetryLoadFile(ms_channelError);
		return;
	}

	if(CTimer::GetIsPaused())
		return;

	train = FindPlayerTrain();
	if(IsTrainUnderground(train)){
		RequestSubway();
		requestedSubway = true;
	}else if(!ms_disableStreaming)
		AddModelsToRequestList(TheCamera.GetPosition());

	DeleteFarAwayRwObjects(TheCamera.GetPosition());

	StreamAroundPlayer(requestedSubway);

	LoadRequestedModels();

#ifndef MASTER
	if (IsBufferStateWanted())
		PrintStreamingBufferState();

	// TODO: PrintRequestList
	//if (CPad::GetPad(1)->GetLeftShoulder2JustDown() && CPad::GetPad(1)->GetRightShoulder1() && CPad::GetPad(1)->GetRightShoulder2())
	//	PrintRequestList();
#endif

	for(si = ms_endRequestedList.m_prev; si != &ms_startRequestedList; si = prev){
		prev = si->m_prev;
		if((si->m_flags & (STREAMFLAGS_KEEP_IN_MEMORY|STREAMFLAGS_PRIORITY)) == 0)
			RemoveModel(si - ms_aInfoForModel);
	}
}

static void
AddToCdChain(int id, CDirectory::DirectoryInfo &direntry, int imgSelector, int &lastID)
{
	direntry.offset |= imgSelector;
	CStreaming::ms_aInfoForModel[id].SetCdPosnAndSize(direntry.offset, direntry.size);
	if(lastID != -1)
		CStreaming::ms_aInfoForModel[lastID].m_nextID = id;
	lastID = id;
}

void
CStreaming::LoadCdDirectory(void)
{
	char dirname[132];
	int i;

#ifdef GTA_PC
	ms_imageOffsets[0] = 0;
	ms_imageOffsets[1] = -1;
	ms_imageOffsets[2] = -1;
	ms_imageOffsets[3] = -1;
	ms_imageOffsets[4] = -1;
	ms_imageOffsets[5] = -1;
	ms_imageOffsets[6] = -1;
	ms_imageOffsets[7] = -1;
	ms_imageOffsets[8] = -1;
	ms_imageOffsets[9] = -1;
	ms_imageOffsets[10] = -1;
	ms_imageOffsets[11] = -1;
	ms_imageSize = GetGTA3ImgSize();
	// PS2 uses CFileMgr::GetCdFile on all IMG files to fill the array
#endif

	i = CdStreamGetNumImages();
	while(i-- >= 1){
		strcpy(dirname, CdStreamGetImageName(i));
		strncpy(strrchr(dirname, '.') + 1, "DIR", 3);
		LoadCdDirectory(dirname, i);
	}

	ms_lastImageRead = 0;
	ms_imageSize /= CDSTREAM_SECTOR_SIZE;
}

static void
TrimEntryName(const CDirectory::DirectoryInfo &direntry, char *dot)
{
	if(dot) *dot = '\0';
	if(direntry.size > (uint32)CStreaming::ms_streamingBufferSize)
		CStreaming::ms_streamingBufferSize = direntry.size;
}

static bool
IsTxdExtension(char *dot)
{
	return !CGeneral::faststrcmp(dot+1, "TXD") || !CGeneral::faststrcmp(dot+1, "txd");
}

static void
AddTxdToCdChain(CDirectory::DirectoryInfo &direntry, const char *dirname, int imgSelector, int &lastID)
{
	int txdId;
	uint32 posn, size;

	txdId = CTxdStore::FindTxdSlot(direntry.name);
	if(txdId == -1)
		txdId = CTxdStore::AddTxdSlot(direntry.name);
	if(CStreaming::ms_aInfoForModel[txdId + STREAM_OFFSET_TXD].GetCdPosnAndSize(posn, size)){
		debug("%s appears more than once in %s\n", direntry.name, dirname);
		lastID = -1;
	}else{
		AddToCdChain(txdId + STREAM_OFFSET_TXD, direntry, imgSelector, lastID);
	}
}

void
CStreaming::LoadCdDirectory(const char *dirname, int n)
{
	int fd, lastID, imgSelector;
	int modelId;
	uint32 posn, size;
	CDirectory::DirectoryInfo direntry;
	char *dot;

	lastID = -1;
	fd = CFileMgr::OpenFile(dirname, "rb");
	assert(fd > 0);

	imgSelector = n<<24;
	assert(sizeof(direntry) == 32);
	while(CFileMgr::Read(fd, (char*)&direntry, sizeof(direntry))){
		dot = strchr(direntry.name, '.');
		assert(dot);
		TrimEntryName(direntry, dot);

		if(!CGeneral::faststrcmp(dot+1, "DFF") || !CGeneral::faststrcmp(dot+1, "dff")){
			if(CModelInfo::GetModelInfo(direntry.name, &modelId)){
				if(ms_aInfoForModel[modelId].GetCdPosnAndSize(posn, size)){
					debug("%s appears more than once in %s\n", direntry.name, dirname);
					lastID = -1;
				}else{
					AddToCdChain(modelId, direntry, imgSelector, lastID);
				}
			}else{
#ifdef FIX_BUGS
				// remember which cdimage this came from
				ms_pExtraObjectsDir->AddItem(direntry, n);
#else
				ms_pExtraObjectsDir->AddItem(direntry);
#endif
				lastID = -1;
			}
		}else if(IsTxdExtension(dot)){
			AddTxdToCdChain(direntry, dirname, imgSelector, lastID);
		}else
			lastID = -1;
	}

	CFileMgr::CloseFile(fd);
}





static void
StopModelFade(int32 id)
{
	CSimpleModelInfo *mi;

	if(CStreaming::ms_aInfoForModel[id].m_flags & STREAMFLAGS_NOFADE && id < STREAM_OFFSET_TXD){
		mi = (CSimpleModelInfo*)CModelInfo::GetModelInfo(id);
		if(mi->IsSimple())
			mi->m_alpha = 255;
	}
}

static void
ReinsertIntoLoadedList(int32 id)
{
	if(CStreaming::ms_aInfoForModel[id].m_next){
		CStreaming::ms_aInfoForModel[id].RemoveFromList();
		if((CStreaming::ms_aInfoForModel[id].m_flags & STREAMFLAGS_CANT_REMOVE) == 0)
			CStreaming::ms_aInfoForModel[id].AddToList(&CStreaming::ms_startLoadedList);
	}
}

static void
AddToRequestedList(int32 id, int32 flags)
{
	if(CStreaming::ms_aInfoForModel[id].m_loadState == STREAMSTATE_NOTLOADED){
		if(id < STREAM_OFFSET_TXD)
			CStreaming::RequestTxd(CModelInfo::GetModelInfo(id)->GetTxdSlot(), flags);
		CStreaming::ms_aInfoForModel[id].AddToList(&CStreaming::ms_startRequestedList);
		CStreaming::ms_numModelsRequested++;
		if(flags & STREAMFLAGS_PRIORITY)
			CStreaming::ms_numPriorityRequests++;
	}
}

void
CStreaming::RequestModel(int32 id, int32 flags)
{
	if(ms_aInfoForModel[id].m_loadState == STREAMSTATE_INQUEUE){
		// updgrade to priority
		if(flags & STREAMFLAGS_PRIORITY && !ms_aInfoForModel[id].IsPriority()){
			ms_numPriorityRequests++;
			ms_aInfoForModel[id].m_flags |= STREAMFLAGS_PRIORITY;
		}
	}else if(ms_aInfoForModel[id].m_loadState != STREAMSTATE_NOTLOADED){
		flags &= ~STREAMFLAGS_PRIORITY;
	}
	ms_aInfoForModel[id].m_flags |= flags;

	if(ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED){
		// Already loaded, only check changed flags

		StopModelFade(id);

		// reinsert into list
		ReinsertIntoLoadedList(id);
	}else if(ms_aInfoForModel[id].m_loadState == STREAMSTATE_NOTLOADED ||
	         ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED){	// how can this be true again?

		AddToRequestedList(id, flags);

		ms_aInfoForModel[id].m_loadState = STREAMSTATE_INQUEUE;
		ms_aInfoForModel[id].m_flags = flags;
	}
}

void
CStreaming::RequestSubway(void)
{
	RequestModel(MI_SUBWAY1, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY2, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY3, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY4, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY5, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY6, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY7, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY8, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY9, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY10, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY11, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY12, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY13, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY14, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY15, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY16, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY17, STREAMFLAGS_NOFADE);
	RequestModel(MI_SUBWAY18, STREAMFLAGS_NOFADE);

	switch(CGame::currLevel){
	case LEVEL_INDUSTRIAL:
		RequestModel(MI_SUBPLATFORM_IND, STREAMFLAGS_NOFADE);
		break;
	case LEVEL_COMMERCIAL:
		if(FindPlayerTrain()->GetPosition().y < -700.0f){
			RequestModel(MI_SUBPLATFORM_COMS, STREAMFLAGS_NOFADE);
			RequestModel(MI_SUBPLATFORM_COMS2, STREAMFLAGS_NOFADE);
		}else{
			RequestModel(MI_SUBPLATFORM_COMN, STREAMFLAGS_NOFADE);
		}
		break;
	case LEVEL_SUBURBAN:
		RequestModel(MI_SUBPLATFORM_SUB, STREAMFLAGS_NOFADE);
		RequestModel(MI_SUBPLATFORM_SUB2, STREAMFLAGS_NOFADE);
		break;
	default: break;
	}
}




void
CStreaming::RequestSpecialModel(int32 modelId, const char *modelName, int32 flags)
{
	CBaseModelInfo *mi;
	int txdId;
	char oldName[48];
	uint32 pos, size;

	mi = CModelInfo::GetModelInfo(modelId);
	if(!CGeneral::faststrcmp(mi->GetModelName(), modelName)){
		// Already have the correct name, just request it
		RequestModel(modelId, flags);
		return;
	}

	strcpy(oldName, mi->GetModelName());
	mi->SetModelName(modelName);

	// What exactly is going on here?
	if(CModelInfo::GetModelInfo(oldName, nil)){
		txdId = CTxdStore::FindTxdSlot(oldName);
		if(txdId != -1 && CTxdStore::GetSlot(txdId)->texDict){
			CTxdStore::AddRef(txdId);
			RemoveModel(modelId);
			CTxdStore::RemoveRefWithoutDelete(txdId);
		}else
			RemoveModel(modelId);
	}else
		RemoveModel(modelId);

	bool found = ms_pExtraObjectsDir->FindItem(modelName, pos, size);
	assert(found);
	mi->ClearTexDictionary();
	if(CTxdStore::FindTxdSlot(modelName) == -1)
		mi->SetTexDictionary("generic");
	else
		mi->SetTexDictionary(modelName);
	ms_aInfoForModel[modelId].SetCdPosnAndSize(pos, size);
	RequestModel(modelId, flags);
}

void
CStreaming::RequestSpecialChar(int32 charId, const char *modelName, int32 flags)
{
	RequestSpecialModel(charId + MI_SPECIAL01, modelName, flags);
}

bool
CStreaming::HasSpecialCharLoaded(int32 id)
{
	return HasModelLoaded(id + MI_SPECIAL01);
}

void
CStreaming::SetMissionDoesntRequireSpecialChar(int32 id)
{
	return SetMissionDoesntRequireModel(id + MI_SPECIAL01);
}

void
CStreaming::DecrementRef(int32 id)
{
	ms_numModelsRequested--;
	if(ms_aInfoForModel[id].IsPriority()){
		ms_aInfoForModel[id].m_flags &= ~STREAMFLAGS_PRIORITY;
		ms_numPriorityRequests--;
	}
}

static void
RemoveFromChannels(int32 id)
{
	int i;
	for(i = 0; i < 4; i++){
		if(CStreaming::ms_channel[0].streamIds[i] == id)
			CStreaming::ms_channel[0].streamIds[i] = -1;
		if(CStreaming::ms_channel[1].streamIds[i] == id)
			CStreaming::ms_channel[1].streamIds[i] = -1;
	}
}

static void
RemoveFromQueueOrChannels(int32 id)
{
	if(CStreaming::ms_aInfoForModel[id].m_next){
		// Remove from list, model is neither loaded nor requested
		if(CStreaming::ms_aInfoForModel[id].m_loadState == STREAMSTATE_INQUEUE)
			CStreaming::DecrementRef(id);
		CStreaming::ms_aInfoForModel[id].RemoveFromList();
	}else if(CStreaming::ms_aInfoForModel[id].m_loadState == STREAMSTATE_READING){
		RemoveFromChannels(id);
	}
}

static void
DeleteModelOrTxd(int32 id)
{
	if(id < STREAM_OFFSET_TXD)
		CModelInfo::GetModelInfo(id)->DeleteRwObject();
	else
		CTxdStore::RemoveTxd(id - STREAM_OFFSET_TXD);
}

void
CStreaming::RemoveModel(int32 id)
{

	if(ms_aInfoForModel[id].m_loadState == STREAMSTATE_NOTLOADED)
		return;

	if(ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED){
		DeleteModelOrTxd(id);
#ifdef USE_CUSTOM_ALLOCATOR
		UpdateMemoryUsed();
#else
		ms_memoryUsed -= ms_aInfoForModel[id].GetCdSize()*CDSTREAM_SECTOR_SIZE;
#endif
	}

	RemoveFromQueueOrChannels(id);

	if(ms_aInfoForModel[id].m_loadState == STREAMSTATE_STARTED){
		if(id < STREAM_OFFSET_TXD)
			RpClumpGtaCancelStream();
		else
			CTxdStore::RemoveTxd(id - STREAM_OFFSET_TXD);
#ifdef USE_CUSTOM_ALLOCATOR
		UpdateMemoryUsed();
#endif
	}

	ms_aInfoForModel[id].m_loadState = STREAMSTATE_NOTLOADED;
}









static bool
IsUnused(int streamId)
{
	if(streamId < STREAM_OFFSET_TXD)
		return CModelInfo::GetModelInfo(streamId)->GetNumRefs() == 0;
	return CTxdStore::GetNumRefs(streamId - STREAM_OFFSET_TXD) == 0 &&
	       !CStreaming::IsTxdUsedByRequestedModels(streamId - STREAM_OFFSET_TXD);
}

bool
CStreaming::RemoveLeastUsedModel(void)
{
	CStreamingInfo *si;
	int streamId;

	for(si = ms_endLoadedList.m_prev; si != &ms_startLoadedList; si = si->m_prev){
		streamId = si - ms_aInfoForModel;
		if(IsUnused(streamId)){
			RemoveModel(streamId);
			return true;
		}
	}
	return ms_numVehiclesLoaded > 7 && RemoveLoadedVehicle();
}

static bool
IsKeptButUnused(int i)
{
	return CStreaming::ms_aInfoForModel[i].m_loadState == STREAMSTATE_LOADED &&
		CStreaming::ms_aInfoForModel[i].m_flags & STREAMFLAGS_DONT_REMOVE &&
		 CModelInfo::GetModelInfo(i)->GetNumRefs() == 0;
}

void
CStreaming::RemoveAllUnusedModels(void)
{
	int i;

	for(i = 0; i < MAXVEHICLESLOADED; i++)
		RemoveLoadedVehicle();

	for(i = NUM_DEFAULT_MODELS; i < MODELINFOSIZE; i++){
		if(IsKeptButUnused(i)) {
			RemoveModel(i);
			ms_aInfoForModel[i].m_loadState = STREAMSTATE_NOTLOADED;
		}
	}
}

bool
CStreaming::RemoveReferencedTxds(size_t mem)
{
	CStreamingInfo *si, *prev;
	int streamId;

	for(si = ms_endLoadedList.m_prev; si != &ms_startLoadedList; si = prev){
		prev = si->m_prev;
		streamId = si - ms_aInfoForModel;
		if(streamId >= STREAM_OFFSET_TXD &&
		   CTxdStore::GetNumRefs(streamId-STREAM_OFFSET_TXD) == 0){
			RemoveModel(streamId);
			if(ms_memoryUsed < mem)
				return true;
		}
	}
	return false;
}

void
CStreaming::RemoveUnusedModelsInLoadedList(void)
{
	// empty
}

static bool
IsTxdUsedByModel(int streamId, int32 txdId)
{
	return streamId != -1 && streamId < STREAM_OFFSET_TXD &&
	       CModelInfo::GetModelInfo(streamId)->GetTxdSlot() == txdId;
}

static bool
IsTxdUsedByChannels(int32 txdId)
{
	int streamId;
	int i;

	for(i = 0; i < 4; i++){
		streamId = CStreaming::ms_channel[0].streamIds[i];
		if(IsTxdUsedByModel(streamId, txdId))
			return true;
		streamId = CStreaming::ms_channel[1].streamIds[i];
		if(IsTxdUsedByModel(streamId, txdId))
			return true;
	}

	return false;
}

bool
CStreaming::IsTxdUsedByRequestedModels(int32 txdId)
{
	CStreamingInfo *si;
	int streamId;

	for(si = ms_startRequestedList.m_next; si != &ms_endRequestedList; si = si->m_next){
		streamId = si - ms_aInfoForModel;
		if(streamId < STREAM_OFFSET_TXD &&
		   CModelInfo::GetModelInfo(streamId)->GetTxdSlot() == txdId)
			return true;
	}

	return IsTxdUsedByChannels(txdId);
}



bool
CStreaming::IsObjectInCdImage(int32 id)
{
	uint32 posn, size;
	return ms_aInfoForModel[id].GetCdPosnAndSize(posn, size);
}


static bool
IsFreeOfScript(int32 id)
{
	return (id >= STREAM_OFFSET_TXD || CModelInfo::GetModelInfo(id)->GetModelType() != MITYPE_VEHICLE) &&
		(CStreaming::ms_aInfoForModel[id].m_flags & STREAMFLAGS_SCRIPTOWNED) == 0;
}

void
CStreaming::SetModelIsDeletable(int32 id)
{
	ms_aInfoForModel[id].m_flags &= ~STREAMFLAGS_DONT_REMOVE;
	if (IsFreeOfScript(id)){
		if(ms_aInfoForModel[id].m_loadState != STREAMSTATE_LOADED)
			RemoveModel(id);
		else if(ms_aInfoForModel[id].m_next == nil)
			ms_aInfoForModel[id].AddToList(&ms_startLoadedList);
	}
}

void
CStreaming::SetModelTxdIsDeletable(int32 id)
{
	SetModelIsDeletable(CModelInfo::GetModelInfo(id)->GetTxdSlot() + STREAM_OFFSET_TXD);
}

static bool
CanBeRemoved(int32 id)
{
	return (id >= STREAM_OFFSET_TXD || CModelInfo::GetModelInfo(id)->GetModelType() != MITYPE_VEHICLE) &&
		(CStreaming::ms_aInfoForModel[id].m_flags & STREAMFLAGS_DONT_REMOVE) == 0;
}

void
CStreaming::SetMissionDoesntRequireModel(int32 id)
{
	ms_aInfoForModel[id].m_flags &= ~STREAMFLAGS_SCRIPTOWNED;
	if (CanBeRemoved(id)){
		if(ms_aInfoForModel[id].m_loadState != STREAMSTATE_LOADED)
			RemoveModel(id);
		else if(ms_aInfoForModel[id].m_next == nil)
			ms_aInfoForModel[id].AddToList(&ms_startLoadedList);
	}
}











/*
 * Streaming buffer size is half of the largest file.
 * Files larger than the buffer size can only be loaded by channel 0,
 * which then uses both buffers, while channel 1 is idle.
 * ms_bLoadingBigModel is set to true to indicate this state.
 */






// Let's load models in 4 threads; when one of them becomes idle, process the file, and fill thread with another file. Unfortunately processing models are still single-threaded.
// Currently only supported on POSIX streamer.
// WIP - some files are loaded swapped (CdStreamPosix problem?)




void
CStreaming::ImGonnaUseStreamingMemory(void)
{
	PUSH_MEMID(MEMID_STREAM);
}

void
CStreaming::IHaveUsedStreamingMemory(void)
{
	POP_MEMID();
	UpdateMemoryUsed();
}

void
CStreaming::UpdateMemoryUsed(void)
{
#ifdef USE_CUSTOM_ALLOCATOR
	ms_memoryUsed =
		gMainHeap.GetMemoryUsed(MEMID_STREAM) +
		gMainHeap.GetMemoryUsed(MEMID_STREAM_MODELS) +
		gMainHeap.GetMemoryUsed(MEMID_STREAM_TEXUTRES);
#endif
}
















#ifdef FIX_BUGS
static void
ChooseAvailableMemory(void)
{
#define MB (1024 * 1024)
	extern size_t _dwMemAvailPhys;
	CStreaming::ms_memoryAvailable = (_dwMemAvailPhys - 10 * MB) / 2;
	if(CStreaming::ms_memoryAvailable < 50 * MB) CStreaming::ms_memoryAvailable = 50 * MB;
#undef MB
}
#endif

void
CStreaming::MakeSpaceFor(int32 size)
{
#ifdef FIX_BUGS
	if(ms_memoryAvailable == 0) {
		ChooseAvailableMemory();
	}
#endif
	while(ms_memoryUsed >= ms_memoryAvailable - size)
		if(!RemoveLeastUsedModel()) {
			DeleteRwObjectsBehindCamera(ms_memoryAvailable - size);
			return;
		}
}

void
CStreaming::LoadScene(const CVector &pos)
{
	CStreamingInfo *si, *prev;
	eLevelName level;

	level = CTheZones::GetLevelFromPosition(&pos);
	debug("Start load scene\n");
	for(si = ms_endRequestedList.m_prev; si != &ms_startRequestedList; si = prev){
		prev = si->m_prev;
		if((si->m_flags & (STREAMFLAGS_KEEP_IN_MEMORY|STREAMFLAGS_PRIORITY)) == 0)
			RemoveModel(si - ms_aInfoForModel);
	}
	CRenderer::m_loadingPriority = false;
	CCullZones::ForceCullZoneCoors(pos);
	DeleteAllRwObjects();
	AddModelsToRequestList(pos);
	CRadar::StreamRadarSections(pos);
	RemoveUnusedBigBuildings(level);
	RequestBigBuildings(level);
	LoadAllRequestedModels(false);
	debug("End load scene\n");
}

void
CStreaming::MemoryCardSave(uint8 *buf, uint32 *size)
{
	int i;

	*size = NUM_DEFAULT_MODELS;
	for(i = 0; i < NUM_DEFAULT_MODELS; i++)
		if(ms_aInfoForModel[i].m_loadState == STREAMSTATE_LOADED)
			buf[i] = ms_aInfoForModel[i].m_flags;
		else
			buf[i] = 0xFF;
}

void 
CStreaming::MemoryCardLoad(uint8 *buf, uint32 size)
{
	uint32 i;

	assert(size == NUM_DEFAULT_MODELS);
	for(i = 0; i < size; i++)
		if(ms_aInfoForModel[i].m_loadState == STREAMSTATE_LOADED)
			if(buf[i] != 0xFF)
				ms_aInfoForModel[i].m_flags = buf[i];
}

void
CStreaming::UpdateForAnimViewer(void)
{
	if (CStreaming::ms_channelError == -1) {
		CStreaming::AddModelsToRequestList(CVector(0.0f, 0.0f, 0.0f));
		CStreaming::LoadRequestedModels();
		sprintf(gString, "Requested %d, memory size %zuK\n", CStreaming::ms_numModelsRequested, 2 * CStreaming::ms_memoryUsed); // original modifier was %d
	}
	else {
		CStreaming::RetryLoadFile(CStreaming::ms_channelError);
	}
}


static void
PrintLoadedModels(char str[128], wchar wstr[128], int &modelIndex, int &j)
{
	uint32 offset;
	uint32 size;
	if (modelIndex < NUMSTREAMINFO) {
		int y = 24;
		for ( ; j < 34 && modelIndex < NUMSTREAMINFO; modelIndex++) {
			CStreamingInfo *streamingInfo = &CStreaming::ms_aInfoForModel[modelIndex];
			CBaseModelInfo *modelInfo = CModelInfo::GetModelInfo(modelIndex);
			if (streamingInfo->m_loadState != STREAMSTATE_LOADED || !streamingInfo->GetCdPosnAndSize(offset, size))
				continue;

			if (modelIndex >= STREAM_OFFSET_TXD)
				sprintf(str, "txd %s, refs %d, size %dK, flags 0x%x", CTxdStore::GetTxdName(modelIndex - STREAM_OFFSET_TXD),
				        CTxdStore::GetNumRefs(modelIndex - STREAM_OFFSET_TXD), 2 * size, streamingInfo->m_flags);
			else
				sprintf(str, "model %d,%s, refs%d, size%dK, flags%x", modelIndex, modelInfo->GetModelName(), modelInfo->GetNumRefs(), 2 * size,
				        streamingInfo->m_flags);
			AsciiToUnicode(str, wstr);
			CFont::PrintString(24.0f, y, wstr);
			y += 12;
			j++;
		}
	}
}

void
CStreaming::PrintStreamingBufferState()
{
	char str[128];
	wchar wstr[128];

	CTimer::Stop();
	int i = 0;
	while (i < NUMSTREAMINFO) {
		while (true) {
			int j = 0;
			DoRWStuffStartOfFrame(50, 50, 50, 0, 0, 0, 255);
			CPad::UpdatePads();
			CSprite2d::InitPerFrame();
			CFont::InitPerFrame();
			DefinedState();

			CRect unusedRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
			CRGBA unusedColor(255, 255, 255, 255);
			CFont::SetFontStyle(FONT_BANK);
			CFont::SetBackgroundOff();
			CFont::SetWrapx(DEFAULT_SCREEN_WIDTH);
			CFont::SetScale(0.5f, 0.75f);
			CFont::SetCentreOff();
			CFont::SetCentreSize(DEFAULT_SCREEN_WIDTH);
			CFont::SetJustifyOff();
			CFont::SetColor(CRGBA(200, 200, 200, 200));
			CFont::SetBackGroundOnlyTextOff();
			int modelIndex = i;
			PrintLoadedModels(str, wstr, modelIndex, j);

			if (CPad::GetPad(1)->GetCrossJustDown())
				i = modelIndex;

			if (!CPad::GetPad(1)->GetTriangleJustDown())
				break;

			i = 0;
			CFont::DrawFonts();
			DoRWStuffEndOfFrame();
		}
		CFont::DrawFonts();
		DoRWStuffEndOfFrame();
	}
	CTimer::Update();
}
