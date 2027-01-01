// The old and the new functions side by side: same input, and everything they do compared in order
#include <cstdio>
#include <vector>
std::vector<float>*lg;void L(float f){lg->push_back(f);}
int bits,pos;bool ch(){return bits>>(pos++)&1;}
struct CVector{float x,y,z;};CVector operator-(CVector a,CVector b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
float DotProduct(CVector a,CVector b){return a.x*b.x+a.y*b.y+a.z*b.z;}
struct CColPoint{CVector point,normal;};
struct CPhysical{bool st,bPedPhysics,obj,bInfiniteMass;CVector m_vecMoveSpeed,p;float m_fMass,m_fUprootLimit;bool GetIsStatic(){return st;}bool IsObject(){return obj;}CVector GetPosition(){return p;}CVector GetSpeed(CVector){L(9);return m_vecMoveSpeed;}float GetMass(CVector,CVector){L(10);return m_fMass;}};
typedef CPhysical CObject;
bool chs(CPhysical*B){bool r=ch();if(!r&&ch())B->st=false;return r;}
float GetMassFactorAgainst(CPhysical*,CPhysical*,bool&c){L(11);c=ch();return 2;} float GetMassFactorOfHitBody(CPhysical*,CPhysical*,bool&c){L(12);c=ch();return 3;}
void BreakOrMove(CPhysical*,CPhysical*B,CColPoint&,float i){L(13);L(i);if(ch())B->st=false;if(ch())B->bInfiniteMass=!B->bInfiniteMass;}
void TouchObject(CPhysical*,CPhysical*,CColPoint&,float i){L(14);L(i);} void BounceOff(CPhysical*,CColPoint&,float i){L(15);L(i);}
void LetGo(CPhysical*B){L(16);if(!B->bInfiniteMass)B->st=false;} void KeepMoving(CPhysical*){L(17);} float GetBounce(CPhysical*){L(18);return -1.5f;}
namespace Old {
struct ImpactOnObject
{
	CPhysical *A;
	CPhysical *B;
	CObject *Bobj;
	const float *impulseA;
};

static bool BreaksAtImpact(const ImpactOnObject&h,CColPoint&c,const CVector&p){ L(1);L(*h.impulseA);L(h.Bobj==h.B);return ch(); }
static bool StaysInPlace(const ImpactOnObject&h,CColPoint&c,const CVector&p){ L(2);L(*h.impulseA);return chs(h.B); }
struct BodiesInContact { CPhysical*A,*B; float a,b; bool c,d; float*impulseA,*impulseB; };
static bool HitMovingBody(const BodiesInContact&b,CColPoint&){ L(3);L(b.a);L(b.b);L(b.c);L(b.d);return ch(); }
bool
ApplyCollision(CPhysical *self, CPhysical *B, CColPoint &colpoint, float &impulseA, float &impulseB)
{
	float eA, eB;
	CPhysical *A = self;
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
struct ImpactOnObject
{
	CPhysical *A;
	CPhysical *B;
	CObject *Bobj;
	const float *impulseA;
};

static bool BreaksAtImpact(const ImpactOnObject&h,CColPoint&c,const CVector&p){ L(1);L(*h.impulseA);L(h.Bobj==h.B);return ch(); }
static bool StaysInPlace(const ImpactOnObject&h,CColPoint&c,const CVector&p){ L(2);L(*h.impulseA);return chs(h.B); }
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

struct BodiesInContact { CPhysical*A,*B; float a,b; bool c,d; float*impulseA,*impulseB; };
static bool HitMovingBody(const BodiesInContact&b,CColPoint&){ L(3);L(b.a);L(b.b);L(b.c);L(b.d);return ch(); }
bool
ApplyCollision(CPhysical *self, CPhysical *B, CColPoint &colpoint, float &impulseA, float &impulseB)
{
	CPhysical *A = self;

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
int main(){long n=0;std::vector<float>a,b;float sp[]={-3,-1,-0.0f,0,2};float up[]={0,1,2,4,1000};
for(int f=0;f<16;f++)for(float s:sp)for(float u:up)for(int inf=0;inf<2;inf++)for(bits=0;bits<1024;bits++){bool r[2];for(int k=0;k<2;k++){CPhysical A{false,bool(inf),false,false,{s,0,0},{0,0,0},2,0},B{bool(f&1),bool(f&2),bool(f&4),bool(f&8),{1,0,0},{1,1,1},5,u};CColPoint c{{1,2,3},{1,0,0}};float x=-77,y=-78;(k?b:a).clear();lg=k?&b:&a;pos=0;r[k]=k?New::ApplyCollision(&A,&B,c,x,y):Old::ApplyCollision(&A,&B,c,x,y);L(x);L(y);L(pos);L(B.st);L(B.bInfiniteMass);}
if(a!=b||r[0]!=r[1]){printf("differs\n");return 1;}n++;}printf("same: %ld\n",n);}
