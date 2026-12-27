#include "common.h"
#ifdef GTA_REPLAY
#include "SpecialFX.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "Clock.h"
#include "DMAudio.h"
#include "Heli.h"
#include "Pad.h"
#include "Plane.h"
#include "Replay.h"
#include "Streaming.h"
#include "Train.h"
#include "Weather.h"
#include "Camera.h"

static void ApplyPanelDamageToCar(uint32 panels, CAutomobile* vehicle, bool flying)
{
	if(vehicle->Damage.GetPanelStatus(VEHPANEL_FRONT_LEFT) != CDamageManager::GetPanelStatus(panels, VEHPANEL_FRONT_LEFT)){
		vehicle->Damage.SetPanelStatus(VEHPANEL_FRONT_LEFT, CDamageManager::GetPanelStatus(panels, VEHPANEL_FRONT_LEFT));
		vehicle->SetPanelDamage(CAR_WING_LF, VEHPANEL_FRONT_LEFT, flying);
	}
	if(vehicle->Damage.GetPanelStatus(VEHPANEL_FRONT_RIGHT) != CDamageManager::GetPanelStatus(panels, VEHPANEL_FRONT_RIGHT)){
		vehicle->Damage.SetPanelStatus(VEHPANEL_FRONT_RIGHT, CDamageManager::GetPanelStatus(panels, VEHPANEL_FRONT_RIGHT));
		vehicle->SetPanelDamage(CAR_WING_RF, VEHPANEL_FRONT_RIGHT, flying);
	}
	if(vehicle->Damage.GetPanelStatus(VEHPANEL_REAR_LEFT) != CDamageManager::GetPanelStatus(panels, VEHPANEL_REAR_LEFT)){
		vehicle->Damage.SetPanelStatus(VEHPANEL_REAR_LEFT, CDamageManager::GetPanelStatus(panels, VEHPANEL_REAR_LEFT));
		vehicle->SetPanelDamage(CAR_WING_LR, VEHPANEL_REAR_LEFT, flying);
	}
	if(vehicle->Damage.GetPanelStatus(VEHPANEL_REAR_RIGHT) != CDamageManager::GetPanelStatus(panels, VEHPANEL_REAR_RIGHT)){
		vehicle->Damage.SetPanelStatus(VEHPANEL_REAR_RIGHT, CDamageManager::GetPanelStatus(panels, VEHPANEL_REAR_RIGHT));
		vehicle->SetPanelDamage(CAR_WING_RR, VEHPANEL_REAR_RIGHT, flying);
	}
	if(vehicle->Damage.GetPanelStatus(VEHPANEL_WINDSCREEN) != CDamageManager::GetPanelStatus(panels, VEHPANEL_WINDSCREEN)){
		vehicle->Damage.SetPanelStatus(VEHPANEL_WINDSCREEN, CDamageManager::GetPanelStatus(panels, VEHPANEL_WINDSCREEN));
		vehicle->SetPanelDamage(CAR_WINDSCREEN, VEHPANEL_WINDSCREEN, flying);
	}
	if(vehicle->Damage.GetPanelStatus(VEHBUMPER_FRONT) != CDamageManager::GetPanelStatus(panels, VEHBUMPER_FRONT)){
		vehicle->Damage.SetPanelStatus(VEHBUMPER_FRONT, CDamageManager::GetPanelStatus(panels, VEHBUMPER_FRONT));
		vehicle->SetPanelDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT, flying);
	}
	if(vehicle->Damage.GetPanelStatus(VEHBUMPER_REAR) != CDamageManager::GetPanelStatus(panels, VEHBUMPER_REAR)){
		vehicle->Damage.SetPanelStatus(VEHBUMPER_REAR, CDamageManager::GetPanelStatus(panels, VEHBUMPER_REAR));
		vehicle->SetPanelDamage(CAR_BUMP_REAR, VEHBUMPER_REAR, flying);
	}
}

static void TurnSoundsOn(void)
{
	DMAudio.SetEffectsFadeVol(127);
	DMAudio.SetMusicFadeVol(127);
}

