#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

void
TurnPlayer(float heading)
{
	CPlayerPed *player = FindPlayerPed();
	if(player->bInVehicle){
		CVehicle *veh = player->m_pMyVehicle;
		veh->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		veh->SetTurnSpeed(0.0f, 0.0f, 0.0f);
		veh->SetOrientation(0.0f, 0.0f, heading);
		return;
	}
	player->m_fRotationCur = player->m_fRotationDest = heading;
	player->SetHeading(heading);
}

static void
GiveCameraToScript(int32 step, int32 cycle)
{
	CEntity *target = FindPlayerEntity();
	CPlayerPed *player = FindPlayerPed();
	int16 follow = player->bInVehicle ? CCam::MODE_CAM_ON_A_STRING : CCam::MODE_FOLLOWPED;
	CVector pos = target->GetPosition();
	switch(step){
	case 0:
		TheCamera.SetCamPositionForFixedMode(pos + CVector(8.0f, 8.0f, 4.0f), CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(target, CCam::MODE_FIXED, INTERPOLATION, CAMCONTROL_SCRIPT);
		break;
	case 1:
		TheCamera.Restore();
		break;
	case 2:
		TheCamera.SetCamPositionForFixedMode(pos + CVector(-10.0f, 5.0f, 6.0f), CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControlNoEntity(pos + CVector(0.0f, 20.0f, 0.0f), JUMP_CUT, CAMCONTROL_SCRIPT);
		break;
	case 3:
		TheCamera.RestoreWithJumpCut();
		break;
	case 4:
		TheCamera.SetParametersForScriptInterpolation(20.0f, 30.0f, 1500);
		TheCamera.TakeControl(target, follow, INTERPOLATION, CAMCONTROL_SCRIPT);
		break;
	case 5:
		if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
			TheCamera.SetZoomValueFollowPedScript(cycle % 4);
		else if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING)
			TheCamera.SetZoomValueCamStringScript(cycle % 4);
		break;
	case 6:
		TheCamera.Restore();
		break;
	case 7: // somebody between the player and the camera
		if(!player->bInVehicle)
			SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 0.8f, PI));
		TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
		break;
	}
}

void
UpdateViews(void)
{
	CPlayerPed *player = FindPlayerPed();
	int32 frame = ViewFrame();
	if(frame < 0 || player == nil || player->DyingOrDead())
		return;
	int32 cycle = frame / VIEW_CYCLE;
	frame %= VIEW_CYCLE;
	if(frame < VIEW_LOOKS*VIEW_LOOK_FRAMES){
		if(frame % VIEW_LOOK_FRAMES != 0)
			return;
		int32 look = frame / VIEW_LOOK_FRAMES;
		TurnPlayer(DEGTORAD(45.0f)*(look / 2) + 0.1f);
		if(look & 1)
			TheCamera.SetCameraDirectlyInFrontForFollowPed_CamOnAString();
		else
			TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
		return;
	}
	frame -= VIEW_LOOKS*VIEW_LOOK_FRAMES;
	if(frame % VIEW_SCRIPT_FRAMES == 0)
		GiveCameraToScript(frame / VIEW_SCRIPT_FRAMES, cycle);
}

// "cams": every 60 frames the switch of the debug menu asks for the next mode of the camera, also for those that no
// mission uses. Modes that need a path from a file or a second pad are left out. Every sixth mode is the normal one, so
// that the camera also comes back. The answers of the camera go into the hash. Use it with 3000 frames, on foot
// and in a car.
void
UpdateCams(void)
{
	enum { EVERY = 60 };
	static const uint8 modes[] = {
		CCam::MODE_REACTION, CCam::MODE_FOLLOW_PED_WITH_BIND, CCam::MODE_CHRIS, CCam::MODE_CIRCLE, CCam::MODE_BILL,
		CCam::MODE_SPECIAL_FIXED_FOR_SYPHON, CCam::MODE_PED_DEAD_BABY, CCam::MODE_ARRESTCAM_ONE, CCam::MODE_ARRESTCAM_TWO, CCam::MODE_FIXED,
		CCam::MODE_CAM_ON_TRAIN_ROOF, CCam::MODE_CAM_RUNNING_SIDE_TRAIN, CCam::MODE_BLOOD_ON_THE_TRACKS, CCam::MODE_IM_THE_PASSENGER_WOOWOO, CCam::MODE_PLAYER_FALLEN_WATER,
		CCam::MODE_SYPHON, CCam::MODE_SYPHON_CRIM_IN_FRONT, CCam::MODE_FIGHT_CAM, CCam::MODE_TOP_DOWN_PED, CCam::MODE_TOPDOWN,
		CCam::MODE_SNIPER, CCam::MODE_ROCKETLAUNCHER, CCam::MODE_M16_1STPERSON, CCam::MODE_1STPERSON, CCam::MODE_1STPERSON_RUNABOUT,
		CCam::MODE_SNIPER_RUNABOUT, CCam::MODE_ROCKETLAUNCHER_RUNABOUT, CCam::MODE_M16_1STPERSON_RUNABOUT, CCam::MODE_FIGHT_CAM_RUNABOUT, CCam::MODE_BEHINDBOAT,
	};
	CPlayerPed *player = FindPlayerPed();
	int32 frame = gFrame - gScenarioFrame - 1;
	if(frame < 0 || player == nil)
		return;
	if(frame % EVERY == 0){
		int32 n = frame / EVERY % (ARRAY_SIZE(modes) * 6 / 5);
		DebugCamMode = n % 6 == 5 ? CCam::MODE_NONE : modes[n - n/6];
		if(gTrace)
			fprintf(gTrace, "# cams: frame %d, mode %d\n", gFrame, DebugCamMode);
	}
	const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	gCamsHash.I32(cam.Mode);
	gCamsHash.Vec(cam.Source);
	gCamsHash.Vec(cam.Front);
	gCamsHash.Vec(TheCamera.GetPosition());
}

