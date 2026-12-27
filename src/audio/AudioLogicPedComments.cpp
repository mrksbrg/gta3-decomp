#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "Camera.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Ped.h"
#include "World.h"
#include "sampman.h"
#include "PedCommentQueue.h"
#include "PedCommentDistances.h"

static void
MakePlaceInCommentOrder(cPedComments *comments, uint8 index, uint8 &i)
{
	if (index != 0) {
		for (i = 0; i < index; i++) {
			if (comments->m_aPedCommentQueue[comments->m_nActiveQueue][comments->m_aPedCommentOrderList[comments->m_nActiveQueue][i]].m_nVolume < comments->m_aPedCommentQueue[comments->m_nActiveQueue][index].m_nVolume)
				break;
		}

		if (i < index)
			memmove(&comments->m_aPedCommentOrderList[comments->m_nActiveQueue][i + 1], &comments->m_aPedCommentOrderList[comments->m_nActiveQueue][i], NUM_PED_COMMENTS_SLOTS - 1 - i);
	}
}

void
cPedComments::Add(tPedComment *com)
{
	uint8 index;

	// copypasted priority check from cAudioManager::AddSampleToRequestedQueue

	if (m_nPedCommentCount[m_nActiveQueue] >= NUM_PED_COMMENTS_SLOTS) {
		index = m_aPedCommentOrderList[m_nActiveQueue][NUM_PED_COMMENTS_SLOTS - 1];
		if (m_aPedCommentQueue[m_nActiveQueue][index].m_nVolume > com->m_nVolume)
			return;
	} else
		index = m_nPedCommentCount[m_nActiveQueue]++;

	m_aPedCommentQueue[m_nActiveQueue][index] = *com;

	// this bit is basically copypasted cAudioManager::AddDetailsToRequestedOrderList
	uint8 i = 0;
	MakePlaceInCommentOrder(this, index, i);

	m_aPedCommentOrderList[m_nActiveQueue][i] = index;
}

