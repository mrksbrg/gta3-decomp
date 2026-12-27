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

extern int32 desiredNumVehiclesLoaded;

// Find starting offset of the cdimage we next want to read
// Not useful at all on PC...
int32
CStreaming::GetCdImageOffset(int32 lastPosn)
{
	int offset, off;
	int i, img;
	int dist, mindist;

	img = -1;
	mindist = INT32_MAX;
	offset = ms_imageOffsets[ms_lastImageRead];
	if(lastPosn <= offset || lastPosn > offset + ms_imageSize){
		// last read position is not in last image
		for(i = 0; i < NUMCDIMAGES; i++){
			off = ms_imageOffsets[i];
			if(off == -1) continue;
			if((uint32)lastPosn > (uint32)off)
				// after start of image, get distance from end
				// negative if before end!
				dist = lastPosn - (off + ms_imageSize);
			else
				// before image, get offset to start
				// this will never be negative
				dist = off - lastPosn;
			if(dist < mindist){
				img = i;
				mindist = dist;
			}
		}
		assert(img >= 0);
		offset = ms_imageOffsets[img];
		ms_lastImageRead = img;
	}
	return offset;
}

static void
ResetBigModelChannel(void)
{
	for(int i = 0; i < 4; i++)
		CStreaming::ms_channel[1].streamIds[i] = -1;
	CStreaming::ms_channel[1].state = CHANNELSTATE_IDLE;
}

static void
NoteChannelError(int32 ch, int status)
{
	if(status != STREAM_READING && status != STREAM_WAITING){
		CStreaming::ms_channelError = ch;
		CStreaming::ms_channel[ch].state = CHANNELSTATE_ERROR;
		CStreaming::ms_channel[ch].status = status;
	}
}

static void
ReleaseSlotOrQueueSecondPart(int32 ch, int i, int id)
{
	if(CStreaming::ms_aInfoForModel[id].m_loadState == STREAMSTATE_STARTED){
		// queue for second part
		CStreaming::ms_channel[ch].state = CHANNELSTATE_STARTED;
		CStreaming::ms_channel[ch].offsets[0] = CStreaming::ms_channel[ch].offsets[i];
		CStreaming::ms_channel[ch].streamIds[0] = id;
		if(i != 0)
			CStreaming::ms_channel[ch].streamIds[i] = -1;
	}else
		CStreaming::ms_channel[ch].streamIds[i] = -1;
}

static void
DropVehicle(int id)
{
	// can't load vehicle
	CStreaming::RemoveModel(id);
	if(CStreaming::ms_aInfoForModel[id].m_flags & STREAMFLAGS_CANT_REMOVE)
		CStreaming::ReRequestModel(id);
	else if(CTxdStore::GetNumRefs(CModelInfo::GetModelInfo(id)->GetTxdSlot()) == 0)
		CStreaming::RemoveTxd(CModelInfo::GetModelInfo(id)->GetTxdSlot());
}

static bool
IsVehicleDroppable(int32 id)
{
	return (CStreaming::ms_aInfoForModel[id].m_flags & STREAMFLAGS_CANT_REMOVE) == 0 || CStreaming::GetAvailableVehicleSlot() == -1;
}

static bool
IsVehicleTooMany(int id)
{
	return id < STREAM_OFFSET_TXD && CModelInfo::GetModelInfo(id)->GetModelType() == MITYPE_VEHICLE &&
		CStreaming::ms_numVehiclesLoaded >= desiredNumVehiclesLoaded;
}

static void
FinishLoadingFile(int32 ch, int i, int id)
{
	int cdsize;

	cdsize = CStreaming::ms_aInfoForModel[id].GetCdSize();
	if(IsVehicleTooMany(id) &&
	   !CStreaming::RemoveLoadedVehicle() &&
	   IsVehicleDroppable(id)){
		DropVehicle(id);
	}else{
		CStreaming::MakeSpaceFor(cdsize * CDSTREAM_SECTOR_SIZE);
		CStreaming::ConvertBufferToObject(&CStreaming::ms_pStreamingBuffer[ch][CStreaming::ms_channel[ch].offsets[i]*CDSTREAM_SECTOR_SIZE],
			id);
		ReleaseSlotOrQueueSecondPart(ch, i, id);
	}
}

