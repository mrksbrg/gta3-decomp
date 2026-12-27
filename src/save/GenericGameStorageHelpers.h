#pragma once

#ifdef FIX_INCOMPATIBLE_SAVES
enum
{
	SAVE_TYPE_NONE = 0,
	SAVE_TYPE_32_BIT = 1,
	SAVE_TYPE_64_BIT = 2,
	SAVE_TYPE_MSVC = 4,
	SAVE_TYPE_GCC = 8,
};

void FixGarages(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size);
void FixCranes(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size);
void FixPickups(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size);
void FixPhoneInfo(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size);
void FixZones(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size);
void FixParticles(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size);
#endif