void CReplay::PlaybackThisFrame(void)
{
	static int FrameSloMo = 0;
	CAddressInReplayBuffer buf = Playback;
	if (PlayBackThisFrameInterpolation(&buf, 1.0f, nil)){
		TurnSoundsOn();
		return;
	}
	if (FrameSloMo){
		CAddressInReplayBuffer buf_sm = buf;
		if (PlayBackThisFrameInterpolation(&buf_sm, FrameSloMo * 1.0f / SlowMotion, nil)){
			TurnSoundsOn();
			return;
		}
	}
	FrameSloMo = (FrameSloMo + 1) % SlowMotion;
	if (FrameSloMo == 0)
		Playback = buf;
	ProcessLookAroundCam();
	DMAudio.SetEffectsFadeVol(0);
	DMAudio.SetMusicFadeVol(0);
}

static void
RemoveMissingDoor(CAutomobile *car, int isMissing, int32 component, eDoors door)
{
	if (isMissing && car->Damage.GetDoorStatus(door) != DOOR_STATUS_MISSING) {
		car->Damage.SetDoorStatus(door, DOOR_STATUS_MISSING);
		car->SetDoorDamage(component, door, true);
	}
}

void
CReplay::ProcessCarParts(tVehicleUpdatePacket *vp, CAutomobile *car)
{
	for (int i = 0; i < 4; i++) {
		car->m_aSuspensionSpringRatio[i] = vp->wheel_susp_dist[i] / 50.0f;
		car->m_aWheelRotation[i] = vp->wheel_rotation[i] * PI / 128.0f;
	}
	car->Doors[DOOR_FRONT_LEFT].m_fAngle = car->Doors[DOOR_FRONT_LEFT].m_fPrevAngle = vp->door_angles[0] * PI / 127.0f;
	car->Doors[DOOR_FRONT_RIGHT].m_fAngle = car->Doors[DOOR_FRONT_RIGHT].m_fPrevAngle = vp->door_angles[1] * PI / 127.0f;
	if (vp->door_angles[0])
		car->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);
	if (vp->door_angles[1])
		car->Damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_SWINGING);
	RemoveMissingDoor(car, vp->door_status & 1, CAR_BONNET, DOOR_BONNET);
	RemoveMissingDoor(car, vp->door_status & 2, CAR_BOOT, DOOR_BOOT);
	RemoveMissingDoor(car, vp->door_status & 4, CAR_DOOR_LF, DOOR_FRONT_LEFT);
	RemoveMissingDoor(car, vp->door_status & 8, CAR_DOOR_RF, DOOR_FRONT_RIGHT);
	RemoveMissingDoor(car, vp->door_status & 0x10, CAR_DOOR_LR, DOOR_REAR_LEFT);
	RemoveMissingDoor(car, vp->door_status & 0x20, CAR_DOOR_RR, DOOR_REAR_RIGHT);
}

void
CReplay::MoveTowardsRecordedPlace(CVehicle *vehicle, tVehicleUpdatePacket *vp, float interpolation)
{
	CMatrix vehicle_matrix;
	vp->matrix.DecompressIntoFullMatrix(vehicle_matrix);
	vehicle->GetMatrix() = vehicle->GetMatrix() * CMatrix(1.0f - interpolation);
	vehicle->GetMatrix().GetPosition() *= (1.0f - interpolation);
	vehicle->GetMatrix() += CMatrix(interpolation) * vehicle_matrix;
}

void
CReplay::TurnWheelsOrGun(CVehicle *vehicle, tVehicleUpdatePacket *vp)
{
	if (vehicle->GetModelIndex() == MI_RHINO) {
		((CAutomobile*)vehicle)->m_fCarGunLR = vp->car_gun * PI / 128.0f;
		vehicle->m_fSteerAngle = 0.0f;
	}else{
		vehicle->m_fSteerAngle = vp->wheel_state / 50.0f;
	}
}

void CReplay::ProcessCarUpdate(CVehicle *vehicle, float interpolation, CAddressInReplayBuffer *buffer)
{
	tVehicleUpdatePacket* vp = (tVehicleUpdatePacket*)&buffer->m_pBase[buffer->m_nOffset];
	if (!vehicle){
		printf("Replay:Car wasn't there");
		return;
	}
	MoveTowardsRecordedPlace(vehicle, vp, interpolation);
	vehicle->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	vehicle->m_fHealth = 4 * vp->health;
	vehicle->m_fGasPedal = vp->acceleration / 100.0f;
	if (vehicle->IsCar())
		ApplyPanelDamageToCar(vp->panels, (CAutomobile*)vehicle, true);
	vehicle->m_vecMoveSpeed = CVector(vp->velocityX / 8000.0f, vp->velocityY / 8000.0f, vp->velocityZ / 8000.0f);
	TurnWheelsOrGun(vehicle, vp);
	if (vehicle->IsCar()) {
		CAutomobile* car = (CAutomobile*)vehicle;
		ProcessCarParts(vp, car);
	}
	vehicle->bEngineOn = true;
	if (vehicle->IsCar())
		((CAutomobile*)vehicle)->m_nDriveWheelsOnGround = 4;
	CWorld::Remove(vehicle);
	CWorld::Add(vehicle);
	if (vehicle->IsBoat())
		((CBoat*)vehicle)->m_bIsAnchored = false;
}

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

