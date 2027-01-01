#include "common.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "Boat.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "RpAnimBlend.h"
#include "ControllerConfig.h"
#include "Pad.h"
#include "Frontend.h"
#include "General.h"
#include "Renderer.h"
#include "Shadows.h"
#include "Hud.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "MBlur.h"
#include "SceneEdit.h"
#include "Debug.h"
#include "Camera.h"
#include "DMAudio.h"
#include "CamDebugHelpers.h"

#ifdef IMPROVED_CAMERA

#define KEYJUSTDOWN(k) ControlsManager.GetIsKeyboardKeyJustDown((RsKeyCodes)k)
#define KEYDOWN(k) ControlsManager.GetIsKeyboardKeyDown((RsKeyCodes)k)
#define CTRLJUSTDOWN(key) \
	       ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYJUSTDOWN((RsKeyCodes)key) || \
	        (KEYJUSTDOWN(rsLCTRL) || KEYJUSTDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#define CTRLDOWN(key) ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))


static void
TeleportPlayerTo(const CVector &Source)
{
	if(FindPlayerVehicle())
		FindPlayerVehicle()->Teleport(Source);
	else
		CWorld::Players[CWorld::PlayerInFocus].m_pPed->SetPosition(Source);
}

static void
UpdatePanSpeedX(float &PanSpeedX)
{
	if(KEYDOWN(rsRIGHT) || KEYDOWN('D'))
		PanSpeedX += 0.1f;
	else if(KEYDOWN(rsLEFT) || KEYDOWN('A'))
		PanSpeedX -= 0.1f;
	else
		PanSpeedX = 0.0f;
	if(PanSpeedX > 70.0f) PanSpeedX = 70.0f;
	if(PanSpeedX < -70.0f) PanSpeedX = -70.0f;
}

static void
UpdatePanSpeedY(float &PanSpeedY)
{
	if(KEYDOWN(rsUP))
		PanSpeedY += 0.1f;
	else if(KEYDOWN(rsDOWN))
		PanSpeedY -= 0.1f;
	else
		PanSpeedY = 0.0f;
	if(PanSpeedY > 70.0f) PanSpeedY = 70.0f;
	if(PanSpeedY < -70.0f) PanSpeedY = -70.0f;
}

static void
LimitSpeed(float &speed)
{
	if(speed > 70.0f) speed = 70.0f;
	if(speed < -70.0f) speed = -70.0f;
}

static void
UpdateSpeed(float &Speed)
{
	if(CPad::GetPad(1)->GetSquare() || KEYDOWN('W'))
		Speed += 0.1f;
	else if(CPad::GetPad(1)->GetCross() || KEYDOWN('S'))
		Speed -= 0.1f;
	else
		Speed = 0.0f;
	LimitSpeed(Speed);
}

static void
StayInsideSectors(CCam *cam)
{
	// stay inside sectors
	while(CWorld::GetSectorX(cam->Source.x) > NUMSECTORS_X-5.0f)
		cam->Source.x -= 1.0f;
	while(CWorld::GetSectorX(cam->Source.x) < 5.0f)
		cam->Source.x += 1.0f;
	while(CWorld::GetSectorY(cam->Source.y) > NUMSECTORS_X-5.0f)
		cam->Source.y -= 1.0f;
	while(CWorld::GetSectorY(cam->Source.y) < 5.0f)
		cam->Source.y += 1.0f;
}

static void
LimitAlpha(CCam *cam)
{
	if(cam->Alpha > DEGTORAD(89.5f)) cam->Alpha = DEGTORAD(89.5f);
	else if(cam->Alpha < DEGTORAD(-89.5f)) cam->Alpha = DEGTORAD(-89.5f);
}

static void
WriteWhereCamLooks(CCam *cam)
{
	if(CHud::m_Wants_To_Draw_Hud){
		char str[256];
		sprintf(str, "CamX: %f CamY: %f  CamZ:  %f", cam->Source.x, cam->Source.y, cam->Source.z);
		sprintf(str, "Frontx: %f, Fronty: %f, Frontz: %f ", cam->Front.x, cam->Front.y, cam->Front.z);
		sprintf(str, "Look@: %f, Look@: %f, Look@: %f ", cam->Front.x + cam->Source.x, cam->Front.y + cam->Source.y, cam->Front.z + cam->Source.z);
	}
}

static void
StayAboveBottom(CCam *cam)
{
	if(cam->Source.z < -450.0f)
		cam->Source.z = -450.0f;
}

static void
TurnWithLeftStick(CCam *cam)
{
	cam->Alpha += DEGTORAD(CPad::GetPad(1)->GetLeftStickY()) / 50.0f;
	cam->Beta  += DEGTORAD(CPad::GetPad(1)->GetLeftStickX()*1.5f) / 19.0f;
}

static void
LookAhead(CCam *cam, CVector &TargetCoors)
{
	TargetCoors.x = cam->Source.x + Cos(cam->Alpha) * Sin(cam->Beta) * 7.0f;
	TargetCoors.y = cam->Source.y + Cos(cam->Alpha) * Cos(cam->Beta) * 7.0f;
	TargetCoors.z = cam->Source.z + Sin(cam->Alpha) * 3.0f;
}

void
CCam::Process_Debug(const CVector&, float, float, float)
{
	static float Speed = 0.0f;
	static float PanSpeedX = 0.0f;
	static float PanSpeedY = 0.0f;
	CVector TargetCoors;

	RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);
	FOV = DefaultFOV;
	TurnWithLeftStick(this);
	if(CPad::GetPad(0)->GetLeftMouse()){
		Alpha += DEGTORAD(CPad::GetPad(0)->GetMouseY()/2.0f);
		Beta += DEGTORAD(CPad::GetPad(0)->GetMouseX()/2.0f);
	}

	LookAhead(this, TargetCoors);

	LimitAlpha(this);

	UpdateSpeed(Speed);


	UpdatePanSpeedX(PanSpeedX);


	UpdatePanSpeedY(PanSpeedY);


	Front = TargetCoors - Source;
	Front.Normalise();
	Source = Source + Front*Speed;

	Up = CVector{ 0.0f, 0.0f, 1.0f };
	CVector Right = CrossProduct(Front, Up);
	Up = CrossProduct(Right, Front);
	Source = Source + Up*PanSpeedY + Right*PanSpeedX;

	StayAboveBottom(this);

	if(CPad::GetPad(1)->GetRightShoulder2JustDown() || KEYJUSTDOWN(rsENTER)){
		TeleportPlayerTo(Source);
	}

	StayInsideSectors(this);
	GetVectorsReadyForRW();

#ifdef FIX_BUGS
	CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_CAMERA);
