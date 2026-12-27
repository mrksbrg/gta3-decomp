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

extern uint8 ScrollCharSet[59][5];

char String_DigitalClock[] = "12:34";


static void
ShowTemperature()
{
	// they didn't use rad2deg here because of 3.14
	int temperature = 13.0f - 6.0f * Cos((CClock::GetMinutes() + 60.0f * CClock::GetHours()) / (4.0f * 180.0f / 3.14f) - 1.0f);
	String_DigitalClock[0] = '0' + temperature / 10;
	if (String_DigitalClock[0] == '0')
		String_DigitalClock[0] = ' ';
	String_DigitalClock[1] = '0' + temperature % 10;
	String_DigitalClock[2] = ' ';
	String_DigitalClock[3] = '@';
	String_DigitalClock[4] = 'C';
}

static void
ShowTime()
{
	String_DigitalClock[0] = '0' + CClock::GetHours() / 10;
	String_DigitalClock[1] = '0' + CClock::GetHours() % 10;
	String_DigitalClock[2] = CTimer::GetTimeInMilliseconds() & 0x200 ? ':' : ' ';
	String_DigitalClock[3] = '0' + CClock::GetMinutes() / 10;
	String_DigitalClock[4] = '0' + CClock::GetMinutes() % 10;
}

const char* FindDigitalClockMessage()
{
	if (((CTimer::GetTimeInMilliseconds() >> 10) & 7) < 6)
	{
		ShowTime();
	}
	else
	{
		ShowTemperature();
	}
	return String_DigitalClock;
}

// ---------- CDigitalClock ----------
void CDigitalClock::Init(CVector position, float sizeX, float sizeY, uint8 red, uint8 green, uint8 blue, float drawDistance, float scale)
{
	m_bVisible      = false;
	m_Position      = position;
	m_Size.x        = sizeX;
	m_Size.y        = sizeY;
	m_Size.z        = 0.0f;
	m_uRed          = red;
	m_uGreen        = green;
	m_uBlue         = blue;
	m_fDrawDistance = drawDistance;
	m_fScale        = scale;
}

void CDigitalClock::Update()
{
	float distanceFromCamera = (TheCamera.GetPosition() - m_Position).Magnitude();
	if (distanceFromCamera < m_fDrawDistance)
	{
		m_bVisible = true;
		if (distanceFromCamera < 0.75f * m_fDrawDistance)
			m_fIntensity = 1.0f;
		else
			m_fIntensity = 1.0f - (distanceFromCamera - 0.75f * m_fDrawDistance) * 4.0f / m_fDrawDistance;
	}
	else
		m_bVisible = false;
}

void CDigitalClock::Render()
{
	if (TheCamera.IsSphereVisible(m_Position, 5.0f * m_fScale))
	{
		CSprite::InitSpriteBuffer();

		// Simulate flicker
		float currentIntensity = m_fIntensity * CGeneral::GetRandomNumberInRange(0x300, 0x400) / 1024.0f;

		uint8 r = currentIntensity * m_uRed;
		uint8 g = currentIntensity * m_uGreen;
		uint8 b = currentIntensity * m_uBlue;

		// Set render states
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      (void*)FALSE);
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
		RwRenderStateSet(rwRENDERSTATESRCBLEND,          (void*)rwBLENDONE);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND,         (void*)rwBLENDONE);
		RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,     (void*)rwFILTERLINEAR);
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER,     RwTextureGetRaster(gpCoronaTexture[0]));
		RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       (void*)TRUE);

		const char* clockMessage = FindDigitalClockMessage();

		CVector coronaCoord, screenCoord;
		float screenW, screenH;
		for (int c = 0; c < 5; ++c) // for each char to be displayed
		{
			for (int i = 0; i < 5; ++i) // for each column of coronas
			{
				for (int j = 0; j < 5; ++j) // for each row of coronas
				{
					if (!(ScrollCharSet[clockMessage[c] - ' '][i] & (1 << j)))
						continue;

					coronaCoord.x = m_Position.x + (8 * c + i) * m_Size.x * m_fScale / 8.0f;
					coronaCoord.y = m_Position.y + (8 * c + i) * m_Size.y * m_fScale / 8.0f;
					coronaCoord.z = m_Position.z + j * m_fScale / 8.0f;

					if (CSprite::CalcScreenCoors(coronaCoord, &screenCoord, &screenW, &screenH, true))
					{
						CSprite::RenderBufferedOneXLUSprite(
							screenCoord.x, screenCoord.y, screenCoord.z,
							screenW * m_fScale * 0.12f,
							screenW * m_fScale * 0.12f,
							r, g, b,
							255,
							1.0f / screenCoord.z,
							255);
					}
				}
			}
		}

		CSprite::FlushSpriteBuffer();
	}
}