static void PassMatrixToRwCamera(void)
{
	RwMatrix* pm = RwFrameGetMatrix(RwCameraGetFrame(TheCamera.m_pRwCamera));
	pm->pos = TheCamera.GetPosition();
	pm->at = TheCamera.GetForward();
	pm->up = TheCamera.GetUp();
	pm->right = TheCamera.GetRight();
}

void CReplay::PlayBackCamera(tGeneralPacket *pg, float interpolation, float split)
{
	TheCamera.GetMatrix() = TheCamera.GetMatrix() * CMatrix(split);
	TheCamera.GetMatrix().GetPosition() *= split;
	TheCamera.GetMatrix() += CMatrix(interpolation) * pg->camera_pos;
	PassMatrixToRwCamera();
	CameraFocusX = split * CameraFocusX + interpolation * pg->player_pos.x;
	CameraFocusY = split * CameraFocusY + interpolation * pg->player_pos.y;
	CameraFocusZ = split * CameraFocusZ + interpolation * pg->player_pos.z;
	bPlayerInRCBuggy = pg->in_rcvehicle;
}

void
CReplay::CreateRecordedPed(tPedHeaderPacket *ph)
{
	CPed* new_p = new(ph->index << 8) CCivilianPed((ePedType)ph->pedtype, ph->mi);
	new_p->SetStatus(STATUS_PLAYER_PLAYBACKFROMBUFFER);
	new_p->GetMatrix().SetUnity();
	CWorld::Add(new_p);
}

void CReplay::PlayBackPedHeader(uint8 *ptr, uint32 offset, CAddressInReplayBuffer *buffer)
{
	tPedHeaderPacket* ph = (tPedHeaderPacket*)&ptr[offset];
	if (!CPools::GetPedPool()->GetSlot(ph->index)) {
		if (CStreaming::ms_aInfoForModel[ph->mi].m_loadState != 1) {
			CStreaming::RequestModel(ph->mi, 0);
		}
		else {
			CreateRecordedPed(ph);
		}
	}
	buffer->m_nOffset += sizeof(tPedHeaderPacket);
}

void
CReplay::PlayBackPed(tPedUpdatePacket *pu, float interpolation, CAddressInReplayBuffer *buffer, int &ped_min_index)
{
	for (int i = ped_min_index; i < pu->index; i++)
		RemovePedInSlot(i);
	ped_min_index = pu->index + 1;
	ProcessPedUpdate(CPools::GetPedPool()->GetSlot(pu->index), interpolation, buffer);
}

static void
RemoveRemainingEntities(int vehicle_min_index, int ped_min_index)
{
	for (int i = vehicle_min_index; i < CPools::GetVehiclePool()->GetSize(); i++)
		RemoveVehicleInSlot(i);
	for (int i = ped_min_index; i < CPools::GetPedPool()->GetSize(); i++)
		RemovePedInSlot(i);
}

CVehicle* CReplay::NewVehicleOfModel(tVehicleUpdatePacket *vp, int mi)
{
	CVehicle* new_v;
	if (mi == MI_DEADDODO || mi == MI_AIRTRAIN) {
		new_v = new(vp->index << 8) CPlane(mi, 2);
	}
	else if (mi == MI_TRAIN) {
		new_v = new(vp->index << 8) CTrain(mi, 2);
	}
	else if (mi == MI_CHOPPER || mi == MI_ESCAPE) {
		new_v = new(vp->index << 8) CHeli(mi, 2);
	}
	else if (CModelInfo::IsBoatModel(mi)){
		new_v = new(vp->index << 8) CBoat(mi, 2);
	}
	else{
		new_v = new(vp->index << 8) CAutomobile(mi, 2);
	}
	return new_v;
}

