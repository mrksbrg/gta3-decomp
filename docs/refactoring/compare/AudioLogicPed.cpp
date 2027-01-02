// The old and the new ProcessPedOneShot side by side, called by ProcessPedOneShots: pedestrians with up to six sounds, every sound there is and some that are not; each call with all that is set up by then, and their order, compared
// settings: FIX_BUGS
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int16_t int16; typedef uint8 bool8;
std::vector<uint32>*lg; __declspec(noinline) void L(uint32 v){if(lg->size()>100000)exit(3);lg->push_back(v);} __declspec(noinline) void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
uint32 sd=1; __declspec(noinline) uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#define TRUE 1
#define FALSE 0
enum{PED_ONE_SHOT_PUNCH_MAX_DIST=101,PED_ONE_SHOT_PUNCH_VOLUME=108,PED_ONE_SHOT_SPLASH_MAX_DIST=115,PED_ONE_SHOT_SPLASH_PED_VOLUME=122,PED_ONE_SHOT_WEAPON_BULLET_ECHO_MAX_DIST=129,PED_ONE_SHOT_WEAPON_BULLET_ECHO_VOLUME=136,PED_ONE_SHOT_WEAPON_HIT_PED_MAX_DIST=143,PED_ONE_SHOT_WEAPON_HIT_PED_VOLUME=150,PED_ONE_SHOT_WEAPON_RELOAD_MAX_DIST=157,PED_ONE_SHOT_WEAPON_RELOAD_VOLUME=164};
enum eSfxSample{SFX_BANK_0=1000,SFX_BAT_HIT_LEFT=1013,SFX_BULLET_PED=1026,SFX_FIGHT_1=1039,SFX_FIGHT_2=1052,SFX_FIGHT_4=1065,SFX_FIGHT_5=1078,SFX_FLAMETHROWER_START_LEFT=1091,SFX_SPLASH_1=1104,SFX_UZI_END_LEFT=1117,SFX_BANK_ZERO};
enum{SOUND_FALL_LAND=3,SOUND_FALL_COLLAPSE=4,SOUND_STEP_START=5,SOUND_STEP_END=6,SOUND_WEAPON_AK47_BULLET_ECHO=7,SOUND_WEAPON_UZI_BULLET_ECHO=8,SOUND_WEAPON_M16_BULLET_ECHO=9,SOUND_WEAPON_FLAMETHROWER_FIRE=10,SOUND_WEAPON_SHOT_FIRED=11,SOUND_WEAPON_RELOAD=12,SOUND_WEAPON_HIT_PED=13,SOUND_WEAPON_BAT_ATTACK=14,SOUND_SPLASH=15,SOUND_FIGHT_CLOSE_PUNCH_38=16,SOUND_FIGHT_HEADBUTT_35=17,SOUND_FIGHT_KICK_34=18,SOUND_FIGHT_KICK_44=19,SOUND_FIGHT_KNEE_OR_KICK_43=20,SOUND_FIGHT_PUNCH_33=21,SOUND_FIGHT_PUNCH_36=22,SOUND_FIGHT_PUNCH_37=23,SOUND_FIGHT_PUNCH_39=24,SOUND_FIGHT_PUNCH_41=25,SOUND_FIGHT_PUNCH_FROM_BEHIND_42=26,SOUND_FIGHT_PUNCH_OR_KICK_BELOW_40=27,LAST_SOUND};
struct CWeapon{uint8 m_eWeaponType;};struct CPed{bool bIsInTheAir;CWeapon m_weapons[4];uint8 m_currentWeapon;CWeapon*GetWeapon(){L(40);return &m_weapons[m_currentWeapon];}};
struct cPedParams{bool8 m_bDistanceCalculated;float m_fDistance;CPed*m_pPed;};struct tSample{uint32 m_nEntityIndex,m_nCounter,m_nSampleIndex;uint8 m_nBankIndex;uint32 m_nFrequency;};struct tEntity{int16 m_awAudioEvent[6];uint8 m_AudioEvents;};
struct tPedOneShot{CPed*ped;uint32 index;int16 sound;CWeapon*weapon;float maxDist;uint8 volume;bool8 narrowSoundRange;bool8 stereo;};
#define SET_SOUND_REFLECTION(b) Reflect(b)
struct cAudioManager{tSample m_sQueueSample;tEntity m_asAudioEntities[3];uint32 m_anRandomTable[5];void ProcessPedOneShots(cPedParams&);void Reflect(bool8 b){L(21);L(b);}
int32 RandomDisplacement(uint32 n){L(22);L(n);return (int32)R(2*n+1)-(int32)n;}void SetPedSoundRange(uint8 p,float d,float&m){L(23);L(p);F(d);m=d*d;}void SetPedSoundVolume(uint8 v){L(24);L(v);}void SetReflectedPedVolume(uint8 v){L(25);L(v);}
void SetRangeOfFire(float&m,uint8&v){L(26);m=R(9000);v=R(128);}void SetupPedComments(cPedParams&p,uint16_t s){L(27);L(s);L(p.m_pPed!=0);All2();}__declspec(noinline) void All2(){tSample&q=m_sQueueSample;L(q.m_nEntityIndex);L(q.m_nCounter);L(q.m_nSampleIndex);L(q.m_nBankIndex);L(q.m_nFrequency);}};
CPed thePed;__declspec(noinline) void All(cAudioManager*a,const tPedOneShot&s,uint8 i){a->All2();L(i);L(s.ped==&thePed);L(s.index);L(s.sound);L(s.weapon?s.weapon-thePed.m_weapons:99);L(s.narrowSoundRange);L(s.stereo);}
__declspec(noinline) static void SetSoundOfFall(cAudioManager*a,tPedOneShot&s){L(31);All(a,s,0);s.maxDist=R(9000);s.volume=R(128);}
__declspec(noinline) static void SetSoundOfStep(cAudioManager*a,cPedParams&p,tPedOneShot&s){L(32);All(a,s,0);L(p.m_pPed==s.ped);s.maxDist=R(9000);s.volume=R(128);}
__declspec(noinline) static bool SetSoundOfShot(cAudioManager*a,uint8&i,tPedOneShot&s){L(33);All(a,s,i);i+=R(3);s.volume=R(128);s.maxDist=R(9000);s.narrowSoundRange=R(2);s.stereo=R(2);return R(3)==0;}
__declspec(noinline) static bool SetReloadSample(cAudioManager*a,const tPedOneShot&s){L(34);All(a,s,0);a->m_sQueueSample.m_nSampleIndex=R(900);a->m_sQueueSample.m_nFrequency=R(90000);return R(3)==0;}
__declspec(noinline) static void StartPedSound(cAudioManager*a,uint32 x,uint8&i,bool8&n){L(35);L(x);L(i);a->m_sQueueSample.m_nSampleIndex=x;a->m_sQueueSample.m_nBankIndex=SFX_BANK_0;a->m_sQueueSample.m_nCounter=i++;n=TRUE;}
__declspec(noinline) static void SetPedSoundFrequency(cAudioManager*a,uint32 x,uint8 s){L(36);L(x);L(s);a->m_sQueueSample.m_nFrequency=x*50+s+R(99);}
__declspec(noinline) static bool8 SetReflectionsOrStereo(cAudioManager*a,bool8 s){L(37);L(s);return R(2);}
__declspec(noinline) static void SetSoundOfFight(cAudioManager*a,uint8&i,tPedOneShot&s){L(38);All(a,s,i);i++;s.narrowSoundRange=TRUE;s.maxDist=R(9000);s.volume=R(128);}
__declspec(noinline) static void PlayPedOneShot(cAudioManager*a,cPedParams&p,uint8&i,tPedOneShot&s){L(39);L(p.m_pPed==s.ped);F(s.maxDist);L(s.volume);All(a,s,i);if(s.narrowSoundRange&&i>60)i=21;if(R(4)==0)i++;}
namespace Old {
struct cAudioManager : ::cAudioManager { void ProcessPedOneShots(cPedParams &params); };
static void
ProcessPedOneShot(cAudioManager *audio, cPedParams &params, uint8 &iSound, tPedOneShot &shot)
{
	shot.sound = audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_awAudioEvent[shot.index];
	switch (shot.sound) {
	case SOUND_FALL_LAND:
	case SOUND_FALL_COLLAPSE:
		if (shot.ped->bIsInTheAir)
			return;
		SetSoundOfFall(audio, shot);
		break;
	case SOUND_STEP_START:
	case SOUND_STEP_END:
		if (params.m_pPed->bIsInTheAir)
			return;
		SetSoundOfStep(audio, params, shot);
		break;
	case SOUND_WEAPON_AK47_BULLET_ECHO:
	case SOUND_WEAPON_UZI_BULLET_ECHO:
	case SOUND_WEAPON_M16_BULLET_ECHO:
		StartPedSound(audio, SFX_UZI_END_LEFT, iSound, shot.narrowSoundRange);
		SetPedSoundFrequency(audio, SFX_UZI_END_LEFT, 4);
		audio->SetPedSoundRange(3, PED_ONE_SHOT_WEAPON_BULLET_ECHO_MAX_DIST, shot.maxDist);
		shot.volume = audio->m_anRandomTable[4] % 10 + PED_ONE_SHOT_WEAPON_BULLET_ECHO_VOLUME;
		audio->SetPedSoundVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(audio, shot.stereo);
		break;
	case SOUND_WEAPON_FLAMETHROWER_FIRE:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER_START_LEFT;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->m_sQueueSample.m_nCounter = iSound++;
		SetPedSoundFrequency(audio, SFX_FLAMETHROWER_START_LEFT, 4);
		audio->SetRangeOfFire(shot.maxDist, shot.volume);
		break;
	case SOUND_WEAPON_SHOT_FIRED:
		shot.weapon = shot.ped->GetWeapon();
		if (SetSoundOfShot(audio, iSound, shot))
			return;

		break;
	case SOUND_WEAPON_RELOAD:
		shot.weapon = &shot.ped->m_weapons[shot.ped->m_currentWeapon];
		if (SetReloadSample(audio, shot))
			return;
		shot.volume = PED_ONE_SHOT_WEAPON_RELOAD_VOLUME;
		audio->m_sQueueSample.m_nCounter = iSound++;
		shot.narrowSoundRange = TRUE;
		audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(300);
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->SetPedSoundRange(5, PED_ONE_SHOT_WEAPON_RELOAD_MAX_DIST, shot.maxDist);
		audio->SetReflectedPedVolume(PED_ONE_SHOT_WEAPON_RELOAD_VOLUME);
		break;
	case SOUND_WEAPON_HIT_PED:
		StartPedSound(audio, SFX_BULLET_PED, iSound, shot.narrowSoundRange);
		SetPedSoundFrequency(audio, SFX_BULLET_PED, 3);
		audio->SetPedSoundRange(7, PED_ONE_SHOT_WEAPON_HIT_PED_MAX_DIST, shot.maxDist);
		shot.volume = audio->m_anRandomTable[0] % 20 + PED_ONE_SHOT_WEAPON_HIT_PED_VOLUME;
		audio->SetPedSoundVolume(shot.volume);
		break;
	case SOUND_WEAPON_BAT_ATTACK:
		StartPedSound(audio, SFX_BAT_HIT_LEFT, iSound, shot.narrowSoundRange);
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(2000) + 22000;
		audio->SetPedSoundRange(3, PED_ONE_SHOT_PUNCH_MAX_DIST, shot.maxDist);
		shot.volume = audio->m_anRandomTable[2] % 20 + PED_ONE_SHOT_PUNCH_VOLUME;
		audio->SetPedSoundVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(audio, shot.stereo);
		break;
	case SOUND_FIGHT_PUNCH_33:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
		audio->m_sQueueSample.m_nFrequency = 18000;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_KICK_34:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
		audio->m_sQueueSample.m_nFrequency = 16500;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_HEADBUTT_35:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
		audio->m_sQueueSample.m_nFrequency = 20000;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_PUNCH_36:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
		audio->m_sQueueSample.m_nFrequency = 18000;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_PUNCH_37:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
		audio->m_sQueueSample.m_nFrequency = 16500;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_CLOSE_PUNCH_38:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
		audio->m_sQueueSample.m_nFrequency = 20000;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_PUNCH_39:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
		audio->m_sQueueSample.m_nFrequency = 18000;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_PUNCH_OR_KICK_BELOW_40:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
		audio->m_sQueueSample.m_nFrequency = 16500;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_PUNCH_41:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
		audio->m_sQueueSample.m_nFrequency = 20000;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_PUNCH_FROM_BEHIND_42:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
		audio->m_sQueueSample.m_nFrequency = 18000;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_KNEE_OR_KICK_43:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
		audio->m_sQueueSample.m_nFrequency = 16500;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_FIGHT_KICK_44:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
		audio->m_sQueueSample.m_nFrequency = 20000;
		SetSoundOfFight(audio, iSound, shot);
		break;
	case SOUND_SPLASH:
		StartPedSound(audio, SFX_SPLASH_1, iSound, shot.narrowSoundRange);
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(1400) + 20000;
		audio->SetPedSoundRange(1, PED_ONE_SHOT_SPLASH_MAX_DIST, shot.maxDist);
		shot.volume = audio->m_anRandomTable[2] % 30 + PED_ONE_SHOT_SPLASH_PED_VOLUME;
		audio->SetReflectedPedVolume(shot.volume);
		break;
	default:
		audio->SetupPedComments(params, shot.sound);
		return;
	}

	PlayPedOneShot(audio, params, iSound, shot);
}

void
cAudioManager::ProcessPedOneShots(cPedParams &params)
{
	tPedOneShot shot;
	shot.ped = params.m_pPed;
#ifdef FIX_BUGS
	shot.maxDist = 0.0f; // uninitialized variable
#else
	// shot.maxDist has no value yet
#endif

	static uint8 iSound = 21;

	shot.weapon = params.m_pPed->GetWeapon();
	for (shot.index = 0; shot.index < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; shot.index++) {
		shot.stereo = FALSE;
		shot.narrowSoundRange = FALSE;
		SET_SOUND_REFLECTION(FALSE);
		ProcessPedOneShot(this, params, iSound, shot);
	}
}
void go(::cAudioManager &a, cPedParams &p) { ((cAudioManager &)a).ProcessPedOneShots(p); }
}
// END OF OLD
namespace New {
struct cAudioManager : ::cAudioManager { void ProcessPedOneShots(cPedParams &params); };
struct tFightSound
{
	int16 sound;
	uint32 sample;
	uint32 frequency;
};

static const tFightSound aFightSounds[] = {
	{ SOUND_FIGHT_PUNCH_33, SFX_FIGHT_1, 18000 },
	{ SOUND_FIGHT_KICK_34, SFX_FIGHT_1, 16500 },
	{ SOUND_FIGHT_HEADBUTT_35, SFX_FIGHT_1, 20000 },
	{ SOUND_FIGHT_PUNCH_36, SFX_FIGHT_2, 18000 },
	{ SOUND_FIGHT_PUNCH_37, SFX_FIGHT_2, 16500 },
	{ SOUND_FIGHT_CLOSE_PUNCH_38, SFX_FIGHT_2, 20000 },
	{ SOUND_FIGHT_PUNCH_39, SFX_FIGHT_4, 18000 },
	{ SOUND_FIGHT_PUNCH_OR_KICK_BELOW_40, SFX_FIGHT_4, 16500 },
	{ SOUND_FIGHT_PUNCH_41, SFX_FIGHT_4, 20000 },
	{ SOUND_FIGHT_PUNCH_FROM_BEHIND_42, SFX_FIGHT_5, 18000 },
	{ SOUND_FIGHT_KNEE_OR_KICK_43, SFX_FIGHT_5, 16500 },
	{ SOUND_FIGHT_KICK_44, SFX_FIGHT_5, 20000 },
};

// These return false if there is nothing to play
static bool
SetSoundOfFightMove(cAudioManager *audio, uint8 &iSound, tPedOneShot &shot)
{
	for (const tFightSound &fight : aFightSounds)
		if (fight.sound == shot.sound) {
			audio->m_sQueueSample.m_nSampleIndex = fight.sample;
			audio->m_sQueueSample.m_nFrequency = fight.frequency;
			SetSoundOfFight(audio, iSound, shot);
			return true;
		}

	if (shot.sound == SOUND_WEAPON_BAT_ATTACK) {
		StartPedSound(audio, SFX_BAT_HIT_LEFT, iSound, shot.narrowSoundRange);
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(2000) + 22000;
		audio->SetPedSoundRange(3, PED_ONE_SHOT_PUNCH_MAX_DIST, shot.maxDist);
		shot.volume = audio->m_anRandomTable[2] % 20 + PED_ONE_SHOT_PUNCH_VOLUME;
		audio->SetPedSoundVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(audio, shot.stereo);
		return true;
	}
	return false;
}

static bool
SetSoundOnFoot(cAudioManager *audio, cPedParams &params, tPedOneShot &shot)
{
	if (shot.ped->bIsInTheAir)
		return false;

	if (shot.sound == SOUND_FALL_LAND || shot.sound == SOUND_FALL_COLLAPSE)
		SetSoundOfFall(audio, shot);
	else
		SetSoundOfStep(audio, params, shot);
	return true;
}

static bool
SetSoundOfReload(cAudioManager *audio, uint8 &iSound, tPedOneShot &shot)
{
	shot.weapon = &shot.ped->m_weapons[shot.ped->m_currentWeapon];
	if (SetReloadSample(audio, shot))
		return false;
	shot.volume = PED_ONE_SHOT_WEAPON_RELOAD_VOLUME;
	audio->m_sQueueSample.m_nCounter = iSound++;
	shot.narrowSoundRange = TRUE;
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(300);
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->SetPedSoundRange(5, PED_ONE_SHOT_WEAPON_RELOAD_MAX_DIST, shot.maxDist);
	audio->SetReflectedPedVolume(PED_ONE_SHOT_WEAPON_RELOAD_VOLUME);
	return true;
}

static bool
SetSoundOfWeapon(cAudioManager *audio, cPedParams &params, uint8 &iSound, tPedOneShot &shot)
{
	switch (shot.sound) {
	case SOUND_WEAPON_AK47_BULLET_ECHO:
	case SOUND_WEAPON_UZI_BULLET_ECHO:
	case SOUND_WEAPON_M16_BULLET_ECHO:
		StartPedSound(audio, SFX_UZI_END_LEFT, iSound, shot.narrowSoundRange);
		SetPedSoundFrequency(audio, SFX_UZI_END_LEFT, 4);
		audio->SetPedSoundRange(3, PED_ONE_SHOT_WEAPON_BULLET_ECHO_MAX_DIST, shot.maxDist);
		shot.volume = audio->m_anRandomTable[4] % 10 + PED_ONE_SHOT_WEAPON_BULLET_ECHO_VOLUME;
		audio->SetPedSoundVolume(shot.volume);
		shot.stereo = SetReflectionsOrStereo(audio, shot.stereo);
		return true;
	case SOUND_WEAPON_FLAMETHROWER_FIRE:
		audio->m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER_START_LEFT;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->m_sQueueSample.m_nCounter = iSound++;
		SetPedSoundFrequency(audio, SFX_FLAMETHROWER_START_LEFT, 4);
		audio->SetRangeOfFire(shot.maxDist, shot.volume);
		return true;
	case SOUND_WEAPON_SHOT_FIRED:
		shot.weapon = shot.ped->GetWeapon();
		return !SetSoundOfShot(audio, iSound, shot);
	case SOUND_WEAPON_RELOAD:
		return SetSoundOfReload(audio, iSound, shot);
	default:
		audio->SetupPedComments(params, shot.sound);
		return false;
	}
}

static bool
SetSoundOfPed(cAudioManager *audio, cPedParams &params, uint8 &iSound, tPedOneShot &shot)
{
	switch (shot.sound) {
	case SOUND_FALL_LAND:
	case SOUND_FALL_COLLAPSE:
	case SOUND_STEP_START:
	case SOUND_STEP_END:
		return SetSoundOnFoot(audio, params, shot);
	case SOUND_WEAPON_HIT_PED:
		StartPedSound(audio, SFX_BULLET_PED, iSound, shot.narrowSoundRange);
		SetPedSoundFrequency(audio, SFX_BULLET_PED, 3);
		audio->SetPedSoundRange(7, PED_ONE_SHOT_WEAPON_HIT_PED_MAX_DIST, shot.maxDist);
		shot.volume = audio->m_anRandomTable[0] % 20 + PED_ONE_SHOT_WEAPON_HIT_PED_VOLUME;
		audio->SetPedSoundVolume(shot.volume);
		return true;
	case SOUND_SPLASH:
		StartPedSound(audio, SFX_SPLASH_1, iSound, shot.narrowSoundRange);
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(1400) + 20000;
		audio->SetPedSoundRange(1, PED_ONE_SHOT_SPLASH_MAX_DIST, shot.maxDist);
		shot.volume = audio->m_anRandomTable[2] % 30 + PED_ONE_SHOT_SPLASH_PED_VOLUME;
		audio->SetReflectedPedVolume(shot.volume);
		return true;
	default:
		return SetSoundOfWeapon(audio, params, iSound, shot);
	}
}

static void
ProcessPedOneShot(cAudioManager *audio, cPedParams &params, uint8 &iSound, tPedOneShot &shot)
{
	shot.sound = audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_awAudioEvent[shot.index];
	if (SetSoundOfFightMove(audio, iSound, shot) || SetSoundOfPed(audio, params, iSound, shot))
		PlayPedOneShot(audio, params, iSound, shot);
}

void
cAudioManager::ProcessPedOneShots(cPedParams &params)
{
	tPedOneShot shot;
	shot.ped = params.m_pPed;
#ifdef FIX_BUGS
	shot.maxDist = 0.0f; // uninitialized variable
#else
	// shot.maxDist has no value yet
#endif

	static uint8 iSound = 21;

	shot.weapon = params.m_pPed->GetWeapon();
	for (shot.index = 0; shot.index < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; shot.index++) {
		shot.stereo = FALSE;
		shot.narrowSoundRange = FALSE;
		SET_SOUND_REFLECTION(FALSE);
		ProcessPedOneShot(this, params, iSound, shot);
	}
}
void go(::cAudioManager &a, cPedParams &p) { ((cAudioManager &)a).ProcessPedOneShots(p); }
}
// END OF NEW

