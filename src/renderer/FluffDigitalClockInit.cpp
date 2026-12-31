#include "common.h"
#include "main.h"

#include "Entity.h"
#include "Fluff.h"
#include "Camera.h"
#include "Sprite.h"
#include "Coronas.h"
#include "General.h"
#include "Timer.h"
#include "Clock.h"
#include "maths.h"

// ---------- CDigitalClock ----------
void CDigitalClock::Init(CVector position, const CClockLook &look)
{
	m_bVisible      = false;
	m_Position      = position;
	m_Size.x        = look.sizeX;
	m_Size.y        = look.sizeY;
	m_Size.z        = 0.0f;
	m_uRed          = look.red;
	m_uGreen        = look.green;
	m_uBlue         = look.blue;
	m_fDrawDistance = look.drawDistance;
	m_fScale        = look.scale;
}