void
CReplay::CreateRecordedVehicle(tVehicleUpdatePacket *vp)
{
	CVehicle* new_v;
	int mi = vp->mi;
	if (CStreaming::ms_aInfoForModel[mi].m_loadState != 1) {
		CStreaming::RequestModel(mi, 0);
	}
	else {
		new_v = NewVehicleOfModel(vp, mi);
		new_v->SetStatus(STATUS_PLAYER_PLAYBACKFROMBUFFER);
		vp->matrix.DecompressIntoFullMatrix(new_v->GetMatrix());
		new_v->m_currentColour1 = vp->primary_color;
		new_v->m_currentColour2 = vp->secondary_color;
		CWorld::Add(new_v);
	}
}

void
CReplay::PlayBackVehicle(tVehicleUpdatePacket *vp, float interpolation, CAddressInReplayBuffer *buffer, int &vehicle_min_index)
{
	for (int i = vehicle_min_index; i < vp->index; i++)
		RemoveVehicleInSlot(i);
	vehicle_min_index = vp->index + 1;
	CVehicle* v = CPools::GetVehiclePool()->GetSlot(vp->index);
	if (!v) {
		CreateRecordedVehicle(vp);
	}
	ProcessCarUpdate(CPools::GetVehiclePool()->GetSlot(vp->index), interpolation, buffer);
}

void
CReplay::PlayBackBulletTrace(tBulletTracePacket *pb, CAddressInReplayBuffer *buffer)
{
	CBulletTraces::aTraces[pb->index].m_bInUse = true;
	CBulletTraces::aTraces[pb->index].m_framesInUse = pb->frames;
	CBulletTraces::aTraces[pb->index].m_lifeTime = pb->lifetime;
	CBulletTraces::aTraces[pb->index].m_vecCurrentPos = pb->inf;
	CBulletTraces::aTraces[pb->index].m_vecTargetPos = pb->sup;
	buffer->m_nOffset += sizeof(tBulletTracePacket);
}

void
CReplay::PlayBackWeather(tWeatherPacket *pw, CAddressInReplayBuffer *buffer)
{
	CWeather::OldWeatherType = pw->old_weather;
	CWeather::NewWeatherType = pw->new_weather;
	CWeather::InterpolationValue = pw->interpolation;
	buffer->m_nOffset += sizeof(tWeatherPacket);
}

void
CReplay::PlayBackTimer(tTimerPacket *pt, CAddressInReplayBuffer *buffer, uint32 *pTimer)
{
	if (pTimer)
		*pTimer = pt->timer;
	CTimer::SetTimeInMilliseconds(pt->timer);
	buffer->m_nOffset += sizeof(tTimerPacket);
}

void
CReplay::PlayBackClock(tClockPacket *pc, CAddressInReplayBuffer *buffer)
{
	CClock::SetGameClock(pc->hours, pc->minutes);
	buffer->m_nOffset += sizeof(tClockPacket);
}

bool
CReplay::PlayBackEndOfBuffer(CAddressInReplayBuffer *buffer)
{
	int slot = buffer->m_bSlot;
	if (BufferStatus[slot] == REPLAYBUFFER_RECORD) {
		FinishPlayback();
		return true;
	}
	buffer->m_bSlot = (slot + 1) % NUM_REPLAYBUFFERS;
	buffer->m_nOffset = 0;
	buffer->m_pBase = Buffers[buffer->m_bSlot];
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
	}
	buffer->m_nOffset += 4;
	RemoveRemainingEntities(vehicle_min_index, ped_min_index);
	ProcessReplayCamera();
	return false;
}

