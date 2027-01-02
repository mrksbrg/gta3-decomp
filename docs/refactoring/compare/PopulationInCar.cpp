// The old and the new AddPedInCar side by side: every model of car, chances of the game by a row of answers, and every call and the ped that comes out compared
// drawn: src/peds/PopulationInCar.cpp a8da82ee6 5070ea4d2
// missed: PopulationInCar.cpp:329 `break;` -> `nothing` break;, the last case of the switch
// missed: CPopulation::AddPedInCar: `;` for `break;` in `break;`, the last case of the switch
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
enum{MI_MALE01=7,MI_TAXI_D=8,MI_TAXI=20,MI_CABBIE,MI_BORGNINE,MI_FIRETRUCK,MI_AMBULAN,MI_FBICAR,MI_POLICE,MI_ENFORCER,MI_RHINO,MI_BARRACKS,NUM_GANGS=9,COP_STREET=0,COP_FBI,COP_SWAT,COP_ARMY,WEAPONTYPE_COLT45=2,VEHICLE_TYPE_BIKE=5,ASSOCGRP_STD=0,ANIM_STD_CAR_SIT=33};
enum ePedType{PEDTYPE_PLAYER1,PEDTYPE_CIVMALE=4,PEDTYPE_COP=6,PEDTYPE_GANG1,PEDTYPE_EMERGENCY=16,PEDTYPE_FIREMAN};
uint32 ans;uint32 A(uint32 n){ans=ans*1103515245+12345;return (ans>>12)%n;}
struct CVector{float x;};CVector FindPlayerCoors(){L(1);return{1};}struct CZoneInfo{int pedGroup;int rest[9];};struct CTheZones{static void GetZoneInfoForTimeOfDay(CVector*,CZoneInfo*z){L(2);z->pedGroup=A(9);}};struct CGeneral{static bool GetRandomTrueFalse(){L(3);return A(2);}};
struct Gang{int m_nVehicleMI;}gangs[NUM_GANGS];struct CGangs{static Gang*GetGangInfo(int i){return&gangs[i];}};
struct CBaseModelInfo{int m_pedType,m_carsCanDrive,m_vehicleClass;bool obj;void*GetRwObject(){L(4);return obj?this:nil;}}models[64];typedef CBaseModelInfo CPedModelInfo,CVehicleModelInfo;struct CModelInfo{static CBaseModelInfo*GetModelInfo(int i){L(5);L(i);return&models[i];}};
struct Weapon_{int m_eWeaponType;};struct WInfo{int m_nModelId;};struct CWeaponInfo{static WInfo*GetWeaponInfo(int t){L(6);L(t);static WInfo w;w.m_nModelId=t+70;return&w;}};
struct CVehicle{int m_vehType,model,m_bikeSitAnimation,anim;CVector p;int GetModelIndex(){return model;}int GetDriverAnim(){L(7);return anim;}const CVector&GetPosition(){return p;}};typedef CVehicle CBike;
struct CPed{bool bUsesCollision;void*m_pVehicleAnim;Weapon_ w;void SetCurrentWeapon(int t){L(8);L(t);w.m_eWeaponType=t;}void RemoveWeaponModel(int i){L(9);L(i);}Weapon_*GetWeapon(){return&w;}int GetClump(){return 3;}void StopNonPartialAnims(){L(10);}}thePed;
struct CAnimManager{static void*BlendAnimation(int c,int g,int a,float d){L(11);L(c);L(g);L(a);F(d);return&thePed;}};
namespace Old {
struct CPopulation{static int ChooseGangOccupation(int g){L(20);L(g);return 30+A(9);}static int ChooseCivilianOccupation(int g){L(21);L(g);return A(6)?40+(int)A(20):-1;}static CPed*AddPed(ePedType t,uint32 m,const CVector&p){L(22);L(t);L(m);F(p.x);thePed={true,nil,{0}};return&thePed;}static CPed*AddPedInCar(CVehicle*);};

static void
ChooseCivilianForCar(CVehicleModelInfo *carModelInfo, int defaultModel, const CZoneInfo &zoneInfo, int &preferredModel)
{
	int i = 15;
	for(; i >= 0; i--) {
		// Should return random model each time
		preferredModel = CPopulation::ChooseCivilianOccupation(zoneInfo.pedGroup);
		if (preferredModel == -1)
			preferredModel = defaultModel;

		if (((CPedModelInfo*)CModelInfo::GetModelInfo(preferredModel))->m_carsCanDrive & (1 << carModelInfo->m_vehicleClass))
			break;
	}
	if (i == -1)
		preferredModel = defaultModel;
}

static bool
IsModelMissing(bool imSureThatModelIsLoaded, int model)
{
	return !imSureThatModelIsLoaded && !((CPedModelInfo*)CModelInfo::GetModelInfo(model))->GetRwObject();
}

static void
ArmUnlessCop(CPed *newPed, int pedType)
{
	// what??
	if (pedType != PEDTYPE_COP) {
		newPed->SetCurrentWeapon(WEAPONTYPE_COLT45);
		newPed->RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(newPed->GetWeapon()->m_eWeaponType)->m_nModelId);
	}
}

