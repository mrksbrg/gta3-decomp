#ifndef __GTA_EXPLOSION_H__
#define __GTA_EXPLOSION_H__

class CEntity;
class CVector;
struct ExplosionSetting;

enum eExplosionType
{
	EXPLOSION_GRENADE,
	EXPLOSION_MOLOTOV,
	EXPLOSION_ROCKET,
	EXPLOSION_CAR,
	EXPLOSION_CAR_QUICK,
	EXPLOSION_HELI,
	EXPLOSION_MINE,
	EXPLOSION_BARREL,
	EXPLOSION_TANK_GRENADE,
	EXPLOSION_HELI_BOMB
};

// Who explodes, and who caused it
struct ExplosionParties
{
	CEntity *explodingEntity;
	CEntity *culprit;
};

// The box in the world in which an explosion is looked for
struct ExplosionArea
{
	float x1;
	float x2;
	float y1;
	float y2;
	float z1;
	float z2;
};

class CExplosion
{
	eExplosionType m_ExplosionType;
	CVector m_vecPosition;
	float m_fRadius;
	float m_fPropagationRate;
	CEntity *m_pCreatorEntity;
	CEntity *m_pVictimEntity;
	float m_fStopTime;
	uint8 m_nIteration;
	uint8 m_nActiveCounter;
	float m_fStartTime;
	uint32 m_nParticlesExpireTime;
	float m_fPower;
	bool m_bIsBoat;
	float m_fZshift;
	static void BurnExplodedCar(CExplosion &explosion, int32 someTime, RwRGBA &color);
	static void DoEffectsOfVehicleBlast(CExplosion &explosion, int32 someTime, RwRGBA &color);
	static void SetStrength(CExplosion &explosion, float radius, float power, float stopTime);
	static void SpreadBlastAtFirst(CExplosion &explosion, RwRGBA &color);
	static void ExplodeHeliOrDevice(CExplosion &explosion, const CVector &pos, const ExplosionSetting &setting);
	static void ExplodeByType(CExplosion &explosion, const CVector &pos, const ExplosionSetting &setting, bool &bDontExplode);
public:
	static void Initialise();
	static void Shutdown();
	static int8 GetExplosionActiveCounter(uint8 id);
	static void ResetExplosionActiveCounter(uint8 id);
	static uint8 GetExplosionType(uint8 id);
	static CVector *GetExplosionPosition(uint8 id);
	static bool AddExplosion(const ExplosionParties &parties, eExplosionType type, const CVector &pos, uint32 lifetime);
	static int FindFreeExplosion(void);
	static void Update();
	void SpreadAndFade(RwRGBA &color);
	void HurtAfterDelay();
	static void DoEffectsOfType(CExplosion &explosion, int32 someTime, RwRGBA &color);
	void HurtSurroundings();
	static bool TestForExplosionInArea(eExplosionType type, const ExplosionArea &area);
	static bool IsOverOrOfOtherType(const CExplosion &explosion, eExplosionType type);
	static void RemoveAllExplosionsInArea(CVector pos, float radius);
};

extern CExplosion gaExplosion[NUM_EXPLOSIONS];

#endif // __GTA_EXPLOSION_H__