static void
FinishLoadingFiles(int32 ch)
{
	int i, id;

	CStreaming::ms_channel[ch].state = CHANNELSTATE_IDLE;
	for(i = 0; i < 4; i++){
		id = CStreaming::ms_channel[ch].streamIds[i];
		if(id == -1)
			continue;

		FinishLoadingFile(ch, i, id);
	}
}

static bool
IsBigModelLoaded(int32 ch)
{
	return CStreaming::ms_bLoadingBigModel && CStreaming::ms_channel[ch].state != CHANNELSTATE_STARTED;
}

// Load data previously read from disc
bool
CStreaming::ProcessLoadingChannel(int32 ch)
{
	int status;

	status = CdStreamGetStatus(ch);
	if(status != STREAM_NONE){
		// busy
		NoteChannelError(ch, status);
		return false;
	}

	if(ms_channel[ch].state == CHANNELSTATE_STARTED){
		ms_channel[ch].state = CHANNELSTATE_IDLE;
		FinishLoadingLargeFile(&ms_pStreamingBuffer[ch][ms_channel[ch].offsets[0]*CDSTREAM_SECTOR_SIZE],
			ms_channel[ch].streamIds[0]);
		ms_channel[ch].streamIds[0] = -1;
	}else{
		FinishLoadingFiles(ch);
	}

	if(IsBigModelLoaded(ch)){
		ms_bLoadingBigModel = false;
		// reset channel 1 after loading a big model
		ResetBigModelChannel();
	}

	return true;
}

static void
ContinueRetry(int32 ch)
{
	switch(CStreaming::ms_channel[ch].state){
	case CHANNELSTATE_ERROR:
		CStreaming::ms_channel[ch].numTries++;
		if (CdStreamGetStatus(ch) == STREAM_READING || CdStreamGetStatus(ch) == STREAM_WAITING) break;
	case CHANNELSTATE_IDLE:
		CdStreamRead(ch, CStreaming::ms_pStreamingBuffer[ch], CStreaming::ms_channel[ch].position, CStreaming::ms_channel[ch].size);
		CStreaming::ms_channel[ch].state = CHANNELSTATE_READING;
		CStreaming::ms_channel[ch].field24 = -600;
		break;
	case CHANNELSTATE_READING:
		if(CStreaming::ProcessLoadingChannel(ch)){
			CStreaming::ms_channelError = -1;
			CTimer::SetCodePause(false);
		}
		break;
	}
}

static void
ReportDiscError(int32 ch)
{
	Const char *key;

	switch(CStreaming::ms_channel[ch].status){
	case STREAM_ERROR_NOCD: key = "NOCD"; break;
	case STREAM_ERROR_OPENCD: key = "OPENCD"; break;
	case STREAM_ERROR_WRONGCD: key = "WRONGCD"; break;
	default: key = "CDERROR"; break;
	}
	CHud::SetMessage(TheText.Get(key));
	CTimer::SetCodePause(true);
}

void
CStreaming::RetryLoadFile(int32 ch)
{
	CPad::StopPadsShaking();

	if(ms_channel[ch].numTries >= 3){
		ReportDiscError(ch);
	}

	ContinueRetry(ch);
}

static bool
HasDataToLoad(int32 ch)
{
	return CStreaming::ms_channel[ch].state == CHANNELSTATE_READING ||
	   CStreaming::ms_channel[ch].state == CHANNELSTATE_STARTED;
}

void
CStreaming::LoadRequestedModels(void)
{
	static int currentChannel = 0;

	// We can't read with channel 1 while channel 0 is using its buffer
	if(ms_bLoadingBigModel)
		currentChannel = 0;

	// We have data, load
	if(HasDataToLoad(currentChannel))
		ProcessLoadingChannel(currentChannel);

	if(ms_channelError == -1){
		// Channel is idle, read more data
		if(ms_channel[currentChannel].state == CHANNELSTATE_IDLE)
			RequestModelStream(currentChannel);
		// Switch channel
		if(ms_channel[currentChannel].state != CHANNELSTATE_STARTED)
			currentChannel = 1 - currentChannel;
	}
}

