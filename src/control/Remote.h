#ifndef __GTA_REMOTE_H__
#define __GTA_REMOTE_H__

// Where a toy car appears
struct CToyCarPlace
{
	float x;
	float y;
	float z;
};

class CRemote
{
public:
#if GTA_VERSION <= GTA3_PS2_160
	static void Init(void);
#endif
	static void GivePlayerRemoteControlledCar(CToyCarPlace place, float rot, uint16 model);
	static void TakeRemoteControlledCarFromPlayer(void);
};

#endif // __GTA_REMOTE_H__
