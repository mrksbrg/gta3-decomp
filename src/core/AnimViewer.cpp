#include "common.h"

#include "Font.h"
#include "Pad.h"
#include "Text.h"
#include "main.h"
#include "Timer.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "General.h"
#include "Camera.h"
#include "Vehicle.h"
#include "PlayerSkin.h"
#include "PlayerInfo.h"
#include "World.h"
#include "Renderer.h"
#include "AnimManager.h"
#include "AnimViewer.h"
#include "PlayerPed.h"
#include "Pools.h"
#include "References.h"
#include "PathFind.h"
#include "HandlingMgr.h"
#include "TempColModels.h"
#include "Particle.h"
#include "CdStream.h"
#include "Messages.h"
#include "CarCtrl.h"
#include "FileLoader.h"
#include "ModelIndices.h"
#include "Clock.h"
#include "Timecycle.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "Shadows.h"
#include "Radar.h"
#include "Hud.h"
#include "debugmenu.h"

int CAnimViewer::animTxdSlot = 0;
CEntity *CAnimViewer::pTarget = nil;

void
CAnimViewer::Render(void) {
	if (pTarget) {
//		pTarget->GetPosition() = CVector(0.0f, 0.0f, 0.0f); // Only on Mobile
		if (pTarget) {
#ifdef FIX_BUGS
#ifdef PED_SKIN
			if(pTarget->IsPed() && IsClumpSkinned(pTarget->GetClump()))
				((CPed*)pTarget)->UpdateRpHAnim();
#endif
#endif
			pTarget->Render();
			CRenderer::RenderOneNonRoad(pTarget);
		}
	}
}

static int
FindAnimGroup(const char *animGroup)
{
	int groupId;
	for (groupId = 0; groupId < NUM_ANIM_ASSOC_GROUPS; groupId++) {
		if (!strcmp(animGroup, CAnimManager::GetAnimGroupName((AssocGroupId)groupId)))
			break;
	}
	return groupId;
}

static void
LoadSpecialChars()
{
	int fd = CFileMgr::OpenFile("DATA\\SPECIAL.TXT", "r");
	char animGroup[32], modelName[32];
	if (fd) {
		for (int lineId = 0; lineId < NUM_OF_SPECIAL_CHARS; lineId++) {
			if (!CFileMgr::ReadLine(fd, gString, 255))
				break;

			sscanf(gString, "%s %s", modelName, animGroup);
			int groupId;
			groupId = FindAnimGroup(animGroup);

			if (groupId != NUM_ANIM_ASSOC_GROUPS)
				((CPedModelInfo*)CModelInfo::GetModelInfo(MI_SPECIAL01 + lineId))->m_animGroup = groupId;

			CStreaming::RequestSpecialChar(lineId, modelName, STREAMFLAGS_DONT_REMOVE);
		}
		CFileMgr::CloseFile(fd);
	} else {
		// From xbox
		CStreaming::RequestSpecialChar(0, "luigi", STREAMFLAGS_DONT_REMOVE);
		CStreaming::RequestSpecialChar(1, "joey", STREAMFLAGS_DONT_REMOVE);
		CStreaming::RequestSpecialChar(2, "tony", STREAMFLAGS_DONT_REMOVE);
		CStreaming::RequestSpecialChar(3, "curly", STREAMFLAGS_DONT_REMOVE);
	}
}