void CReplay::ProcessReplayCamera(void)
{
	switch (CameraMode) {
	case REPLAYCAMMODE_TOPDOWN:
	{
		TheCamera.SetPosition(CameraFocusX, CameraFocusY, CameraFocusZ + 15.0f);
		TheCamera.GetForward() = CVector(0.0f, 0.0f, -1.0f);
		TheCamera.GetUp() = CVector(0.0f, 1.0f, 0.0f);
		TheCamera.GetRight() = CVector(1.0f, 0.0f, 0.0f);
		PassMatrixToRwCamera();
		break;
	}
	case REPLAYCAMMODE_FIXED:
	{
		TheCamera.GetMatrix().GetPosition() = CVector(CameraFixedX, CameraFixedY, CameraFixedZ);
		CVector forward(CameraFocusX - CameraFixedX, CameraFocusY - CameraFixedY, CameraFocusZ - CameraFixedZ);
		forward.Normalise();
		CVector right = CrossProduct(CVector(0.0f, 0.0f, 1.0f), forward);
		right.Normalise();
		CVector up = CrossProduct(forward, right);
		up.Normalise();
		TheCamera.GetMatrix().GetForward() = forward;
		TheCamera.GetMatrix().GetUp() = up;
		TheCamera.GetMatrix().GetRight() = right;
		RwMatrix* pm = RwFrameGetMatrix(RwCameraGetFrame(TheCamera.m_pRwCamera));
		pm->pos = TheCamera.GetMatrix().GetPosition();
		pm->at = TheCamera.GetMatrix().GetForward();
		pm->up = TheCamera.GetMatrix().GetUp();
		pm->right = TheCamera.GetMatrix().GetRight();
		break;
	}
	default:
		break;
	}
	TheCamera.m_vecGameCamPos = TheCamera.GetMatrix().GetPosition();
	TheCamera.CalculateDerivedValues();
	RwMatrixUpdate(RwFrameGetMatrix(RwCameraGetFrame(TheCamera.m_pRwCamera)));
	RwFrameUpdateObjects(RwCameraGetFrame(TheCamera.m_pRwCamera));
}

bool CReplay::ShouldStandardCameraBeProcessed(void)
{
	if (Mode != MODE_PLAYBACK)
		return true;
	if (FramesActiveLookAroundCam || bPlayerInRCBuggy)
		return false;
	return FindPlayerVehicle() != nil;
}

static void
KeepCameraBeforeWall(const CVector &focus, CVector &camera_pt)
{
	CColPoint cp;
	CEntity* pe = nil;
	if (CWorld::ProcessLineOfSight(focus, camera_pt, cp, pe, true, false, false, false, false, true, true)){
		camera_pt = cp.point;
		CVector direction = focus - cp.point;
		direction.Normalise();
		camera_pt += direction / 4.0f;
	}
}

void
CReplay::ActivateLookAroundCam(float x_moved, float y_moved)
{
	if (x_moved > 0.01f || y_moved > 0.01f) {
		if (FramesActiveLookAroundCam == 0)
			fDistanceLookAroundCam = 9.0f;
		FramesActiveLookAroundCam = 60;
	}
}

void CReplay::ProcessLookAroundCam(void)
{
	if (!bAllowLookAroundCam)
		return;
	float x_moved = CPad::NewMouseControllerState.x / 200.0f;
	float y_moved = CPad::NewMouseControllerState.y / 200.0f;
	ActivateLookAroundCam(x_moved, y_moved);
	if (bPlayerInRCBuggy)
		FramesActiveLookAroundCam = 0;
	if (!FramesActiveLookAroundCam)
		return;
	--FramesActiveLookAroundCam;
	fBetaAngleLookAroundCam += x_moved;
	if (CPad::NewMouseControllerState.LMB && CPad::NewMouseControllerState.RMB)
		fDistanceLookAroundCam = Max(3.0f, Min(15.0f, fDistanceLookAroundCam + 2.0f * y_moved));
	else
		fAlphaAngleLookAroundCam = Max(0.1f, Min(1.5f, fAlphaAngleLookAroundCam + y_moved));
	CVector camera_pt(
		fDistanceLookAroundCam * Sin(fBetaAngleLookAroundCam) * Cos(fAlphaAngleLookAroundCam),
		fDistanceLookAroundCam * Cos(fBetaAngleLookAroundCam) * Cos(fAlphaAngleLookAroundCam),
		fDistanceLookAroundCam * Sin(fAlphaAngleLookAroundCam)
	);
	CVector focus = CVector(CameraFocusX, CameraFocusY, CameraFocusZ);
	camera_pt += focus;
	KeepCameraBeforeWall(focus, camera_pt);
	CVector forward = focus - camera_pt;
	forward.Normalise();
	CVector right = CrossProduct(CVector(0.0f, 0.0f, 1.0f), forward);
	right.Normalise();
	CVector up = CrossProduct(forward, right);
	up.Normalise();
	TheCamera.GetForward() = forward;
	TheCamera.GetUp() = up;
	TheCamera.GetRight() = right;
	TheCamera.SetPosition(camera_pt);
	PassMatrixToRwCamera();
	TheCamera.CalculateDerivedValues();
	RwMatrixUpdate(RwFrameGetMatrix(RwCameraGetFrame(TheCamera.m_pRwCamera)));
	RwFrameUpdateObjects(RwCameraGetFrame(TheCamera.m_pRwCamera));
}
#endif
