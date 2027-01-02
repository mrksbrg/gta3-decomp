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

// Where a packet stands in the buffer, and what it is played back with
struct CPacketToPlay
{
	uint8 type;
	uint32 offset;
	CAddressInReplayBuffer *buffer;
	float interpolation;
	float split;
	uint32 *pTimer;
};

bool
CReplay::PlayBackStatePacket(uint8 *ptr, const CPacketToPlay &packet)
{
	switch (packet.type) {
	case REPLAYPACKET_CLOCK:
	{
		tClockPacket* pc = (tClockPacket*)&ptr[packet.offset];
		PlayBackClock(pc, packet.buffer);
		break;
	}
	case REPLAYPACKET_WEATHER:
	{
		tWeatherPacket* pw = (tWeatherPacket*)&ptr[packet.offset];
		PlayBackWeather(pw, packet.buffer);
		break;
	}
	case REPLAYPACKET_ENDOFFRAME:
	{
		/* Not supposed to be here. */
		assert(false);
		packet.buffer->m_nOffset++;
		break;
	}
	case REPLAYPACKET_TIMER:
	{
		tTimerPacket* pt = (tTimerPacket*)&ptr[packet.offset];
		PlayBackTimer(pt, packet.buffer, packet.pTimer);
		break;
	}
	case REPLAYPACKET_BULLET_TRACES:
	{
		tBulletTracePacket* pb = (tBulletTracePacket*)&ptr[packet.offset];
		PlayBackBulletTrace(pb, packet.buffer);
	}
	default:
		break;
	}
	return false;
}

bool
CReplay::PlayBackPacket(uint8 *ptr, const CPacketToPlay &packet, int &ped_min_index, int &vehicle_min_index)
{
	switch (packet.type) {
	case REPLAYPACKET_END:
	{
		if (PlayBackEndOfBuffer(packet.buffer))
			return true;
		ped_min_index = 0;
		vehicle_min_index = 0;
		break;
	}
	case REPLAYPACKET_VEHICLE:
	{
		tVehicleUpdatePacket* vp = (tVehicleUpdatePacket*)&ptr[packet.offset];
		PlayBackVehicle(vp, packet.interpolation, packet.buffer, vehicle_min_index);
		packet.buffer->m_nOffset += sizeof(tVehicleUpdatePacket);
		break;
	}
	case REPLAYPACKET_PED_HEADER:
		PlayBackPedHeader(ptr, packet.offset, packet.buffer);
		break;
	case REPLAYPACKET_PED_UPDATE:
	{
		tPedUpdatePacket* pu = (tPedUpdatePacket*)&ptr[packet.offset];
		PlayBackPed(pu, packet.interpolation, packet.buffer, ped_min_index);
		break;
	}
	case REPLAYPACKET_GENERAL:
	{
		tGeneralPacket* pg = (tGeneralPacket*)&ptr[packet.offset];
		PlayBackCamera(pg, packet.interpolation, packet.split);
		packet.buffer->m_nOffset += sizeof(tGeneralPacket);
		break;
	}
	default:
		return PlayBackStatePacket(ptr, packet);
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
		if (PlayBackPacket(ptr, { type, offset, buffer, interpolation, split, pTimer }, ped_min_index, vehicle_min_index))
			return true;
	}
	buffer->m_nOffset += 4;
	RemoveRemainingEntities(vehicle_min_index, ped_min_index);
	ProcessReplayCamera();
	return false;
}
#endif
