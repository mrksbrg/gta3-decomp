#include "common.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Train.h"
#include "Automobile.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "General.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "World.h"
#include "Garages.h"
#include "Replay.h"
#include "CutsceneMgr.h"
#include "Renderer.h"
#include "MBlur.h"
#include "Text.h"
#include "Hud.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Frontend.h"
#include "SceneEdit.h"
#include "Pools.h"
#include "Debug.h"
#include "GenericGameStorage.h"
#include "MemoryCard.h"
#include "Camera.h"

void
CCamera::SetWideScreenOn(void)
{
	m_WideScreenOn = true;
}

void
CCamera::SetWideScreenOff(void)
{
	m_bWantsToSwitchWidescreenOff = m_WideScreenOn;
}

void
CCamera::ProcessWideScreenOn(void)
{
	if(m_bWantsToSwitchWidescreenOff){
		m_bWantsToSwitchWidescreenOff = false;
		m_WideScreenOn = false;
		m_ScreenReductionPercentage = 0.0f;
		m_fFOV_Wide_Screen = 0.0f;
		m_fWideScreenReductionAmount = 0.0f;
	}else{
		m_fFOV_Wide_Screen = 0.3f*Cams[ActiveCam].FOV;
		m_fWideScreenReductionAmount = 1.0f;
		m_ScreenReductionPercentage = 30.0f;
	}
}

void
CCamera::DrawBordersForWideScreen(void)
{
	if(m_BlurType == MOTION_BLUR_NONE || m_BlurType == MOTION_BLUR_LIGHT_SCENE)
		SetMotionBlurAlpha(80);

	CSprite2d::DrawRect(
#ifdef FIX_BUGS
		CRect(0.0f, (SCREEN_HEIGHT/2) * m_ScreenReductionPercentage/100.0f - SCREEN_SCALE_Y(8.0f),
#else
		CRect(0.0f, (SCREEN_HEIGHT/2) * m_ScreenReductionPercentage/100.0f - 8.0f,
#endif
		      SCREEN_WIDTH, 0.0f),
		CRGBA(0, 0, 0, 255));

	CSprite2d::DrawRect(
		CRect(0.0f, SCREEN_HEIGHT,
#ifdef FIX_BUGS
		      SCREEN_WIDTH, SCREEN_HEIGHT - (SCREEN_HEIGHT/2) * m_ScreenReductionPercentage/100.0f - SCREEN_SCALE_Y(8.0f)),
#else
		      SCREEN_WIDTH, SCREEN_HEIGHT - (SCREEN_HEIGHT/2) * m_ScreenReductionPercentage/100.0f - 8.0f),
#endif
		CRGBA(0, 0, 0, 255));
}

static void
FadeIn(CCamera *camera, float fade)
{
	if(camera->m_fTimeToFadeOut != 0.0f){
		camera->m_fFLOATingFade = 255.0f - 255.0f*fade/camera->m_fTimeToFadeOut;
		if(camera->m_fFLOATingFade <= 0.0f){
			camera->m_bFading = false;
			CDraw::FadeValue = 0;
			camera->m_fFLOATingFade = 0.0f;
		}
	}else{
		camera->m_bFading = false;
		CDraw::FadeValue = 0;
		camera->m_fFLOATingFade = 0.0f;
	}
}

static void
UpdateFade(CCamera *camera, float fade)
{
	if(camera->m_iFadingDirection == FADE_IN){
		FadeIn(camera, fade);
	}else if(camera->m_iFadingDirection == FADE_OUT){
		if(camera->m_fTimeToFadeOut != 0.0f){
			camera->m_fFLOATingFade = 255.0f*fade/camera->m_fTimeToFadeOut;
			if(camera->m_fFLOATingFade >= 255.0f){
				camera->m_bFading = false;
				CDraw::FadeValue = 255;
				camera->m_fFLOATingFade = 255.0f;
			}
		}else{
			camera->m_bFading = false;
			CDraw::FadeValue = 255;
			camera->m_fFLOATingFade = 255.0f;
		}
	}
	CDraw::FadeValue = camera->m_fFLOATingFade;
}

void
CCamera::ProcessFade(void)
{
	float fade = (CTimer::GetTimeInMilliseconds() - m_uiFadeTimeStarted)/1000.0f;
	// Why even set CDraw::FadeValue if m_fFLOATingFade sets it anyway?
	if(m_bFading){
		UpdateFade(this, fade);
	}
}

