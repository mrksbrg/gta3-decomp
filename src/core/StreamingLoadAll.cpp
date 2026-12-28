#include "common.h"
#include "CutsceneMgr.h"
#include "CdStream.h"
#include "Streaming.h"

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
