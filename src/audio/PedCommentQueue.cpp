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

void
SwitchCommentQueue(cPedComments *comments, uint8 &queue)
{
	if (comments->m_nActiveQueue == 0) {
		queue = 0;
		comments->m_nActiveQueue = 1;
	} else {
		queue = 1;
		comments->m_nActiveQueue = 0;
	}
}

void
KeepWaitingComments(cPedComments *comments, uint8 queue)
{
	for (uint8 i = 0; i < comments->m_nPedCommentCount[queue]; i++) {
		if (comments->m_aPedCommentQueue[queue][comments->m_aPedCommentOrderList[queue][i]].m_nLoadingTimeout > 0) {
			comments->m_aPedCommentQueue[queue][comments->m_aPedCommentOrderList[queue][i]].m_nLoadingTimeout--;
			comments->Add(&comments->m_aPedCommentQueue[queue][comments->m_aPedCommentOrderList[queue][i]]);
		}
	}
}

void
ClearCommentQueue(cPedComments *comments, uint8 queue)
{
	for (uint8 i = 0; i < NUM_PED_COMMENTS_SLOTS; i++)
		comments->m_aPedCommentOrderList[queue][i] = NUM_PED_COMMENTS_SLOTS;
	comments->m_nPedCommentCount[queue] = 0;
}