static void
ConvertLoadedModel(int streamId)
{
	CStreaming::ConvertBufferToObject(CStreaming::ms_pStreamingBuffer[0], streamId);
	if(CStreaming::ms_aInfoForModel[streamId].m_loadState == STREAMSTATE_STARTED)
		CStreaming::FinishLoadingLargeFile(CStreaming::ms_pStreamingBuffer[0], streamId);

	if(streamId < STREAM_OFFSET_TXD){
		CSimpleModelInfo *mi = (CSimpleModelInfo*)CModelInfo::GetModelInfo(streamId);
		if(mi->IsSimple())
			mi->m_alpha = 255;
	}
}

static void
LoadModelAtOnce(int imgOffset, int streamId)
{
	uint32 posn;
	uint32 size;
	int status;
	CStreaming::ms_aInfoForModel[streamId].RemoveFromList();
	CStreaming::DecrementRef(streamId);

	if(CStreaming::ms_aInfoForModel[streamId].GetCdPosnAndSize(posn, size)){
		do
			status = CdStreamRead(0, CStreaming::ms_pStreamingBuffer[0], imgOffset+posn, size);
		while(CdStreamSync(0) || status == STREAM_NONE);
		CStreaming::ms_aInfoForModel[streamId].m_loadState = STREAMSTATE_READING;

		CStreaming::MakeSpaceFor(size * CDSTREAM_SECTOR_SIZE);
		ConvertLoadedModel(streamId);
	}else{
		// empty
		CStreaming::ms_aInfoForModel[streamId].m_loadState = STREAMSTATE_LOADED;
	}
}

void
CStreaming::LoadAllRequestedModels(bool priority)
{
	static bool bInsideLoadAll = false;
	int imgOffset, streamId;
	int i;

	if(bInsideLoadAll)
		return;

	FlushChannels();
	imgOffset = GetCdImageOffset(CdStreamGetLastPosn());

	while(ms_endRequestedList.m_prev != &ms_startRequestedList){
		streamId = GetNextFileOnCd(0, priority);
		if(streamId == -1)
			break;

		LoadModelAtOnce(imgOffset, streamId);
	}

	ms_bLoadingBigModel = false;
	for(i = 0; i < 4; i++){
		ms_channel[1].streamIds[i] = -1;
		ms_channel[1].offsets[i] = -1;
	}
	ms_channel[1].state = CHANNELSTATE_IDLE;
	bInsideLoadAll = false;
}

void
CStreaming::FlushChannels(void)
{
	if(ms_channel[1].state == CHANNELSTATE_STARTED)
		ProcessLoadingChannel(1);

	if(ms_channel[0].state == CHANNELSTATE_READING){
		CdStreamSync(0);
		ProcessLoadingChannel(0);
	}
	if(ms_channel[0].state == CHANNELSTATE_STARTED)
		ProcessLoadingChannel(0);

	if(ms_channel[1].state == CHANNELSTATE_READING){
		CdStreamSync(1);
		ProcessLoadingChannel(1);
	}
	if(ms_channel[1].state == CHANNELSTATE_STARTED)
		ProcessLoadingChannel(1);
}

void
CStreaming::FlushRequestList(void)
{
	CStreamingInfo *si, *next;

	for(si = ms_startRequestedList.m_next; si != &ms_endRequestedList; si = next){
		next = si->m_next;
		RemoveModel(si - ms_aInfoForModel);
	}
#ifdef FLUSHABLE_STREAMING
	if(ms_channel[0].state == CHANNELSTATE_READING) {
		flushStream[0] = 1;
	}
	if(ms_channel[1].state == CHANNELSTATE_READING) {
		flushStream[1] = 1;
	}
#endif
	FlushChannels();
}
