#include "common.h"

#include "SceneEdit.h"

#ifdef GTA_SCENE_EDIT
#include "Automobile.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "FileMgr.h"
#include "Font.h"
#include "ModelIndices.h"
#include "ModelInfo.h"
#include "Pad.h"
#include "Ped.h"
#include "Population.h"
#include "Text.h"
#include "Timecycle.h"
#include "Streaming.h"
#include "Vehicle.h"
#include "WeaponInfo.h"
#include "World.h"
#include "SceneEditHelpers.h"

static void
ChoosePreviousCommand(void)
{
	if (--CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_DO_NOTHING)
		CSceneEdit::m_nCurrentCommand = CSceneEdit::MOVIE_END;
}

void
ChooseCommand(void)
{
	if (CPad::GetPad(1)->GetDPadUpJustDown()) {
		ChoosePreviousCommand();
	}
	if (CPad::GetPad(1)->GetDPadDownJustDown()) {
		if (++CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_TOTAL_COMMANDS)
			CSceneEdit::m_nCurrentCommand = CSceneEdit::MOVIE_NEW_ACTOR;
	}
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		if (CSceneEdit::m_nCurrentCommand != CSceneEdit::MOVIE_DO_NOTHING)
			CSceneEdit::m_bCommandActive = true;
	}
}
#endif
