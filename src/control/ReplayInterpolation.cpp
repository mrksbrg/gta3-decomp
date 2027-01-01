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

void CReplay::PlayBackSurroundings(uint8 type, const PacketToPlay &packet)
{
	switch (type) {
	case REPLAYPACKET_GENERAL:
	{
		tGeneralPacket* pg = (tGeneralPacket*)&packet.ptr[packet.offset];
		PlayBackCamera(pg, packet.interpolation, packet.split);
		packet.buffer->m_nOffset += sizeof(tGeneralPacket);
		break;
	}
	case REPLAYPACKET_CLOCK:
	{
		tClockPacket* pc = (tClockPacket*)&packet.ptr[packet.offset];
		PlayBackClock(pc, packet.buffer);
		break;
	}
	case REPLAYPACKET_WEATHER:
	{
		tWeatherPacket* pw = (tWeatherPacket*)&packet.ptr[packet.offset];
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
		tTimerPacket* pt = (tTimerPacket*)&packet.ptr[packet.offset];
		PlayBackTimer(pt, packet.buffer, packet.pTimer);
		break;
	}
	case REPLAYPACKET_BULLET_TRACES:
	{
		tBulletTracePacket* pb = (tBulletTracePacket*)&packet.ptr[packet.offset];
		PlayBackBulletTrace(pb, packet.buffer);
	}
	default:
		break;
	}
}

void CReplay::PlayBackPacket(uint8 type, const PacketToPlay &packet, FirstPoolIndices &first)
{
	switch (type) {
	case REPLAYPACKET_END:
		// the buffer starts again
		first.ped = 0;
		first.vehicle = 0;
		break;
	case REPLAYPACKET_VEHICLE:
	{
		tVehicleUpdatePacket* vp = (tVehicleUpdatePacket*)&packet.ptr[packet.offset];
		PlayBackVehicle(vp, packet.interpolation, packet.buffer, first.vehicle);
		packet.buffer->m_nOffset += sizeof(tVehicleUpdatePacket);
		break;
	}
	case REPLAYPACKET_PED_HEADER:
		PlayBackPedHeader(packet.ptr, packet.offset, packet.buffer);
		break;
	case REPLAYPACKET_PED_UPDATE:
	{
		tPedUpdatePacket* pu = (tPedUpdatePacket*)&packet.ptr[packet.offset];
		PlayBackPed(pu, packet.interpolation, packet.buffer, first.ped);
		break;
	}
	default:
		PlayBackSurroundings(type, packet);
		break;
	}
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
	/* Optimization due to peds and vehicles placed in buffer sequentially. */
	FirstPoolIndices first = { 0, 0 }; /* So next ped can't have pool index less than current. */
	for(;;){
		uint8* ptr = buffer->m_pBase;
		uint32 offset = buffer->m_nOffset;
		uint8 type = ptr[offset];
		if (type == REPLAYPACKET_ENDOFFRAME)
			break;
		if (type == REPLAYPACKET_END && PlayBackEndOfBuffer(buffer))
			return true;
		PlayBackPacket(type, { ptr, offset, buffer, interpolation, split, pTimer }, first);
	}
	buffer->m_nOffset += 4;
	RemoveRemainingEntities(first.vehicle, first.ped);
	ProcessReplayCamera();
	return false;
}
#endif
