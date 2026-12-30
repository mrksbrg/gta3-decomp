#include "common.h"
#include "main.h"

#include "Timer.h"
#include "ModelIndices.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "Pad.h"
#include "Camera.h"
#include "Coronas.h"
#include "World.h"
#include "Ped.h"
#include "DMAudio.h"
#include "HandlingMgr.h"
#include "Train.h"
#include "AudioScriptObject.h"

static CTrainNode* pTrackNodes;
static int16 NumTrackNodes;
static float StationDist[3] = { 873.0f, 1522.0f, 2481.0f };
static float TotalLengthOfTrack;
static float TotalDurationOfTrack;
static CTrainInterpolationLine aLineBits[17];
static float EngineTrackPosition[2];
static float EngineTrackSpeed[2];

static CTrainNode* pTrackNodes_S;
static int16 NumTrackNodes_S;
static float StationDist_S[4] = { 55.0f, 1388.0f, 2337.0f, 3989.0f };
static float TotalLengthOfTrack_S;
static float TotalDurationOfTrack_S;
static CTrainInterpolationLine aLineBits_S[18];
static float EngineTrackPosition_S[4];
static float EngineTrackSpeed_S[4];

CVector CTrain::aStationCoors[3];
CVector CTrain::aStationCoors_S[4];

static bool bTrainArrivalAnnounced[3] = {false, false, false};

CTrain::CTrain(int32 id, uint8 CreatedBy)
 : CVehicle(CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(id);
	m_vehType = VEHICLE_TYPE_TRAIN;
	pHandling = mod_HandlingManager.GetHandlingData((tVehicleType)mi->m_handlingId);
	SetModelIndex(id);

	Doors[0].Init(0.8f, 0.0f, 1, 0);
	Doors[1].Init(-0.8f, 0.0f, 0, 0);

	m_fMass = 100000000.0f;
	m_fTurnMass = 100000000.0f;
	m_fAirResistance = 0.9994f;
	m_fElasticity = 0.05f;

	m_bProcessDoor = true;
	m_bTrainStopping = false;
	m_nTrackId = TRACK_ELTRAIN;
	m_nNumMaxPassengers = 5;
	m_nDoorTimer = CTimer::GetTimeInMilliseconds();
	m_nDoorState = TRAIN_DOOR_CLOSED;

	bUsesCollision = true;
	SetStatus(STATUS_TRAIN_MOVING);

#ifdef FIX_BUGS
	m_isFarAway = true;
#endif
}

void
CTrain::SetModelIndex(uint32 id)
{
	int i;

	CVehicle::SetModelIndex(id);
	for(i = 0; i < NUM_TRAIN_NODES; i++)
		m_aTrainNodes[i] = nil;
	CClumpModelInfo::FillFrameArray(GetClump(), m_aTrainNodes);
}

static void
UpdateTrainStatus(CTrain *train, float speed)
{
	if(speed > 0.001f){
		train->SetStatus(STATUS_TRAIN_MOVING);
		train->m_bTrainStopping = false;
		train->m_bProcessDoor = true;
	}else{
		train->SetStatus(STATUS_TRAIN_NOT_MOVING);
		train->m_bTrainStopping = true;
	}
}

static void
CloseDoorsSlowly(CTrain *train)
{
	if(CTimer::GetTimeInMilliseconds() < train->m_nDoorTimer){
		train->OpenTrainDoor((train->m_nDoorTimer - CTimer::GetTimeInMilliseconds())/1000.0f);
	}else{
		train->OpenTrainDoor(0.0f);
		train->m_nDoorState = TRAIN_DOOR_CLOSED;
		train->m_bProcessDoor = false;
	}
}

static void
StartClosingDoors(CTrain *train)
{
	if(!train->m_bTrainStopping){
		train->m_nDoorTimer = CTimer::GetTimeInMilliseconds() + 1000;
		train->m_nDoorState = TRAIN_DOOR_CLOSING;
		DMAudio.PlayOneShot(train->m_audioEntityId, SOUND_TRAIN_DOOR_OPEN, 0.0f);
	}
}