static void
FindGangOfCar(CVehicle *car, int &gangOfPed)
{
	while (gangOfPed < NUM_GANGS && CGangs::GetGangInfo(gangOfPed)->m_nVehicleMI != car->GetModelIndex())
		gangOfPed++;
}

static void
SitInCar(CPed *newPed, CVehicle *car)
{
	// Miami leftover
	if (car->m_vehType == VEHICLE_TYPE_BIKE) {
		newPed->m_pVehicleAnim = CAnimManager::BlendAnimation(newPed->GetClump(), ASSOCGRP_STD, ((CBike*)car)->m_bikeSitAnimation, 100.0f);
	} else 

	// FIX: Make peds comfortable while driving car/boat
#ifdef FIX_BUGS
	{
		newPed->m_pVehicleAnim = CAnimManager::BlendAnimation(newPed->GetClump(), ASSOCGRP_STD, car->GetDriverAnim(), 100.0f);
	}
#else
	{
		newPed->m_pVehicleAnim = CAnimManager::BlendAnimation(newPed->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
	}
#endif
}

struct DriverOfCar
{
	int16 carModel;
	int32 preferredModel;
	int32 pedType;
};

static const DriverOfCar DriversOfServiceCars[] = {
	{ MI_FIRETRUCK, 0, PEDTYPE_FIREMAN },
	{ MI_AMBULAN, 0, PEDTYPE_EMERGENCY },
	{ MI_FBICAR, COP_FBI, PEDTYPE_COP },
	{ MI_POLICE, COP_STREET, PEDTYPE_COP },
	{ MI_ENFORCER, COP_SWAT, PEDTYPE_COP },
	{ MI_RHINO, COP_ARMY, PEDTYPE_COP },
	{ MI_BARRACKS, COP_ARMY, PEDTYPE_COP },
};

static const DriverOfCar*
FindDriverOfServiceCar(int16 carModel)
{
	for (const DriverOfCar &row : DriversOfServiceCars)
		if (row.carModel == carModel)
			return &row;
	return nil;
}

CPed*
CPopulation::AddPedInCar(CVehicle* car)
{
	int defaultModel = MI_MALE01;
	bool imSureThatModelIsLoaded = true;
	CVector coors = FindPlayerCoors();
	CZoneInfo zoneInfo;
	int pedType;

	// May be eCopType, model index or non-sense(for medic), AddPed knows that by looking to ped type.
	int preferredModel;
	int16 carModel;

	CTheZones::GetZoneInfoForTimeOfDay(&coors, &zoneInfo);
	carModel = car->GetModelIndex();
	const DriverOfCar *driver = FindDriverOfServiceCar(carModel);
	if (driver != nil) {
		preferredModel = driver->preferredModel;
		pedType = driver->pedType;
	} else switch (carModel) {
		case MI_TAXI:
		case MI_CABBIE:
		case MI_BORGNINE:
			if (CGeneral::GetRandomTrueFalse()) {
				pedType = PEDTYPE_CIVMALE;
				preferredModel = MI_TAXI_D;
				break;
			}
			defaultModel = MI_TAXI_D;

			// fall through
		default:
			int gangOfPed = 0;
			imSureThatModelIsLoaded = false;

			FindGangOfCar(car, gangOfPed);

			if (gangOfPed < NUM_GANGS) {
				pedType = gangOfPed + PEDTYPE_GANG1;
				preferredModel = ChooseGangOccupation(gangOfPed);
			} else if (gangOfPed == NUM_GANGS) {
			    CVehicleModelInfo *carModelInfo = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(car->GetModelIndex()));
				ChooseCivilianForCar(carModelInfo, defaultModel, zoneInfo, preferredModel);

				pedType = ((CPedModelInfo*)CModelInfo::GetModelInfo(preferredModel))->m_pedType;
			}
			break;
	}
	if (IsModelMissing(imSureThatModelIsLoaded, preferredModel)) {
		preferredModel = defaultModel;
		pedType = ((CPedModelInfo*)CModelInfo::GetModelInfo(defaultModel))->m_pedType;
	}

	CPed *newPed = CPopulation::AddPed((ePedType)pedType, preferredModel, car->GetPosition());
	newPed->bUsesCollision = false;

	ArmUnlessCop(newPed, pedType);
	
	SitInCar(newPed, car);
	
	newPed->StopNonPartialAnims();
	return newPed;
}
}
namespace New {
struct CPopulation{static int ChooseGangOccupation(int g){L(20);L(g);return 30+A(9);}static int ChooseCivilianOccupation(int g){L(21);L(g);return A(6)?40+(int)A(20):-1;}static CPed*AddPed(ePedType t,uint32 m,const CVector&p){L(22);L(t);L(m);F(p.x);thePed={true,nil,{0}};return&thePed;}static CPed*AddPedInCar(CVehicle*);};
// NEW CODE: above stand the stand-ins, below the words of the draft

static void
ChooseCivilianForCar(CVehicleModelInfo *carModelInfo, int defaultModel, const CZoneInfo &zoneInfo, int &preferredModel)
{
	int i = 15;
	for(; i >= 0; i--) {
		// Should return random model each time
		preferredModel = CPopulation::ChooseCivilianOccupation(zoneInfo.pedGroup);
		if (preferredModel == -1)
			preferredModel = defaultModel;

		if (((CPedModelInfo*)CModelInfo::GetModelInfo(preferredModel))->m_carsCanDrive & (1 << carModelInfo->m_vehicleClass))
			break;
	}
	if (i == -1)
		preferredModel = defaultModel;
}

static bool
IsModelMissing(bool imSureThatModelIsLoaded, int model)
{
	return !imSureThatModelIsLoaded && !((CPedModelInfo*)CModelInfo::GetModelInfo(model))->GetRwObject();
}

static void
ArmUnlessCop(CPed *newPed, int pedType)
{
	// what??
	if (pedType != PEDTYPE_COP) {
		newPed->SetCurrentWeapon(WEAPONTYPE_COLT45);
		newPed->RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(newPed->GetWeapon()->m_eWeaponType)->m_nModelId);
	}
}

