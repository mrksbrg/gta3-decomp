#pragma once

struct CarSituation
{
	CColModel *colModel;
	bool strongGrip1;
	bool strongGrip2;
};

void MoveCarByPhysics(CAutomobile *car, float &brake, const CarSituation &situation);