static void
UpdatePositionInWorld(CTrain *train)
{
	train->GetMatrix().UpdateRW();
	train->UpdateRwFrame();
	train->RemoveAndAdd();

	train->bIsStuck = false;
	train->bIsInSafePosition = true;
	train->bWasPostponed = false;
}

static void
SetModelAgain(CTrain *train)
{
	if(train->m_rwObject == nil){
		train->m_modelIndex = -1;
		train->SetModelIndex(MI_TRAIN);
	}
}

static void
KeepOpeningDoors(CTrain *train)
{
	if(CTimer::GetTimeInMilliseconds() < train->m_nDoorTimer){
		train->OpenTrainDoor(1.0f - (train->m_nDoorTimer - CTimer::GetTimeInMilliseconds())/1000.0f);
	}else{
		train->OpenTrainDoor(1.0f);
		train->m_nDoorState = TRAIN_DOOR_OPEN;
	}
}

static void
ShakePadInTrain(CTrain *train)
{
	if(train->m_fWagonPosition == 20.0f && train->m_fSpeed > 0.0001f)
		if(Abs(TheCamera.GetPosition().z - train->GetPosition().z) < 15.0f)
			CPad::GetPad(0)->StartShake_Train(train->GetPosition().x, train->GetPosition().y);
}

static void
PlaceOnTrack(CTrain *train, float *engineTrackSpeed, const CVector &posRear, const CVector &posFront)
{
	train->SetPosition((posRear + posFront)/2.0f);
	CVector fwd = posFront - posRear;
	fwd.Normalise();
	CVector right = CrossProduct(fwd, CVector(0.0f, 0.0f, 1.0f));
	right.Normalise();
	CVector up = CrossProduct(right, fwd);
	train->GetRight() = right;
	train->GetUp() = up;
	train->GetForward() = fwd;

	// Set speed
	train->m_vecMoveSpeed = fwd*engineTrackSpeed[train->m_nWagonGroup]/60.0f;
	train->m_fSpeed = engineTrackSpeed[train->m_nWagonGroup]/60.0f;
	train->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);

	UpdateTrainStatus(train, engineTrackSpeed[train->m_nWagonGroup]);

	train->m_isFarAway = !((posFront - TheCamera.GetPosition()).Magnitude2D() < sq(250.0f));

	ShakePadInTrain(train);
}

static void
PlaceOnTrackAndMoveDoors(CTrain *train, float *engineTrackSpeed, const CVector &posRear, const CVector &posFront)
{
	PlaceOnTrack(train, engineTrackSpeed, posRear, posFront);

	if(train->m_bProcessDoor)
		switch(train->m_nDoorState){
		case TRAIN_DOOR_CLOSED:
			if(train->m_bTrainStopping){
				train->m_nDoorTimer = CTimer::GetTimeInMilliseconds() + 1000;
				train->m_nDoorState = TRAIN_DOOR_OPENING;
				DMAudio.PlayOneShot(train->m_audioEntityId, SOUND_TRAIN_DOOR_CLOSE, 0.0f);
			}
			break;

		case TRAIN_DOOR_OPENING:
			KeepOpeningDoors(train);
			break;

		case TRAIN_DOOR_OPEN:
			StartClosingDoors(train);
			break;

		case TRAIN_DOOR_CLOSING:
			CloseDoorsSlowly(train);
			break;
		}
}

static void
RequestModelOnSameLevel(CTrain *train)
{
	if(FindPlayerCoors().z * train->GetPosition().z >= 0.0f)
		CStreaming::RequestModel(MI_TRAIN, STREAMFLAGS_DEPENDENCY);
}

static void
DeleteModelOfFarWagon(CTrain *train)
{
	if(train->m_rwObject)
		train->DeleteRwObject();
}

static void
RequestOrRemoveModel(CTrain *train)
{
	if(train->m_isFarAway){
		DeleteModelOfFarWagon(train);
	}else if(CStreaming::HasModelLoaded(MI_TRAIN)){
		SetModelAgain(train);
	}else{
		RequestModelOnSameLevel(train);
	}
}

