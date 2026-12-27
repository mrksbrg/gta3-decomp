#pragma once

struct HeadLightView
{
	float behindness;
	float camDist;
	float angle;
	bool alarmOff;
};

void MoveHeadLights(CAutomobile *car, const CVector &lightL, const CVector &lightR, float angle);
void ShowHeadLightsFromAhead(CAutomobile *car, const CVector &lightL, const CVector &lightR, const HeadLightView &view);
void ShineHeadlights(CAutomobile *car, const CVector &lightL, const CVector &lightR);
void CastLightsOnRoad(CAutomobile *car, const CVector &headLightPos, const CVector &tailLightPos);
void LightWayOfPlayer(CAutomobile *car);
bool LightsWayOfPlayer(CAutomobile *car, bool alarmOff);
