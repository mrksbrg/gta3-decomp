#include "common.h"

#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Rubbish.h"
#include "Particle.h"
#include "World.h"
#include "SurfaceTable.h"
#include "HandlingMgr.h"
#include "Record.h"
#include "Remote.h"
#include "Population.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Garages.h"
#include "Ped.h"
#include "Automobile.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "CarUpdateHelpers.h"
#include "CarUpdateParts.h"

static void
TurnBackFromHighX(CAutomobile *car)
{
	float heading;

	if(car->m_vecMoveSpeed.x > 0.0f)
		car->m_vecMoveSpeed.x *= -1.0f;
	heading = car->GetForward().Heading();
	if(heading > 0.0f)	// going west
		car->SetHeading(-heading);
}

void
TurnAroundAtEdgeX(CAutomobile *car)
{
	float heading;
	if(car->GetPosition().x > 1900.0f){
		TurnBackFromHighX(car);
	}else if(car->GetPosition().x < -1900.0f){
		if(car->m_vecMoveSpeed.x < 0.0f)
			car->m_vecMoveSpeed.x *= -1.0f;
		heading = car->GetForward().Heading();
		if(heading < 0.0f)	// going east
			car->SetHeading(-heading);
	}
}

static void
TurnBackFromHighY(CAutomobile *car)
{
	float heading;

	if(car->m_vecMoveSpeed.y > 0.0f)
		car->m_vecMoveSpeed.y *= -1.0f;
	heading = car->GetForward().Heading();
	if(heading < HALFPI && heading > 0.0f)
		car->SetHeading(PI-heading);
	else if(heading > -HALFPI && heading < 0.0f)
		car->SetHeading(-PI-heading);
}

void
TurnAroundAtEdgeY(CAutomobile *car)
{
	float heading;
	if(car->GetPosition().y > 1900.0f){
		TurnBackFromHighY(car);
	}else if(car->GetPosition().y < -1900.0f){
		if(car->m_vecMoveSpeed.y < 0.0f)
			car->m_vecMoveSpeed.y *= -1.0f;
		heading = car->GetForward().Heading();
		if(heading > HALFPI)
			car->SetHeading(PI-heading);
		else if(heading < -HALFPI)
			car->SetHeading(-PI-heading);
	}
}
