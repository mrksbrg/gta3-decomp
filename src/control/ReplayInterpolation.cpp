#include "common.h"
#ifdef GTA_REPLAY
#include "SpecialFX.h"
#include "Replay.h"
#endif

#ifdef GTA_REPLAY
static void RemoveVehicleInSlot(int i)
{
	CVehicle* v = CPools::GetVehiclePool()->GetSlot(i);
	if (!v)
		return;
	/* Removing vehicles not present in this frame. */
	CWorld::Remove(v);
	delete v;
}

static void RemovePedInSlot(int i)
{
	CPed* p = CPools::GetPedPool()->GetSlot(i);
	if (!p)
		return;
	/* Removing peds not present in this frame. */
	CWorld::Remove(p);
	delete p;
}

static void
RemoveRemainingEntities(int vehicle_min_index, int ped_min_index)
{
	for (int i = vehicle_min_index; i < CPools::GetVehiclePool()->GetSize(); i++)
		RemoveVehicleInSlot(i);
	for (int i = ped_min_index; i < CPools::GetPedPool()->GetSize(); i++)
		RemovePedInSlot(i);
}

bool
CReplay::PlayBackPacket(uint8 *ptr, uint8 type, uint32 offset, CAddressInReplayBuffer *buffer, float interpolation, float split, uint32 *pTimer, int &ped_min_index, int &vehicle_min_index)
{
	switch (type) {
	case REPLAYPACKET_END:
	{
		if (PlayBackEndOfBuffer(buffer))
			return true;
		ped_min_index = 0;
		vehicle_min_index = 0;
		break;
	}
	case REPLAYPACKET_VEHICLE:
	{
		tVehicleUpdatePacket* vp = (tVehicleUpdatePacket*)&ptr[offset];
		PlayBackVehicle(vp, interpolation, buffer, vehicle_min_index);
		buffer->m_nOffset += sizeof(tVehicleUpdatePacket);
		break;
	}
	case REPLAYPACKET_PED_HEADER:
		PlayBackPedHeader(ptr, offset, buffer);
		break;
	case REPLAYPACKET_PED_UPDATE:
	{
		tPedUpdatePacket* pu = (tPedUpdatePacket*)&ptr[offset];
		PlayBackPed(pu, interpolation, buffer, ped_min_index);
		break;
	}
	case REPLAYPACKET_GENERAL:
	{
		tGeneralPacket* pg = (tGeneralPacket*)&ptr[offset];
		PlayBackCamera(pg, interpolation, split);
		buffer->m_nOffset += sizeof(tGeneralPacket);
		break;
	}
	case REPLAYPACKET_CLOCK:
	{
		tClockPacket* pc = (tClockPacket*)&ptr[offset];
		PlayBackClock(pc, buffer);
		break;
	}
	case REPLAYPACKET_WEATHER:
	{
		tWeatherPacket* pw = (tWeatherPacket*)&ptr[offset];
		PlayBackWeather(pw, buffer);
		break;
	}
	case REPLAYPACKET_ENDOFFRAME:
	{
		/* Not supposed to be here. */
		assert(false);
		buffer->m_nOffset++;
		break;
	}
	case REPLAYPACKET_TIMER:
	{
		tTimerPacket* pt = (tTimerPacket*)&ptr[offset];
		PlayBackTimer(pt, buffer, pTimer);
		break;
	}
	case REPLAYPACKET_BULLET_TRACES:
	{
		tBulletTracePacket* pb = (tBulletTracePacket*)&ptr[offset];
		PlayBackBulletTrace(pb, buffer);
	}
	default:
		break;
	}
	return false;
}

bool CReplay::PlayBackThisFrameInterpolation(CAddressInReplayBuffer *buffer, float interpolation, uint32 *pTimer){
	/* Mistake. Not even sure what this is even doing here...
	 * PlayerWanted is a backup to restore at the end of replay.
	 * Setting current wanted pointer to it makes it useless.
	 * Causes picking up bribes in replays reducing wanted level bug.
	 * Obviously fact of picking them up is a bug on its own,
	 * but it doesn't cancel this one.
	 */
#ifndef FIX_REPLAY_BUGS
	FindPlayerPed()->m_pWanted = &PlayerWanted;
#endif

	CBulletTraces::Init();
	float split = 1.0f - interpolation;
	int ped_min_index = 0; /* Optimization due to peds and vehicles placed in buffer sequentially. */
	int vehicle_min_index = 0; /* So next ped can't have pool index less than current. */
	for(;;){
		uint8* ptr = buffer->m_pBase;
		uint32 offset = buffer->m_nOffset;
		uint8 type = ptr[offset];
		if (type == REPLAYPACKET_ENDOFFRAME)
			break;
		if (PlayBackPacket(ptr, type, offset, buffer, interpolation, split, pTimer, ped_min_index, vehicle_min_index))
			return true;
	}
	buffer->m_nOffset += 4;
	RemoveRemainingEntities(vehicle_min_index, ped_min_index);
	ProcessReplayCamera();
	return false;
}
#endif