static void
FindGangOfCar(CVehicle *car, int &gangOfPed)
{
	while (gangOfPed < NUM_GANGS && CGangs::GetGangInfo(gangOfPed)->m_nVehicleMI != car->GetModelIndex())
		gangOfPed++;
}

static void
SitInCar(CPed *newPed, CVehicle *car)
{
	// Miami leftover
	if (car->m_vehType == VEHICLE_TYPE_BIKE) {
		newPed->m_pVehicleAnim = CAnimManager::BlendAnimation(newPed->GetClump(), ASSOCGRP_STD, ((CBike*)car)->m_bikeSitAnimation, 100.0f);
	} else 

	// FIX: Make peds comfortable while driving car/boat
#ifdef FIX_BUGS
	{
		newPed->m_pVehicleAnim = CAnimManager::BlendAnimation(newPed->GetClump(), ASSOCGRP_STD, car->GetDriverAnim(), 100.0f);
	}
#else
	{
		newPed->m_pVehicleAnim = CAnimManager::BlendAnimation(newPed->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
	}
#endif
}

struct DriverOfCar
{
	int16 carModel;
	int32 preferredModel;
	int32 pedType;
};

static const DriverOfCar DriversOfServiceCars[] = {
	{ MI_FIRETRUCK, 0, PEDTYPE_FIREMAN },
	{ MI_AMBULAN, 0, PEDTYPE_EMERGENCY },
	{ MI_FBICAR, COP_FBI, PEDTYPE_COP },
	{ MI_POLICE, COP_STREET, PEDTYPE_COP },
	{ MI_ENFORCER, COP_SWAT, PEDTYPE_COP },
	{ MI_RHINO, COP_ARMY, PEDTYPE_COP },
	{ MI_BARRACKS, COP_ARMY, PEDTYPE_COP },
};

static const DriverOfCar*
FindDriverOfServiceCar(int16 carModel)
{
	for (const DriverOfCar &row : DriversOfServiceCars)
		if (row.carModel == carModel)
			return &row;
	return nil;
}

// The model for when no other fits, and the zone where the car is
struct SearchForOccupant
{
	int defaultModel;
	CZoneInfo *zoneInfo;
};

static void
ChooseGangMemberOrCivilian(CVehicle *car, const SearchForOccupant &search, int &preferredModel, int &pedType)
{
	int gangOfPed = 0;

	FindGangOfCar(car, gangOfPed);

	if (gangOfPed < NUM_GANGS) {
		pedType = gangOfPed + PEDTYPE_GANG1;
		preferredModel = CPopulation::ChooseGangOccupation(gangOfPed);
	} else if (gangOfPed == NUM_GANGS) {
	    CVehicleModelInfo *carModelInfo = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(car->GetModelIndex()));
		ChooseCivilianForCar(carModelInfo, search.defaultModel, *search.zoneInfo, preferredModel);

		pedType = ((CPedModelInfo*)CModelInfo::GetModelInfo(preferredModel))->m_pedType;
	}
}

