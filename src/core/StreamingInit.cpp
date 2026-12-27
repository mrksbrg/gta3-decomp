#include "common.h"
#include "General.h"
#include "TxdStore.h"
#include "Pools.h"
#include "Directory.h"
#include "FileMgr.h"
#include "CdStream.h"
#include "Streaming.h"
#include "MemoryMgr.h"

extern int32 desiredNumVehiclesLoaded;

extern CEntity *pIslandLODindustEntity;
extern CEntity *pIslandLODcomIndEntity;
extern CEntity *pIslandLODcomSubEntity;
extern CEntity *pIslandLODsubIndEntity;
extern CEntity *pIslandLODsubComEntity;
extern int32 islandLODindust;
extern int32 islandLODcomInd;
extern int32 islandLODcomSub;
extern int32 islandLODsubInd;
extern int32 islandLODsubCom;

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