static bool
IsUpdatedLater(CTrain *train)
{
	return gbModelViewer || train->m_isFarAway && (CTimer::GetFrameCounter() + train->m_nWagonId) & 0xF;
}

static void
WrapAroundTrack(float &position, float totalLengthOfTrack)
{
	if(position < 0.0f)
		position += totalLengthOfTrack;
}

static void
HitStuffNear(CTrain *self, const CVector &front)
{
	int x, xmin, xmax;
	int y, ymin, ymax;

	xmin = CWorld::GetSectorIndexX(front.x - 3.0f);
	if(xmin < 0) xmin = 0;
	xmax = CWorld::GetSectorIndexX(front.x + 3.0f);
	if(xmax > NUMSECTORS_X-1) xmax = NUMSECTORS_X-1;
	ymin = CWorld::GetSectorIndexY(front.y - 3.0f);
	if(ymin < 0) ymin = 0;
	ymax = CWorld::GetSectorIndexY(front.y + 3.0f);
	if(ymax > NUMSECTORS_Y-1) ymax = NUMSECTORS_X-1;

	CWorld::AdvanceCurrentScanCode();

	for(y = ymin; y <= ymax; y++)
		for(x = xmin; x <= xmax; x++){
			CSector *s = CWorld::GetSector(x, y);
			self->TrainHitStuff(s->m_lists[ENTITYLIST_VEHICLES]);
			self->TrainHitStuff(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
			self->TrainHitStuff(s->m_lists[ENTITYLIST_PEDS]);
			self->TrainHitStuff(s->m_lists[ENTITYLIST_PEDS_OVERLAP]);
		}
}

static float
FindEndOfTrackSegment(CTrainNode *trackNodes, int16 numTrackNodes, float totalLengthOfTrack, int &nextTrackNode)
{
	float pos2;
	if(nextTrackNode < numTrackNodes)
		pos2 = trackNodes[nextTrackNode].t;
	else{
		nextTrackNode = 0;
		pos2 = totalLengthOfTrack;
	}
	return pos2;
}

// A part of a track, from one position to another
struct PartOfTrack
{
	float start;
	float end;
};

static bool
IsOutsideTrackSegment(float trackPosition, const PartOfTrack &part)
{
	return trackPosition < part.start || trackPosition > part.end;
}

void
CTrain::ProcessControl(void)
{
	if(IsUpdatedLater(this))
		return;

	CTrainNode *trackNodes;
	int16 numTrackNodes;
	float totalLengthOfTrack;
	float *engineTrackPosition;
	float *engineTrackSpeed;

	if(m_nTrackId == TRACK_SUBWAY){
		trackNodes = pTrackNodes_S;
		numTrackNodes = NumTrackNodes_S;
		totalLengthOfTrack = TotalLengthOfTrack_S;
		engineTrackPosition = EngineTrackPosition_S;
		engineTrackSpeed = EngineTrackSpeed_S;
	}else{
		trackNodes = pTrackNodes;
		numTrackNodes = NumTrackNodes;
		totalLengthOfTrack = TotalLengthOfTrack;
		engineTrackPosition = EngineTrackPosition;
		engineTrackSpeed = EngineTrackSpeed;
	}

	float trackPositionRear = engineTrackPosition[m_nWagonGroup] - m_fWagonPosition;
	WrapAroundTrack(trackPositionRear, totalLengthOfTrack);

	// Advance current node to appropriate position
	float pos1, pos2;
	int nextTrackNode = m_nCurTrackNode + 1;
	pos1 = trackNodes[m_nCurTrackNode].t;
	pos2 = FindEndOfTrackSegment(trackNodes, numTrackNodes, totalLengthOfTrack, nextTrackNode);
	while(IsOutsideTrackSegment(trackPositionRear, { pos1, pos2 })){
		m_nCurTrackNode = (m_nCurTrackNode+1) % numTrackNodes;
		nextTrackNode = m_nCurTrackNode + 1;
		pos1 = trackNodes[m_nCurTrackNode].t;
		pos2 = FindEndOfTrackSegment(trackNodes, numTrackNodes, totalLengthOfTrack, nextTrackNode);
	}
	float dist = trackNodes[nextTrackNode].t - trackNodes[m_nCurTrackNode].t;
	WrapAroundTrack(dist, totalLengthOfTrack);
	float f = (trackPositionRear - trackNodes[m_nCurTrackNode].t)/dist;
	CVector posRear = (1.0f - f)*trackNodes[m_nCurTrackNode].p + f*trackNodes[nextTrackNode].p;

	// Now same again for the front
	float trackPositionFront = trackPositionRear + 20.0f;
	if(trackPositionFront > totalLengthOfTrack)
		trackPositionFront -= totalLengthOfTrack;
	int curTrackNodeFront = m_nCurTrackNode;
	int nextTrackNodeFront = curTrackNodeFront + 1;
	pos1 = trackNodes[curTrackNodeFront].t;
	pos2 = FindEndOfTrackSegment(trackNodes, numTrackNodes, totalLengthOfTrack, nextTrackNodeFront);
	while(IsOutsideTrackSegment(trackPositionFront, { pos1, pos2 })){
		curTrackNodeFront = (curTrackNodeFront+1) % numTrackNodes;
		nextTrackNodeFront = curTrackNodeFront + 1;
		pos1 = trackNodes[curTrackNodeFront].t;
		pos2 = FindEndOfTrackSegment(trackNodes, numTrackNodes, totalLengthOfTrack, nextTrackNodeFront);
	}
	dist = trackNodes[nextTrackNodeFront].t - trackNodes[curTrackNodeFront].t;
	WrapAroundTrack(dist, totalLengthOfTrack);
	f = (trackPositionFront - trackNodes[curTrackNodeFront].t)/dist;
	CVector posFront = (1.0f - f)*trackNodes[curTrackNodeFront].p + f*trackNodes[nextTrackNodeFront].p;

	// Now set matrix
	PlaceOnTrackAndMoveDoors(this, engineTrackSpeed, posRear, posFront);

	UpdatePositionInWorld(this);

	// request/remove model
	RequestOrRemoveModel(this);

	// Hit stuff
	if(m_bIsFirstWagon && GetStatus()== STATUS_TRAIN_MOVING){
		CVector front = GetPosition() + GetForward()*GetColModel()->boundingBox.max.y + m_vecMoveSpeed*CTimer::GetTimeStep();

		HitStuffNear(this, front);
	}
}



static void
StoreElTrainStationCoors()
{
	int i, j;

	for(i = 0; i < 3; i++){
		for(j = 0; pTrackNodes[j].t < StationDist[i]; j++);
		CTrain::aStationCoors[i] = pTrackNodes[j].p;
	}
}

static void
StoreSubwayStationCoors()
{
	int i, j;

	for(i = 0; i < 4; i++){
		for(j = 0; pTrackNodes_S[j].t < StationDist_S[i]; j++);
		CTrain::aStationCoors_S[i] = pTrackNodes_S[j].p;
	}
}

static void
StoreStationCoors()
{
	StoreElTrainStationCoors();
	StoreSubwayStationCoors();
}

void
CTrain::InitTrains(void)
{
	int i;
	CTrain *train;

	// El train
	if(pTrackNodes == nil)
		ReadAndInterpretTrackFile({ "data\\paths\\tracks.dat", 3, StationDist,
			&TotalLengthOfTrack, &TotalDurationOfTrack, aLineBits }, &pTrackNodes, &NumTrackNodes, false);
	// Subway
	if(pTrackNodes_S == nil)
		ReadAndInterpretTrackFile({ "data\\paths\\tracks2.dat", 4, StationDist_S,
			&TotalLengthOfTrack_S, &TotalDurationOfTrack_S, aLineBits_S }, &pTrackNodes_S, &NumTrackNodes_S, true);

	int trainId;
	CStreaming::LoadAllRequestedModels(false);
	if(CModelInfo::GetModelInfo("train", &trainId))
		CStreaming::RequestModel(trainId, 0);
	CStreaming::LoadAllRequestedModels(false);

	// El-Train wagons
	float wagonPositions[] = { 0.0f, 20.0f, 40.0f,  0.0f, 20.0f };
	int8 firstWagon[]  = { 1, 0, 0,  1, 0 };
	int8 lastWagon[]   = { 0, 0, 1,  0, 1 };
	int16 wagonGroup[] = { 0, 0, 0,  1, 1 };
	for(i = 0; i < 5; i++){
		train = new CTrain(MI_TRAIN, PERMANENT_VEHICLE);
		train->GetMatrix().SetTranslate(0.0f, 0.0f, 0.0f);
		train->SetStatus(STATUS_ABANDONED);
		train->bIsLocked = true;
		train->m_fWagonPosition = wagonPositions[i];
		train->m_bIsFirstWagon = firstWagon[i];
		train->m_bIsLastWagon = lastWagon[i];
		train->m_nWagonGroup = wagonGroup[i];
		train->m_nWagonId = i;
		train->m_nCurTrackNode = 0;
		CWorld::Add(train);
	}

	// Subway wagons
	float wagonPositions_S[] = { 0.0f, 20.0f,  0.0f, 20.0f,  0.0f, 20.0f,  0.0f, 20.0f };
	int8 firstWagon_S[]  = { 1, 0,  1, 0,  1, 0,  1, 0 };
	int8 lastWagon_S[]   = { 0, 1,  0, 1,  0, 1,  0, 1 };
	int16 wagonGroup_S[] = { 0, 0,  1, 1,  2, 2,  3, 3 };
	for(i = 0; i < 8; i++){
		train = new CTrain(MI_TRAIN, PERMANENT_VEHICLE);
		train->GetMatrix().SetTranslate(0.0f, 0.0f, 0.0f);
		train->SetStatus(STATUS_ABANDONED);
		train->bIsLocked = true;
		train->m_fWagonPosition = wagonPositions_S[i];
		train->m_bIsFirstWagon = firstWagon_S[i];
		train->m_bIsLastWagon = lastWagon_S[i];
		train->m_nWagonGroup = wagonGroup_S[i];
		train->m_nWagonId = i;
		train->m_nCurTrackNode = 0;
		train->m_nTrackId = TRACK_SUBWAY;
		CWorld::Add(train);
	}

	// This code is actually useless, it seems it was used for announcements once
	StoreStationCoors();
}

void
CTrain::Shutdown(void)
{
	delete[] pTrackNodes;
	delete[] pTrackNodes_S;
	pTrackNodes = nil;
	pTrackNodes_S = nil;
}

void
PlayAnnouncement(uint8 sound, uint8 station)
{
	// this was gone in a PC version but inlined on PS2
	cAudioScriptObject *obj = new cAudioScriptObject;
	obj->AudioId = sound;
	obj->Posn = CTrain::aStationCoors[station];
	obj->AudioEntity = AEHANDLE_NONE;
	DMAudio.CreateOneShotScriptObject(obj);
}

static void
WrapAtStartOfTrack(float &preDist)
{
	if (preDist < 0.0f)
		preDist += TotalLengthOfTrack;
}

static bool
IsEngineBetween(int engine, const PartOfTrack &part)
{
	return EngineTrackPosition[engine] > part.start && EngineTrackPosition[engine] < part.end;
}

static void
WrapBehindStation(float &postDist)
{
#ifdef FIX_BUGS
	if (postDist > TotalLengthOfTrack)
		postDist -= TotalLengthOfTrack;
#else
	if (postDist < 0.0f) // does this even make sense here?
		postDist += TotalLengthOfTrack;
#endif
}

// A station of the elevated railway, and a train that comes to it
struct TrainAtStation
{
	int station;
	int train;
};

static bool
AnnounceTrain(const TrainAtStation &which)
{
	if (!bTrainArrivalAnnounced[which.station]) {
		float preDist = StationDist[which.station] - 100.0f;
		WrapAtStartOfTrack(preDist);
		if (IsEngineBetween(which.train, { preDist, StationDist[which.station] })) {
			bTrainArrivalAnnounced[which.station] = true;
			PlayAnnouncement(SCRIPT_SOUND_TRAIN_ANNOUNCEMENT_1, which.station);
			return true;
		}
		return false;
	}

	float postDist = StationDist[which.station] + 10.0f;
	WrapBehindStation(postDist);
	if (IsEngineBetween(which.train, { StationDist[which.station], postDist })) {
		bTrainArrivalAnnounced[which.station] = false;
		PlayAnnouncement(SCRIPT_SOUND_TRAIN_ANNOUNCEMENT_2, which.station);
		return true;
	}
	return false;
}

void
ProcessTrainAnnouncements(void)
{
	for (int i = 0; i < ARRAY_SIZE(StationDist); i++) {
		for (int j = 0; j < ARRAY_SIZE(EngineTrackPosition); j++) {
			if (AnnounceTrain({ i, j }))
				break;
		}
	}
}

static bool
IsCameraNearElTrain()
{
	return TheCamera.GetPosition().x > 200.0f && TheCamera.GetPosition().x < 1600.0f &&
		TheCamera.GetPosition().y > -1000.0f && TheCamera.GetPosition().y < 500.0f;
}

static void
MoveElTrain(int i, int j, float deltaT)
{
	switch(aLineBits[j].type){
	case 0:	// standing still
		EngineTrackPosition[i] = aLineBits[j].position;
		EngineTrackSpeed[i] = 0.0f;
		break;
	case 1:	// moving with constant speed
		EngineTrackPosition[i] = aLineBits[j].position + aLineBits[j].speed*deltaT;
		EngineTrackSpeed[i] = (TotalDurationOfTrack*1000.0f/0x20000) * aLineBits[j].speed;
		break;
	case 2:	// accelerating/braking
		EngineTrackPosition[i] = aLineBits[j].position + (aLineBits[j].speed + aLineBits[j].acceleration*deltaT)*deltaT;
		EngineTrackSpeed[i] = (TotalDurationOfTrack*1000.0f/0x20000)*aLineBits[j].speed + 2.0f*aLineBits[j].acceleration*deltaT;
		break;
	}
}

static void
UpdateElTrain(void)
{
	int i, j;
	uint32 time;
	float t, deltaT;

	time = CTimer::GetTimeInMilliseconds();
	for(i = 0; i < 2; i++){
		t = TotalDurationOfTrack * (float)(time & 0x1FFFF)/0x20000;
		// find current frame
		for(j = 0; t > aLineBits[j+1].time; j++);

		deltaT = t - aLineBits[j].time;
		MoveElTrain(i, j, deltaT);

		// time offset for each train
		time += 0x20000/2;
	}
}

void
CTrain::UpdateTrains(void)
{
	int i, j;
	uint32 time;
	float t, deltaT;

	if(IsCameraNearElTrain()){
		// Update El-Train

		UpdateElTrain();

		ProcessTrainAnnouncements();
	}

	// Update Subway
	time = CTimer::GetTimeInMilliseconds();
	for(i = 0; i < 4; i++){
		t = TotalDurationOfTrack_S * (float)(time & 0x3FFFF)/0x40000;
		// find current frame
		for(j = 0; t > aLineBits_S[j+1].time; j++);

		deltaT = t - aLineBits_S[j].time;
		switch(aLineBits_S[j].type){
		case 0:	// standing still
			EngineTrackPosition_S[i] = aLineBits_S[j].position;
			EngineTrackSpeed_S[i] = 0.0f;
			break;
		case 1:	// moving with constant speed
			EngineTrackPosition_S[i] = aLineBits_S[j].position + aLineBits_S[j].speed*deltaT;
			EngineTrackSpeed_S[i] = (TotalDurationOfTrack*1000.0f/0x40000) * aLineBits_S[j].speed;
			break;
		case 2:	// accelerating/braking
			EngineTrackPosition_S[i] = aLineBits_S[j].position + (aLineBits_S[j].speed + aLineBits_S[j].acceleration*deltaT)*deltaT;
			EngineTrackSpeed_S[i] = (TotalDurationOfTrack*1000.0f/0x40000)*aLineBits_S[j].speed + 2.0f*aLineBits_S[j].acceleration*deltaT;
			break;
		}

		// time offset for each train
		time += 0x40000/4;
	}
}