void
CAnimViewer::Initialise(void) {
	// we need messages, messages needs hud, hud needs this
	CHud::m_Wants_To_Draw_Hud = false;

	animTxdSlot = CTxdStore::AddTxdSlot("generic");
	CTxdStore::Create(animTxdSlot);
	int hudSlot = CTxdStore::AddTxdSlot("hud");
	CTxdStore::LoadTxd(hudSlot, "MODELS/HUD.TXD");
	int particleSlot = CTxdStore::AddTxdSlot("particle");
	CTxdStore::LoadTxd(particleSlot, "MODELS/PARTICLE.TXD");
	CTxdStore::SetCurrentTxd(animTxdSlot);
	CPools::Initialise();
	CReferences::Init();
	TheCamera.Init();
	TheCamera.SetRwCamera(Scene.camera);
	TheCamera.Cams[TheCamera.ActiveCam].Distance = 5.0f;

	ThePaths.Init();
	ThePaths.AllocatePathFindInfoMem(4500);
	CCollision::Init();
	CWorld::Initialise();
	mod_HandlingManager.Initialise();
	CTempColModels::Initialise();
	CAnimManager::Initialise();
	CModelInfo::Initialise();
	CParticle::Initialise();
	CCarCtrl::Init();
	CPedStats::Initialise();
	CMessages::Init();
	CdStreamAddImage("MODELS\\GTA3.IMG");
	CFileLoader::LoadLevel("DATA\\ANIMVIEWER.DAT");
	CStreaming::Init();
	CStreaming::LoadInitialPeds();
	CStreaming::RequestSpecialModel(MI_PLAYER, "player", STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	CRenderer::Init();
	CRadar::Initialise();
	CRadar::LoadTextures();
	CVehicleModelInfo::LoadVehicleColours();
#ifdef FIX_BUGS
	CVehicleModelInfo::LoadEnvironmentMaps();
#endif
	CAnimManager::LoadAnimFiles();
	CWorld::PlayerInFocus = 0;
	CWeapon::InitialiseWeapons();
	CShadows::Init();
	CPed::Initialise();
	CTimer::Initialise();
	CClock::Initialise(60000);
	CTimeCycle::Initialise();
	CCarCtrl::Init();
	CPlayerPed *player = new CPlayerPed();
	player->SetPosition(0.0f, 0.0f, 0.0f); // This is 1000.f for all axes on Xbox, but 0.f on mobile?
	CWorld::Players[0].m_pPed = player;
	CDraw::SetFOV(120.0f);
	CDraw::ms_fLODDistance = 500.0f;

	LoadSpecialChars();
}

int
LastPedModelId(int modelId)
{
	CBaseModelInfo *model;
	for(;;){
		assert(modelId < MODELINFOSIZE);
		model = CModelInfo::GetModelInfo(modelId);
		if (model && model->GetModelType() == MITYPE_PED)
			break;
		modelId--;
	}
	return modelId;
}

int
FirstCarModelId(int modelId)
{
	CBaseModelInfo *model;
	for(;;){
		assert(modelId < MODELINFOSIZE);
		model = CModelInfo::GetModelInfo(modelId);
		if (model && model->GetModelType() == MITYPE_VEHICLE)
			break;
		modelId++;
	}
	return modelId;
}


static bool
CanModelBeShown(int modelId)
{
	return modelId != 5 && modelId != 6 && modelId != 405;
}

int
NextModelId(int modelId, int wantedChange)
{
	// Max. 2 trials wasn't here, it's me that added it.

	int tryCount = 2;
	int ogModelId = modelId;

	while(tryCount != 0) {
		modelId += wantedChange;
		if (modelId < 0 || modelId >= MODELINFOSIZE) {
			tryCount--;
			wantedChange = -wantedChange;
		} else if (CanModelBeShown(modelId) && CModelInfo::GetModelInfo(modelId)) {
			//int type = model->m_type;
			return modelId;
		}
	}
	return ogModelId;
}

void
PlayAnimation(RpClump *clump, AssocGroupId animGroup, AnimationId anim)
{
	CAnimBlendAssociation *currentAssoc = RpAnimBlendClumpGetAssociation(clump, anim);

	if (currentAssoc && currentAssoc->IsPartial())
		delete currentAssoc;

	RpAnimBlendClumpSetBlendDeltas(clump, ASSOC_PARTIAL, -8.0f);

	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(clump, animGroup, anim, 8.0f);
	animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	animAssoc->SetCurrentTime(0.0f);
	animAssoc->SetRun();
}

static void
RemoveTarget()
{
	if (CAnimViewer::pTarget) {
		CWorld::Remove(CAnimViewer::pTarget);
		if (CAnimViewer::pTarget)
			delete CAnimViewer::pTarget;
	}
	CAnimViewer::pTarget = nil;
}

static void
ReloadAnimations(bool &reloadIFP)
{
	if (reloadIFP) {
		RemoveTarget();
		
		// These calls were inside of LoadIFP function.
		CAnimManager::Shutdown();
		CAnimManager::Initialise();
		CAnimManager::LoadAnimFiles();

		reloadIFP = false;
	}
}

static void
ShowMessage(const char *text)
{
	AsciiToUnicode(text, gUString);
	CMessages::AddMessage(gUString, 1000, 0);
}

static void
SetDefaultColModel(CBaseModelInfo *modelInfo)
{
	if (!modelInfo->GetColModel()) {
		modelInfo->SetColModel(&CTempColModels::ms_colModelWheel1);
	}
}

static bool
IsPhysical(CEntity *entity)
{
	return entity->IsVehicle() || entity->IsPed() || entity->IsObject();
}

static void
ProcessVehicleButtons(CPad *pad, int modelId, int &nextModelId)
{
	if (pad->GetLeftShoulder1JustDown()) {
		nextModelId = LastPedModelId(modelId);
		ShowMessage("Switched to peds");
		// Start in mobile
	} else if (pad->GetSquareJustDown()) {
		CVehicleModelInfo::LoadVehicleColours();
		ShowMessage("Carcols.dat reloaded");
	}
}

static void
ChangeModel(CPad *pad, int modelId, int &nextModelId)
{
	if (pad->GetDPadLeftJustDown()) {
		nextModelId = NextModelId(modelId, -1);

		sprintf(gString, "Current model ID: %d", nextModelId);
		ShowMessage(gString);

	} else if (pad->GetDPadRightJustDown()) {
		nextModelId = NextModelId(modelId, 1);

		sprintf(gString, "Current model ID: %d", nextModelId);
		ShowMessage(gString);
	}
}

static void
UpdateWorld(void)
{
	CTimeCycle::Update();
	CWorld::Process();
	if (CAnimViewer::pTarget)
		TheCamera.Process();
}

static void
StopTarget(void)
{
	if (IsPhysical(CAnimViewer::pTarget)) {
		((CPhysical*)CAnimViewer::pTarget)->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	}
}

static void
PrepareObject(CBaseModelInfo *modelInfo)
{
	if (!modelInfo->GetColModel())
	{
		modelInfo->SetColModel(&CTempColModels::ms_colModelWheel1);
	}
	CAnimViewer::pTarget->SetStatus(STATUS_ABANDONED);
}

static void
ChooseEarlierAnim(int &animId)
{
	animId--;
	if (animId < 0) {
		animId = ANIM_STD_NUM - 1;
	}
}

static void
SwitchModelOrUpdateWorld(int &modelId, int nextModelId)
{
	if (nextModelId != modelId) {
		modelId = nextModelId;
		RemoveTarget();
		return;
	}

	UpdateWorld();
}

static void
CreateTarget(CBaseModelInfo *modelInfo, int modelId)
{
	if (modelInfo->GetModelType() == MITYPE_VEHICLE) {

		CVehicleModelInfo* veh = (CVehicleModelInfo*)modelInfo;
		if (veh->m_vehicleType == VEHICLE_TYPE_CAR) {
			CAnimViewer::pTarget = new CAutomobile(modelId, RANDOM_VEHICLE);
		} else if (veh->m_vehicleType == VEHICLE_TYPE_BOAT) {
			CAnimViewer::pTarget = new CBoat(modelId, RANDOM_VEHICLE);
		} else {
			CAnimViewer::pTarget = new CObject(modelId, true);
			SetDefaultColModel(modelInfo);
		}
		CAnimViewer::pTarget->SetStatus(STATUS_ABANDONED);
	} else if (modelInfo->GetModelType() == MITYPE_PED) {
		CAnimViewer::pTarget = new CPed(PEDTYPE_CIVMALE);
		CAnimViewer::pTarget->SetModelIndex(modelId);
	} else {
		CAnimViewer::pTarget = new CObject(modelId, true);
		PrepareObject(modelInfo);
	}
	CAnimViewer::pTarget->SetPosition(0.0f, 0.0f, 0.0f);
	CWorld::Add(CAnimViewer::pTarget);
	TheCamera.TakeControl(CAnimViewer::pTarget, CCam::MODE_MODELVIEW, JUMP_CUT, CAMCONTROL_SCRIPT);
}

static void
AnimateTargetPedCol(void)
{
#ifdef PED_SKIN
	if(IsClumpSkinned(CAnimViewer::pTarget->GetClump()))
		((CPedModelInfo *)CModelInfo::GetModelInfo(CAnimViewer::pTarget->GetModelIndex()))->AnimatePedColModelSkinned(CAnimViewer::pTarget->GetClump());
	else
#endif
		CPedModelInfo::AnimatePedColModel(((CPedModelInfo *)CModelInfo::GetModelInfo(CAnimViewer::pTarget->GetModelIndex()))->GetHitColModel(),
		                                  RpClumpGetFrame(CAnimViewer::pTarget->GetClump()));
	AsciiToUnicode("Ped Col model will be animated as long as you hold the button", gUString);
	CMessages::AddMessage(gUString, 100, 0);
}

static void
SetUpAnimGroup(CBaseModelInfo *modelInfo, int animId, AssocGroupId &animGroup, bool &reloadIFP)
{
	if (modelInfo->GetModelType() == MITYPE_PED) {
		int animGroup = ((CPedModelInfo*)modelInfo)->m_animGroup;

		if (animId > ANIM_STD_IDLE)
			animGroup = ASSOCGRP_STD;

		ReloadAnimations(reloadIFP);
	} else {
		animGroup = ASSOCGRP_STD;
	}
}

static void
ChooseLaterAnim(int &animId)
{
	animId = (animId == (ANIM_STD_NUM - 1) ? 0 : animId + 1);
}

static void
CreateTargetOnce(CBaseModelInfo *modelInfo, int modelId)
{
	if (!CAnimViewer::pTarget) {
		CreateTarget(modelInfo, modelId);
	}
}

static void
ProcessOtherPedButtons(CPad *pad, int modelId, int &nextModelId)
{
	if (pad->GetStartJustDown()) {

	} else if (pad->GetLeftShoulder1JustDown()) {
		nextModelId = FirstCarModelId(modelId);
		ShowMessage("Switched to vehicles");
		// Originally it was GetPad(1)->LeftShoulder2
	} else if (pad->NewState.Triangle) {
		AnimateTargetPedCol();
	}
}

static void
ProcessButtonsWithoutPed(CPad *pad, CBaseModelInfo *modelInfo, int modelId, int &nextModelId)
{
	if (modelInfo->GetModelType() == MITYPE_VEHICLE) {

		ProcessVehicleButtons(pad, modelId, nextModelId);
	}
}

void
CAnimViewer::Update(void)
{
	static int modelId = 0;
	static int animId = 0;
	static bool reloadIFP = false;

	AssocGroupId animGroup = ASSOCGRP_STD;
	int nextModelId = modelId;
	CBaseModelInfo *modelInfo = CModelInfo::GetModelInfo(modelId);

	SetUpAnimGroup(modelInfo, animId, animGroup, reloadIFP);
	CPad::UpdatePads();
	CPad* pad = CPad::GetPad(0);
#ifdef DEBUGMENU
	DebugMenuProcess();
#endif

	CStreaming::UpdateForAnimViewer();
	CStreaming::RequestModel(modelId, 0);
	if (CStreaming::HasModelLoaded(modelId)) {

		CreateTargetOnce(modelInfo, modelId);
		StopTarget();
#ifdef FIX_BUGS
		// so we don't end up in the water
		pTarget->GetMatrix().GetPosition().z = 10.0f;
#else
		pTarget->GetMatrix().GetPosition().z = 0.0f;

#endif

		if (modelInfo->GetModelType() == MITYPE_PED) {
			((CPed*)pTarget)->bKindaStayInSamePlace = true;

			// Triangle in mobile
			if (pad->GetSquareJustDown()) {
				reloadIFP = true;
				ShowMessage("IFP reloaded");

			} else if (pad->GetCrossJustDown()) {
				PlayAnimation(pTarget->GetClump(), animGroup, (AnimationId)animId);
				ShowMessage("Animation restarted");

			} else if (pad->GetCircleJustDown()) {
				PlayAnimation(pTarget->GetClump(), animGroup, ANIM_STD_IDLE);
				ShowMessage("Idle animation playing");

			} else if (pad->GetDPadUpJustDown()) {
				ChooseEarlierAnim(animId);
				PlayAnimation(pTarget->GetClump(), animGroup, (AnimationId)animId);

				sprintf(gString, "Current anim: %d", animId);
				ShowMessage(gString);

			} else if (pad->GetDPadDownJustDown()) {
				ChooseLaterAnim(animId);
				PlayAnimation(pTarget->GetClump(), animGroup, (AnimationId)animId);

				sprintf(gString, "Current anim: %d", animId);
				ShowMessage(gString);

			} else
				ProcessOtherPedButtons(pad, modelId, nextModelId);
		} else
			ProcessButtonsWithoutPed(pad, modelInfo, modelId, nextModelId);
	}

	ChangeModel(pad, modelId, nextModelId);
	// There were extra codes here to let us change model id by 50, but xbox CPad struct is different, so I couldn't port.

	SwitchModelOrUpdateWorld(modelId, nextModelId);
}

void
CAnimViewer::Shutdown(void)
{
	if (CWorld::Players[0].m_pPed)
		delete CWorld::Players[0].m_pPed;

	CWorld::ShutDown();
	CModelInfo::ShutDown();
	CAnimManager::Shutdown();
	CTimer::Shutdown();
	CStreaming::Shutdown();
	CTxdStore::RemoveTxdSlot(animTxdSlot);
}
