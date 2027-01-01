#include "common.h"
#include "main.h"
#include "World.h"
#include "Boat.h"
#include "PlayerPed.h"
#include "RpAnimBlend.h"
#include "Pad.h"
#include "General.h"
#include "Camera.h"

float
CCam::GetPedBetaAngleForClearView(const CVector &Target, float Dist, float BetaOffset, const CClearViewChecks &checks)
{
	CColPoint point;
	CEntity *ent = nil;
	CVector ToSource;
	float a;

	// This would be so much nicer if we just got the step variable before the loop...R*

	for(a = 0.0f; a <= PI; a += DEGTORAD(5.0f)){
		if(BetaOffset <= 0.0f){
			ToSource = CVector(Cos(Beta + BetaOffset + a), Sin(Beta + BetaOffset + a), 0.0f)*Dist;
			if(!CWorld::ProcessLineOfSight(Target, Target + ToSource,
						{ &point, &ent, checks.buildings, checks.vehicles, checks.peds,
						checks.objects, checks.dummies, true }, true))
				return a;
		}
		if(!(BetaOffset >= 0.0f))
			continue;
		ToSource = CVector(Cos(Beta + BetaOffset - a), Sin(Beta + BetaOffset - a), 0.0f)*Dist;
		if(!CWorld::ProcessLineOfSight(Target, Target + ToSource,
					{ &point, &ent, checks.buildings, checks.vehicles, checks.peds,
					checks.objects, checks.dummies, true }, true))
			return -a;
	}
	return 0.0f;
}