static void
SetMusicFadeVolume(CCamera *camera)
{
	if(camera->m_fFLOATingFadeMusic > 255.0f){
		camera->m_bMusicFading = false;
		camera->m_fFLOATingFadeMusic = 255.0f;
		DMAudio.SetEffectsFadeVol(0);
		DMAudio.SetMusicFadeVol(0);
	}else{
		DMAudio.SetEffectsFadeVol(127 - camera->m_fFLOATingFadeMusic/255.0f * 127);
		DMAudio.SetMusicFadeVol(127 - camera->m_fFLOATingFadeMusic/255.0f * 127);
	}
}

static void
SetFadeOutOfMusic(CCamera *camera, float fade)
{
#ifdef PS2_MENU
	if(camera->m_bMoveCamToAvoidGeom || TheMemoryCard.StillToFadeOut){
#else
	if(camera->m_bMoveCamToAvoidGeom || StillToFadeOut){
#endif
		camera->m_fFLOATingFadeMusic = 256.0f;
		camera->m_bMoveCamToAvoidGeom = false;
	}else
		camera->m_fFLOATingFadeMusic = 255.0f*fade/camera->m_fTimeToFadeMusic;
}

static void
EnsureFadeTime(CCamera *camera)
{
	if(camera->m_fTimeToFadeMusic == 0.0f)
		camera->m_fTimeToFadeMusic = 1.0f;
}

void
CCamera::ProcessMusicFade(void)
{
	float fade = (CTimer::GetTimeInMilliseconds() - m_uiFadeTimeStartedMusic)/1000.0f;
	if(m_bMusicFading){
		if(m_iMusicFadingDirection == FADE_IN){
			EnsureFadeTime(this);

			m_fFLOATingFadeMusic = 255.0f*fade/m_fTimeToFadeMusic;
			if(m_fFLOATingFadeMusic > 255.0f){
				m_bMusicFading = false;
				m_fFLOATingFadeMusic = 0.0f;
				DMAudio.SetEffectsFadeVol(127);
				DMAudio.SetMusicFadeVol(127);
			}else{
				DMAudio.SetEffectsFadeVol(m_fFLOATingFadeMusic/255.0f * 127);
				DMAudio.SetMusicFadeVol(m_fFLOATingFadeMusic/255.0f * 127);
			}
		}else if(m_iMusicFadingDirection == FADE_OUT){
			EnsureFadeTime(this);

			SetFadeOutOfMusic(this, fade);

			SetMusicFadeVolume(this);
		}
	}
}

void
CCamera::Fade(float timeout, int16 direction)
{
	m_bFading = true;
	m_iFadingDirection = direction;
	m_fTimeToFadeOut = timeout;
	m_uiFadeTimeStarted = CTimer::GetTimeInMilliseconds();
	if(!m_bIgnoreFadingStuffForMusic){
		m_bMusicFading = true;
		m_iMusicFadingDirection = direction;
		m_fTimeToFadeMusic = timeout;
		m_uiFadeTimeStartedMusic = CTimer::GetTimeInMilliseconds();
// Not on PS2
		if(!m_bUnknown && m_iMusicFadingDirection == FADE_OUT){
			unknown++;
			if(unknown >= 2){
				m_bUnknown = true;
				unknown = 0;
			}else
				m_bMoveCamToAvoidGeom = true;
		}
	}
}

void
CCamera::SetFadeColour(uint8 r, uint8 g, uint8 b)
{
	m_FadeTargetIsSplashScreen = r == 0 && g == 0 && b == 0;
	CDraw::FadeRed = r;
	CDraw::FadeGreen = g;
	CDraw::FadeBlue = b;
}

bool
CCamera::GetFading(void)
{
	return m_bFading;
}

int
CCamera::GetFadingDirection(void)
{
	if(m_bFading)
		return m_iFadingDirection == FADE_IN ? FADE_IN : FADE_OUT;
	else
		return FADE_NONE;
}

int
CCamera::GetScreenFadeStatus(void)
{
	if(m_fFLOATingFade == 0.0f)
		return FADE_0;
	if(m_fFLOATingFade == 255.0f)
		return FADE_2;
	return FADE_1;
}

void
CCamera::RenderMotionBlur(void)
{
	if(m_BlurType == 0)
		return;

	CMBlur::MotionBlurRender(m_pRwCamera,
		{ (uint32)m_BlurRed, (uint32)m_BlurGreen, (uint32)m_BlurBlue,
		(uint32)m_motionBlur }, m_BlurType, m_imotionBlurAddAlpha);
}

void
CCamera::SetMotionBlur(const CMotionBlurColour &colour, int type)
{
	m_BlurRed = colour.r;
	m_BlurGreen = colour.g;
	m_BlurBlue = colour.b;
	m_motionBlur = colour.a;
	m_BlurType = type;
}

void
CCamera::SetMotionBlurAlpha(int a)
{
	m_imotionBlurAddAlpha = a;
}