// "effects": every 30 frames another lasting particle effect starts in front of the camera, in each size.
void
UpdateEffects(void)
{
	enum { EFFECT_FRAMES = 30, NUM_EFFECTS = POBJECT_CATALINAS_SHOTGUNFLASH + 1 };
	if(gFrame % EFFECT_FRAMES != 0)
		return;
	static const float sizes[] = { 1.0f, 0.0f, 0.4f, 2.0f };
	static const CVector targets[] = { CVector(0.0f, 0.0f, 0.1f), CVector(0.05f, 0.03f, 0.08f), CVector(0.0f, 0.0f, 0.0f) };
	int32 turn = gFrame / EFFECT_FRAMES;
	int32 round = turn / NUM_EFFECTS;
	RwRGBA color = { (uint8)(round * 60), 200, 255, 255 };
	if(round == 0) // the colour of the effect itself
		color.red = color.green = color.blue = color.alpha = 0;
	CVector pos = TheCamera.GetPosition() + TheCamera.GetForward()*(turn % 11 == 10 ? 120.0f : 8.0f);
	CParticleObject::AddObject((uint16)(turn % NUM_EFFECTS), pos, targets[round % ARRAY_SIZE(targets)],
		sizes[round % ARRAY_SIZE(sizes)], turn % 7 == 6 ? 4000 : 1200, color, true);
}

// "glass": every 70 frames a window breaks or cracks, in each way that the game knows.
void
UpdateGlass(void)
{
	enum { GLASS_FRAMES = 70 };
	static const Smash panes[] = { { "glassfx1", 0, false }, { "glassfx3", 0, false }, { "glassfx55", 0, false } };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % GLASS_FRAMES != 0)
		return;
	int32 turn = gFrame / GLASS_FRAMES;
	bool ok = PlaceObjectToSmash(panes[turn / 6 % ARRAY_SIZE(panes)], PlaceAround(player, 6.0f, 0.2f));
	if(ok){
		CVector fwd = player->GetForward();
		CVector pos = gSmashed->GetPosition();
		switch(turn % 6){
		case 0: CGlass::WindowRespondsToCollision(gSmashed, 400.0f, fwd*0.2f, pos, false); break;
		case 1: CGlass::WindowRespondsToCollision(gSmashed, 100.0f, fwd*0.1f, pos, false); break;
		case 2: CGlass::WindowRespondsToSoftCollision(gSmashed, 60.0f); break;
		case 3:
			for(int32 i = 0; i < 12; i++)
				CGlass::WasGlassHitByBullet(gSmashed, pos);
			break;
		case 4: CGlass::WindowRespondsToExplosion(gSmashed, pos + fwd*4.0f); break;
		case 5: CGlass::WindowRespondsToExplosion(gSmashed, pos + fwd*20.0f); break;
		}
	}
	if(gTrace)
		fprintf(gTrace, "# glass %d at frame %d: %s\n", turn % 6, gFrame, ok ? "ok" : "no room");
}

// "onlook": every 300 frames peds around the player investigate one event each: a fire with and without a
// camera, a dead ped, an accident, a stall, and some walk or run there first or find the place taken.
void
UpdateOnlook(void)
{
	enum { ONLOOK_FRAMES = 300 };
	static const struct { eEventType event; float dist; bool camera, taken; } onlookers[] = {
		{ EVENT_FIRE, 2.0f, true, false }, { EVENT_FIRE, 2.0f, false, false }, { EVENT_DEAD_PED, 2.0f, false, false },
		{ EVENT_HIT_AND_RUN, 7.0f, false, false }, { EVENT_ICECREAM, 2.0f, false, false }, { EVENT_SHOPSTALL, 5.0f, false, false },
		{ EVENT_EXPLOSION, 12.0f, true, false }, { EVENT_ICECREAM, 5.0f, false, true }, { EVENT_ASSAULT, 2.0f, false, false },
		{ EVENT_ICECREAM, 4.0f, false, false }
	};
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % ONLOOK_FRAMES != 0)
		return;
	int32 turn = gFrame / ONLOOK_FRAMES;
	for(int32 i = 0; i < ARRAY_SIZE(onlookers); i++){
		float angle = i*TWOPI/ARRAY_SIZE(onlookers);
		CPed *ped = AddPedAt(PlaceAround(player, 6.0f, angle));
		if(ped == nil)
			continue;
		CVector place = PlaceAround(player, 6.0f + onlookers[i].dist, angle);
		CPed *other = onlookers[i].taken ? AddPedAt(place) : nil;
		if(other)
			other->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		ped->bHasACamera = onlookers[i].camera;
		ped->m_pEventEntity = player;
		player->RegisterReference(&ped->m_pEventEntity);
		ped->SetInvestigateEvent(onlookers[i].event, place, onlookers[i].dist > 3.0f ? 0.3f : 3.0f, i & 1 ? 9500 : 7000, angle);
		if(i == turn % ARRAY_SIZE(onlookers))
			WatchPed(ped);
	}
}

} // namespace harness

#endif