template<class F_>void run(uint32 seed,F_ go){sd=seed;cAudioManager a;memset(&a,0,sizeof a);a.m_sQueueSample.m_nEntityIndex=R(3);tEntity&e=a.m_asAudioEntities[a.m_sQueueSample.m_nEntityIndex];e.m_AudioEvents=R(7);for(int i=0;i<6;i++)e.m_awAudioEvent[i]=R(LAST_SOUND+4);for(int i=0;i<5;i++)a.m_anRandomTable[i]=R(32768);
a.m_sQueueSample.m_nCounter=R(50);thePed.bIsInTheAir=R(3)==0;thePed.m_currentWeapon=R(4);for(int i=0;i<4;i++)thePed.m_weapons[i].m_eWeaponType=R(13);cPedParams p={(bool8)R(2),(float)R(90),&thePed};go(a,p);L(98);a.All2();L(sd);}
int main(){std::vector<uint32>a,b;const int n=400000;for(int k=1;k<=n;k++){a.clear();lg=&a;run(k*2654435u+1,[](cAudioManager&x,cPedParams&p){Old::go(x,p);});b.clear();lg=&b;run(k*2654435u+1,[](cAudioManager&x,cPedParams&p){New::go(x,p);});if(a!=b){printf("differs: pedestrian %d\n",k);return 1;}}printf("same: %d pedestrians\n",n);}