CPed*
CPopulation::AddPedInCar(CVehicle* car)
{
	int defaultModel = MI_MALE01;
	bool imSureThatModelIsLoaded = true;
	CVector coors = FindPlayerCoors();
	CZoneInfo zoneInfo;
	int pedType;

	// May be eCopType, model index or non-sense(for medic), AddPed knows that by looking to ped type.
	int preferredModel;
	int16 carModel;

	CTheZones::GetZoneInfoForTimeOfDay(&coors, &zoneInfo);
	carModel = car->GetModelIndex();
	const DriverOfCar *driver = FindDriverOfServiceCar(carModel);
	if (driver != nil) {
		preferredModel = driver->preferredModel;
		pedType = driver->pedType;
	} else switch (carModel) {
		case MI_TAXI:
		case MI_CABBIE:
		case MI_BORGNINE:
			if (CGeneral::GetRandomTrueFalse()) {
				pedType = PEDTYPE_CIVMALE;
				preferredModel = MI_TAXI_D;
				break;
			}
			defaultModel = MI_TAXI_D;

			// fall through
		default:
			imSureThatModelIsLoaded = false;
			ChooseGangMemberOrCivilian(car, { defaultModel, &zoneInfo }, preferredModel, pedType);
			break;
	}
	if (IsModelMissing(imSureThatModelIsLoaded, preferredModel)) {
		preferredModel = defaultModel;
		pedType = ((CPedModelInfo*)CModelInfo::GetModelInfo(defaultModel))->m_pedType;
	}

	CPed *newPed = CPopulation::AddPed((ePedType)pedType, preferredModel, car->GetPosition());
	newPed->bUsesCollision = false;

	ArmUnlessCop(newPed, pedType);
	
	SitInCar(newPed, car);
	
	newPed->StopNonPartialAnims();
	return newPed;
}
}
// END OF NEW
int main(){const int n=1000000;std::vector<uint32>a,b;for(int k=0;k<n;k++){for(Gang&g:gangs)g.m_nVehicleMI=10+R(25);int hard=R(3);for(CBaseModelInfo&m:models){m.m_pedType=R(20);m.m_carsCanDrive=hard?R(2048):0;if(hard)m.m_carsCanDrive&=R(2048);m.m_vehicleClass=R(11);m.obj=R(3);}CVehicle v={(int)R(3)?0:5,10+(int)R(25),(int)R(99),(int)R(99),{2}};uint32 s=R(1<<20);
 for(int i=0;i<2;i++){std::vector<uint32>&l=i?b:a;l.clear();lg=&l;ans=s;CPed*p=i?New::CPopulation::AddPedInCar(&v):Old::CPopulation::AddPedInCar(&v);L(p==&thePed);L(p->bUsesCollision);L(p->m_pVehicleAnim!=nil);L(p->w.m_eWeaponType);L(ans);}
 if(a!=b){printf("differs at car %d\n",k);return 1;}}printf("same: %d cars\n",n);}
