// The old and the new CPhysical::ApplyCollision side by side: every state of the two bodies, every answer of the functions it calls; every call compared, in order
// drawn: src/entities/PhysicalImpact.cpp a8da82ee6 ba8d78255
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
#include <initializer_list>
#include <cstdlib>
#include <cstdarg>
#define Abs(a) ((a) < 0 ? -(a) : (a))
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}};void V(const CVector&v){F(v.x);F(v.y);F(v.z);}
CVector operator*(const CVector&a,float f){return CVector(a.x*f,a.y*f,a.z*f);}CVector operator*(float f,const CVector&a){return CVector(a.x*f,a.y*f,a.z*f);}CVector operator/(const CVector&a,float f){return CVector(a.x/f,a.y/f,a.z/f);}CVector operator+(const CVector&a,const CVector&b){return CVector(a.x+b.x,a.y+b.y,a.z+b.z);}CVector operator-(const CVector&a,const CVector&b){return CVector(a.x-b.x,a.y-b.y,a.z-b.z);}float DotProduct(const CVector&a,const CVector&b){return a.x*b.x+a.y*b.y+a.z*b.z;}
float rf(){return((int)R(20001)-10000)*.001f;}CVector rv(){float a=rf(),b=rf(),c=rf();return CVector(a,b,c);}
int bits,pos;bool ch(){return bits>>(pos++)&1;}struct CColPoint{CVector point,normal;};struct BodyData{bool st,bPedPhysics,obj,bInfiniteMass;CVector m_vecMoveSpeed,p;float m_fMass,m_fUprootLimit;};
namespace Old {
struct CPhysical:BodyData{bool GetIsStatic(){return st;}bool IsObject(){return obj;}CVector GetPosition(){return p;}CVector GetSpeed(const CVector&q){L(9);V(q);return m_vecMoveSpeed;}float GetMass(const CVector&q,const CVector&r){L(10);V(q);V(r);return m_fMass;}void SetIsStatic(bool b){L(16);st=b;}void AddToMovingList(){L(17);}bool ApplyCollision(CPhysical*,CColPoint&,float&,float&);};typedef CPhysical CObject;
bool chs(CPhysical*B){bool r=ch();if(!r&&ch())B->st=false;return r;}float GetMassFactorAgainst(CPhysical*,CPhysical*,bool&c){L(11);if(ch())c=true;return 2;}float GetMassFactorOfHitBody(CPhysical*,CPhysical*,bool&c){L(12);if(ch())c=true;return 3;}
void BreakOrMove(CPhysical*,CPhysical*B,CColPoint&,float i){L(13);F(i);if(ch())B->st=false;if(ch())B->bInfiniteMass=!B->bInfiniteMass;}void TouchObject(CPhysical*,CPhysical*,CColPoint&,float i){L(14);F(i);}void BounceOff(CPhysical*,CColPoint&,float i){L(15);F(i);}float GetBounce(CPhysical*){L(18);return -1.5f;}
struct BodiesInContact{CPhysical*A,*B;float a,b;bool c,d;float*impulseA,*impulseB;};bool HitMovingBody(const BodiesInContact&b,CColPoint&){L(3);F(b.a);F(b.b);L(b.c);L(b.d);*b.impulseB=5;return ch();}
struct ImpactOnObject;bool BreaksAtImpact(const ImpactOnObject&,CColPoint&,const CVector&);bool StaysInPlace(const ImpactOnObject&,CColPoint&,const CVector&);
// A body and the object that it hits, how hard and where; Bobj is the same as B, as an object
struct ImpactOnObject
{
	CPhysical *A;
	CPhysical *B;
	CObject *Bobj;
	const float *impulseA;
};



static void
LetGo(CPhysical *B)
{
	if(!B->bInfiniteMass)
		B->SetIsStatic(false);
}

static void
KeepMoving(CPhysical *B)
{
	if(!B->bInfiniteMass)
		B->AddToMovingList();
}

bool
CPhysical::ApplyCollision(CPhysical *B, CColPoint &colpoint, float &impulseA, float &impulseB)
{
	float eA, eB;
	CPhysical *A = this;
	CObject *Bobj = (CObject*)B;

	bool ispedcontactA = false;
	bool ispedcontactB = false;

	float massFactorA;
	massFactorA = GetMassFactorAgainst(A, B, ispedcontactA);

	float massFactorB;
	massFactorB = GetMassFactorOfHitBody(A, B, ispedcontactB);

	float speedA, speedB;
	if(B->GetIsStatic()){
		if(A->bPedPhysics){
			speedA = DotProduct(A->m_vecMoveSpeed, colpoint.normal);
			if(speedA < 0.0f){
				if(B->IsObject()){
					impulseA = -speedA * A->m_fMass;
					impulseB = impulseA;
					if(impulseA > Bobj->m_fUprootLimit){
						BreakOrMove(A, B, colpoint, impulseA);
					}else{
						TouchObject(A, B, colpoint, impulseA);
						return true;
					}
				}else
					LetGo(B);
	
				if(B->bInfiniteMass){
					impulseA = -speedA * A->m_fMass;
					impulseB = 0.0f;
					BounceOff(A, colpoint, impulseA);
					return true;
				}
			}
		}else{
			CVector pointposA = colpoint.point - A->GetPosition();
			speedA = DotProduct(A->GetSpeed(pointposA), colpoint.normal);
			if(speedA < 0.0f){
				if(B->IsObject()){
					eA = GetBounce(A);
					impulseA = eA * speedA * A->GetMass(pointposA, colpoint.normal);
					impulseB = impulseA;

					if(BreaksAtImpact({ A, B, Bobj, &impulseA }, colpoint, pointposA))
						return false;

					if(StaysInPlace({ A, B, Bobj, &impulseA }, colpoint, pointposA))
						return true;
				}else
					LetGo(B);
			}
		}
	
		if(B->GetIsStatic())
			return false;
		KeepMoving(B);
	}

	// B is not static

	if(HitMovingBody({ A, B, massFactorA, massFactorB, ispedcontactA, ispedcontactB, &impulseA, &impulseB }, colpoint))
		return true;
	return false;
}
}
namespace New {
struct CPhysical:BodyData{bool GetIsStatic(){return st;}bool IsObject(){return obj;}CVector GetPosition(){return p;}CVector GetSpeed(const CVector&q){L(9);V(q);return m_vecMoveSpeed;}float GetMass(const CVector&q,const CVector&r){L(10);V(q);V(r);return m_fMass;}void SetIsStatic(bool b){L(16);st=b;}void AddToMovingList(){L(17);}bool ApplyCollision(CPhysical*,CColPoint&,float&,float&);};typedef CPhysical CObject;
bool chs(CPhysical*B){bool r=ch();if(!r&&ch())B->st=false;return r;}float GetMassFactorAgainst(CPhysical*,CPhysical*,bool&c){L(11);if(ch())c=true;return 2;}float GetMassFactorOfHitBody(CPhysical*,CPhysical*,bool&c){L(12);if(ch())c=true;return 3;}
void BreakOrMove(CPhysical*,CPhysical*B,CColPoint&,float i){L(13);F(i);if(ch())B->st=false;if(ch())B->bInfiniteMass=!B->bInfiniteMass;}void TouchObject(CPhysical*,CPhysical*,CColPoint&,float i){L(14);F(i);}void BounceOff(CPhysical*,CColPoint&,float i){L(15);F(i);}float GetBounce(CPhysical*){L(18);return -1.5f;}
struct BodiesInContact{CPhysical*A,*B;float a,b;bool c,d;float*impulseA,*impulseB;};bool HitMovingBody(const BodiesInContact&b,CColPoint&){L(3);F(b.a);F(b.b);L(b.c);L(b.d);*b.impulseB=5;return ch();}
struct ImpactOnObject;bool BreaksAtImpact(const ImpactOnObject&,CColPoint&,const CVector&);bool StaysInPlace(const ImpactOnObject&,CColPoint&,const CVector&);
// NEW CODE: above stand the stand-ins, below the words of the draft
// A body and the object that it hits, how hard and where; Bobj is the same as B, as an object
struct ImpactOnObject
{
	CPhysical *A;
	CPhysical *B;
	CObject *Bobj;
	const float *impulseA;
};



static void
LetGo(CPhysical *B)
{
	if(!B->bInfiniteMass)
		B->SetIsStatic(false);
}

static void
KeepMoving(CPhysical *B)
{
	if(!B->bInfiniteMass)
		B->AddToMovingList();
}

// What becomes of a hit against a body that stands still
enum eHitOfStatic
{
	HIT_MISSES,
	HIT_IS_DONE,
	HIT_MOVES_IT,
};

struct ImpulsesOfHit
{
	float *impulseA;
	float *impulseB;
};

static eHitOfStatic
IsStillStatic(CPhysical *B)
{
	return B->GetIsStatic() ? HIT_MISSES : HIT_MOVES_IT;
}

static eHitOfStatic
HitStaticByPed(CPhysical *A, CPhysical *B, CColPoint &colpoint, const ImpulsesOfHit &impulses)
{
	float speedA = DotProduct(A->m_vecMoveSpeed, colpoint.normal);
	if(!(speedA < 0.0f))
		return IsStillStatic(B);

	if(B->IsObject()){
		*impulses.impulseA = -speedA * A->m_fMass;
		*impulses.impulseB = *impulses.impulseA;
		if(!(*impulses.impulseA > ((CObject*)B)->m_fUprootLimit)){
			TouchObject(A, B, colpoint, *impulses.impulseA);
			return HIT_IS_DONE;
		}
		BreakOrMove(A, B, colpoint, *impulses.impulseA);
	}else
		LetGo(B);

	if(B->bInfiniteMass){
		*impulses.impulseA = -speedA * A->m_fMass;
		*impulses.impulseB = 0.0f;
		BounceOff(A, colpoint, *impulses.impulseA);
		return HIT_IS_DONE;
	}
	return IsStillStatic(B);
}

static eHitOfStatic
HitStaticByBody(CPhysical *A, CPhysical *B, CColPoint &colpoint, const ImpulsesOfHit &impulses)
{
	CObject *Bobj = (CObject*)B;
	CVector pointposA = colpoint.point - A->GetPosition();
	float speedA = DotProduct(A->GetSpeed(pointposA), colpoint.normal);
	if(!(speedA < 0.0f))
		return IsStillStatic(B);

	if(B->IsObject()){
		float eA = GetBounce(A);
		*impulses.impulseA = eA * speedA * A->GetMass(pointposA, colpoint.normal);
		*impulses.impulseB = *impulses.impulseA;

		if(BreaksAtImpact({ A, B, Bobj, impulses.impulseA }, colpoint, pointposA))
			return HIT_MISSES;

		if(StaysInPlace({ A, B, Bobj, impulses.impulseA }, colpoint, pointposA))
			return HIT_IS_DONE;
	}else
		LetGo(B);
	return IsStillStatic(B);
}

static eHitOfStatic
HitStatic(CPhysical *A, CPhysical *B, CColPoint &colpoint, const ImpulsesOfHit &impulses)
{
	if(A->bPedPhysics)
		return HitStaticByPed(A, B, colpoint, impulses);
	return HitStaticByBody(A, B, colpoint, impulses);
}

bool
CPhysical::ApplyCollision(CPhysical *B, CColPoint &colpoint, float &impulseA, float &impulseB)
{
	CPhysical *A = this;

	bool ispedcontactA = false;
	bool ispedcontactB = false;

	float massFactorA;
	massFactorA = GetMassFactorAgainst(A, B, ispedcontactA);

	float massFactorB;
	massFactorB = GetMassFactorOfHitBody(A, B, ispedcontactB);

	if(B->GetIsStatic()){
		eHitOfStatic result = HitStatic(A, B, colpoint, { &impulseA, &impulseB });
		if(result != HIT_MOVES_IT)
			return result == HIT_IS_DONE;
		KeepMoving(B);
	}

	// B is not static

	if(HitMovingBody({ A, B, massFactorA, massFactorB, ispedcontactA, ispedcontactB, &impulseA, &impulseB }, colpoint))
		return true;
	return false;
}
}
// END OF NEW
#define REST(NS) namespace NS{bool BreaksAtImpact(const ImpactOnObject&h,CColPoint&,const CVector&p){L(1);V(p);F(*h.impulseA);L(h.Bobj==h.B);return ch();}bool StaysInPlace(const ImpactOnObject&h,CColPoint&,const CVector&p){L(2);V(p);F(*h.impulseA);L(h.Bobj==h.B);return chs(h.B);}}
REST(Old) REST(New)
template<class P>void run(const BodyData&a,const BodyData&b,int w){P A,B;static_cast<BodyData&>(A)=a;static_cast<BodyData&>(B)=b;CColPoint c={{1,2,3},{1,0,0}};float x=-77,y=-78;bits=w;pos=0;L(A.ApplyCollision(&B,c,x,y));F(x);F(y);L(pos);L(B.st);L(B.bInfiniteMass);L(A.st);}
int main(){int n=0;std::vector<uint32>a,b;float sp[]={-3,-1,-0.0f,0,2,NAN},up[]={0,1,2,4,6,1000};
for(int f=0;f<16;f++)for(float s:sp)for(float u:up)for(int i=0;i<4;i++)for(int w=0;w<1024;w++){BodyData A={false,(i&1)!=0,false,(i&2)!=0,{s,0,0},{.5f,1,-2},2,0},B={(f&1)!=0,(f&2)!=0,(f&4)!=0,(f&8)!=0,{1,0,0},{1,1,1},5,u};a.clear();lg=&a;run<Old::CPhysical>(A,B,w);b.clear();lg=&b;run<New::CPhysical>(A,B,w);if(a!=b){printf("differs at hit %d\n",n);return 1;}n++;}printf("same: %d hits\n",n);}
