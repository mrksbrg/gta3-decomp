#ifndef __GTA_BULLETINFO_H__
#define __GTA_BULLETINFO_H__

#include "WeaponType.h"

class CEntity;

struct SniperBulletArea
{
	float x1;
	float x2;
	float y1;
	float y2;
	float z1;
	float z2;
};

class CBulletInfo
{
	eWeaponType m_eWeaponType;
	CEntity* m_pSource;
	float m_fTimer; // big mistake
	bool m_bInUse;
	CVector m_vecPosition;
	CVector m_vecSpeed;
	int16 m_nDamage;
public:
	enum {
		NUM_BULLETS = 100
	};
	static void Initialise(void);
	static void Shutdown(void);
	static bool AddBullet(CEntity* pSource, eWeaponType type, CVector vecPosition, CVector vecSpeed);
	static void Update(void);
	static void MoveBullet(CBulletInfo *pBullet, bool &bAddSound);
	void StopOutsideMap(void);
	void HitBody(CEntity *pHitEntity, struct CColPoint &point, CVector &vecNewPos, bool &bAddSound);
	void HitPedWithBullet(class CPed *pPed, struct CColPoint &point, CVector &vecNewPos, bool &bAddSound);
	void StopInBody(class CPed *pPed, const struct CColPoint &point, CVector &vecNewPos);
	void HitVehicleWithBullet(CEntity *pHitEntity, const struct CColPoint &point, CVector &vecNewPos);
	void StopInTime(void);
	static bool TestForSniperBullet(const SniperBulletArea &area);
};

#endif // __GTA_BULLETINFO_H__
