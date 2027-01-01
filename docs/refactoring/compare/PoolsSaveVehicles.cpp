// The old and the new SaveMissionVehicle side by side: every kind of vehicle, and every byte that is written compared. Try it with each of MISSION_REPLAY, FIX_BUGS, COMPATIBLE_SAVES
// settings: COMPATIBLE_SAVES, FIX_BUGS, MISSION_REPLAY
// drawn: src/core/PoolsSaveVehicles.cpp a8da82ee6 c24edf4b4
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
enum{VEHICLE_TYPE_CAR,VEHICLE_TYPE_BOAT,VEHICLE_TYPE_TRAIN,RANDOM_VEHICLE=1,MISSION_VEHICLE=2};
struct CVehicle{uint32 m_vehType;int16 model;uint8 VehicleCreatedBy;void*pDriver,*pPassengers[8];int data[12];bool IsCar(){return m_vehType==VEHICLE_TYPE_CAR;}bool IsBoat(){return m_vehType==VEHICLE_TYPE_BOAT;}int16 GetModelIndex(){return model;}void Save(uint8*&b){for(int i=0;i<(IsBoat()?5:9);i++)*b++=data[i];}};
struct CAutomobile:CVehicle{int more[9];};struct CBoat:CVehicle{int more[5];};
struct CPools{static int32 GetVehicleRef(CVehicle*v){L(1);return v->data[0]*7;}};
template<class T>void WriteSaveBuf(uint8*&b,const T&v){memcpy(b,&v,sizeof v);b+=sizeof v;} void SkipSaveBuf(uint8*&b,int32 n){b+=n;}
struct Ped{CVehicle*m_pMyVehicle;}ped;struct CWorld{struct P{Ped*m_pPed;};static P Players[1];static int PlayerInFocus;};CWorld::P CWorld::Players[1]={{&ped}};int CWorld::PlayerInFocus=0;int IsQuickSave;
bool HasPassenger(CVehicle*p){bool b=false;for(int j=0;j<ARRAY_SIZE(p->pPassengers);j++)if(p->pPassengers[j])b=true;return b;} bool IsVehicleEmpty(CVehicle*p,bool b){return !p->pDriver&&!b;} bool IsKeptInSave(CVehicle*p,bool b){return p->VehicleCreatedBy==MISSION_VEHICLE||b;} bool IsCarOfQuickSave(CVehicle*p){return CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pMyVehicle==p&&IsQuickSave;}
namespace Old {

static bool
IsCarOrBoat(CVehicle *pVehicle)
{
	return pVehicle->IsCar() || pVehicle->IsBoat();
}

#ifdef COMPATIBLE_SAVES
static void
SaveVehicle(uint8 *&buf, CVehicle *pVehicle)
{
	WriteSaveBuf(buf, pVehicle->m_vehType);
	WriteSaveBuf(buf, pVehicle->GetModelIndex());
	WriteSaveBuf(buf, CPools::GetVehicleRef(pVehicle));
	pVehicle->Save(buf);
}
#endif

static void
SaveMissionVehicle(uint8 *&buf, CVehicle *pVehicle)
{
	bool bHasPassenger = HasPassenger(pVehicle);
#ifdef MISSION_REPLAY
	bool bForceSaving = IsCarOfQuickSave(pVehicle);
#endif
#if defined FIX_BUGS && defined MISSION_REPLAY
	if (IsVehicleEmpty(pVehicle, bHasPassenger) || bForceSaving) {
#else
	if (!pVehicle->pDriver && !bHasPassenger) {
#endif
#ifdef COMPATIBLE_SAVES
#ifdef MISSION_REPLAY
		if (IsCarOrBoat(pVehicle) && IsKeptInSave(pVehicle, bForceSaving)) {
#else
		if ((pVehicle->IsCar() || pVehicle->IsBoat()) && pVehicle->VehicleCreatedBy == MISSION_VEHICLE) {
#endif
			SaveVehicle(buf, pVehicle);
		}
#else
#ifdef MISSION_REPLAY
		if (pVehicle->IsCar() && IsKeptInSave(pVehicle, bForceSaving)) {
#else
		if (pVehicle->IsCar() && pVehicle->VehicleCreatedBy == MISSION_VEHICLE) {
#endif
			WriteSaveBuf(buf, pVehicle->m_vehType);
			WriteSaveBuf(buf, pVehicle->GetModelIndex());
			WriteSaveBuf(buf, CPools::GetVehicleRef(pVehicle));
			memcpy(buf, pVehicle, sizeof(CAutomobile));
			SkipSaveBuf(buf, sizeof(CAutomobile));
		}
#ifdef MISSION_REPLAY
		if (pVehicle->IsBoat() && IsKeptInSave(pVehicle, bForceSaving)) {
#else
		if (pVehicle->IsBoat() && pVehicle->VehicleCreatedBy == MISSION_VEHICLE) {
#endif
			WriteSaveBuf(buf, pVehicle->m_vehType);
			WriteSaveBuf(buf, pVehicle->GetModelIndex());
			WriteSaveBuf(buf, CPools::GetVehicleRef(pVehicle));
			memcpy(buf, pVehicle, sizeof(CBoat));
			SkipSaveBuf(buf, sizeof(CBoat));
		}
#endif
	}
}

}
namespace New {

// NEW CODE: above stand the stand-ins, below the words of the draft
static bool
IsCarOrBoat(CVehicle *pVehicle)
{
	return pVehicle->IsCar() || pVehicle->IsBoat();
}

#ifdef COMPATIBLE_SAVES
static void
SaveVehicle(uint8 *&buf, CVehicle *pVehicle)
{
	WriteSaveBuf(buf, pVehicle->m_vehType);
	WriteSaveBuf(buf, pVehicle->GetModelIndex());
	WriteSaveBuf(buf, CPools::GetVehicleRef(pVehicle));
	pVehicle->Save(buf);
}
#endif

static bool
IsVehicleOfMission(CVehicle *pVehicle)
{
#ifdef MISSION_REPLAY
	return IsKeptInSave(pVehicle, IsCarOfQuickSave(pVehicle));
#else
	return pVehicle->VehicleCreatedBy == MISSION_VEHICLE;
#endif
}

static bool
CanBeSaved(CVehicle *pVehicle)
{
	bool bHasPassenger = HasPassenger(pVehicle);
#if defined FIX_BUGS && defined MISSION_REPLAY
	return IsVehicleEmpty(pVehicle, bHasPassenger) || IsCarOfQuickSave(pVehicle);
#else
	return !pVehicle->pDriver && !bHasPassenger;
#endif
}

#ifndef COMPATIBLE_SAVES
static void
SaveWholeVehicle(uint8 *&buf, CVehicle *pVehicle, uint32 size)
{
	WriteSaveBuf(buf, pVehicle->m_vehType);
	WriteSaveBuf(buf, pVehicle->GetModelIndex());
	WriteSaveBuf(buf, CPools::GetVehicleRef(pVehicle));
	memcpy(buf, pVehicle, size);
	SkipSaveBuf(buf, size);
}
#endif

static void
SaveMissionVehicle(uint8 *&buf, CVehicle *pVehicle)
{
	if (!CanBeSaved(pVehicle) || !IsVehicleOfMission(pVehicle))
		return;
#ifdef COMPATIBLE_SAVES
	if (pVehicle->IsCar() || pVehicle->IsBoat())
		SaveVehicle(buf, pVehicle);
#else
	if (pVehicle->IsCar())
		SaveWholeVehicle(buf, pVehicle, sizeof(CAutomobile));
	if (pVehicle->IsBoat())
		SaveWholeVehicle(buf, pVehicle, sizeof(CBoat));
#endif
}

}
// END OF NEW
int main(){int n=0,w=0;static uint8 A[4096],B[4096];for(int type=0;type<5;type++)for(int by=0;by<5;by++)for(int drv=0;drv<2;drv++)for(int pas=0;pas<9;pas++)for(int mine=0;mine<2;mine++)for(int q=0;q<3;q++)for(int k=0;k<9;k++){union U{CAutomobile a;CBoat b;U(){}}u;memset((void*)&u,0,sizeof u);CVehicle*v=&u.a;v->m_vehType=type;v->model=R(200);v->VehicleCreatedBy=by;v->pDriver=drv?&n:nil;if(pas)v->pPassengers[pas-1]=&n;for(int&d:v->data)d=R(250);for(int&d:u.a.more)d=R(9999);ped.m_pMyVehicle=mine?v:nil;IsQuickSave=q;
 memset(A,9,sizeof A);memset(B,9,sizeof B);std::vector<uint32>a,b;uint8*p=A;lg=&a;Old::SaveMissionVehicle(p,v);size_t x=p-A;p=B;lg=&b;New::SaveMissionVehicle(p,v);if(a!=b||x!=size_t(p-B)||memcmp(A,B,sizeof A)){printf("differs: type %d by %d\n",type,by);return 1;}n++;w+=x>0;}printf("same: %d vehicles, %d of them written\n",n,w);}