#else
	CPad::GetPad(0)->DisablePlayerControls = PLAYERCONTROL_CAMERA;
#endif

	if(CPad::GetPad(1)->GetLeftShockJustDown() && gbBigWhiteDebugLightSwitchedOn)
		CShadows::StoreShadowToBeRendered(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &Source,
			12.0f, 0.0f, 0.0f, -12.0f,
			128, 128, 128, 128, 1000.0f, false, 1.0f);

	WriteWhereCamLooks(this);
}
#else
void
CCam::Process_Debug(const CVector&, float, float, float)
{
	static float Speed = 0.0f;
	CVector TargetCoors;

	RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);
	FOV = DefaultFOV;
	Alpha += DEGTORAD(CPad::GetPad(1)->GetLeftStickY()) / 50.0f;
	Beta  += DEGTORAD(CPad::GetPad(1)->GetLeftStickX()*1.5f) / 19.0f;

	TargetCoors.x = Source.x + Cos(Alpha) * Sin(Beta) * 7.0f;
	TargetCoors.y = Source.y + Cos(Alpha) * Cos(Beta) * 7.0f;
	TargetCoors.z = Source.z + Sin(Alpha) * 3.0f;

	if(Alpha > DEGTORAD(89.5f)) Alpha = DEGTORAD(89.5f);
	else if(Alpha < DEGTORAD(-89.5f)) Alpha = DEGTORAD(-89.5f);

#ifdef GTA_PC_CONTROLS
	if(CPad::GetPad(1)->GetSquare() || CPad::GetPad(1)->GetLeftMouse())
		Speed += 0.1f;
	else if(CPad::GetPad(1)->GetCross() || CPad::GetPad(1)->GetRightMouse())
		Speed -= 0.1f;
#else
	if(CPad::GetPad(1)->GetSquare())
		Speed += 0.1f;
	else if(CPad::GetPad(1)->GetCross())
		Speed -= 0.1f;
#endif
	else
		Speed = 0.0f;
	if(Speed > 70.0f) Speed = 70.0f;
	if(Speed < -70.0f) Speed = -70.0f;

	Front = TargetCoors - Source;
	Front.Normalise();
	Source = Source + Front*Speed;

	if(Source.z < -450.0f)
		Source.z = -450.0f;

	if(CPad::GetPad(1)->GetRightShoulder2JustDown()){
		if(FindPlayerVehicle())
			FindPlayerVehicle()->Teleport(Source);
		else
			CWorld::Players[CWorld::PlayerInFocus].m_pPed->SetPosition(Source);
	}

	// stay inside sectors
	while(CWorld::GetSectorX(Source.x) > NUMSECTORS_X-5.0f)
		Source.x -= 1.0f;
	while(CWorld::GetSectorX(Source.x) < 5.0f)
		Source.x += 1.0f;
	while(CWorld::GetSectorY(Source.y) > NUMSECTORS_X-5.0f)
		Source.y -= 1.0f;
	while(CWorld::GetSectorY(Source.y) < 5.0f)
		Source.y += 1.0f;
	GetVectorsReadyForRW();

	if(CPad::GetPad(1)->GetLeftShockJustDown() && gbBigWhiteDebugLightSwitchedOn)
		CShadows::StoreShadowToBeRendered(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &Source,
			12.0f, 0.0f, 0.0f, -12.0f,
			128, 128, 128, 128, 1000.0f, false, 1.0f);

	if(CHud::m_Wants_To_Draw_Hud){
		char str[256];
		sprintf(str, "CamX: %f CamY: %f  CamZ:  %f", Source.x, Source.y, Source.z);
		sprintf(str, "Frontx: %f, Fronty: %f, Frontz: %f ", Front.x, Front.y, Front.z);
		sprintf(str, "Look@: %f, Look@: %f, Look@: %f ", Front.x + Source.x, Front.y + Source.y, Front.z + Source.z);
	}
}
#endif
