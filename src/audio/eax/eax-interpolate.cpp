#include "eax-util.h"
#include <math.h>

// Function prototypes used by EAX3ListenerInterpolate
void Clamp(EAXVECTOR *eaxVector);
bool CheckEAX3LP(LPEAXLISTENERPROPERTIES lpEAX3LP);

/***********************************************************************************************\
*
* Definition of the EAXMorph function - EAX3ListenerInterpolate
*
\***********************************************************************************************/

static float BlendLogarithmic(float start, float finish, float flInvRatio, float flRatio)
{
	if (start == finish)
		return start;
	else
		return (float)exp( (log(start) * flInvRatio) + (log(finish) * flRatio) );
}

static float BlendLinear(float start, float finish, float flInvRatio, float flRatio)
{
	if (start == finish)
		return start;
	else
		return (start * flInvRatio) + (finish * flRatio);
}

static long BlendLevel(long start, long finish, float flInvRatio, float flRatio)
{
	if (start == finish)
		return start;
	else
		return (int)( ((float)start * flInvRatio) + ((float)finish * flRatio) );
}

static float BlendDelay(float start, float finish, float flInvRatio, float flRatio)
{
	if (start == finish)
		return start;
	else
		return (float)exp( (log(start+0.0001f) * flInvRatio) + (log(finish+0.0001f) * flRatio) );
}

static void BlendPan(const EAXVECTOR &start, const EAXVECTOR &finish, float flInvRatio, EAXVECTOR &result)
{
	EAXVECTOR StartVector, FinalVector;

	StartVector = start;
	FinalVector = finish;

	Clamp(&StartVector);
	Clamp(&FinalVector);

	if (start.x == finish.x)
		result.x = start.x;
	else
		result.x = FinalVector.x + (flInvRatio * (StartVector.x - FinalVector.x));

	if (start.y == finish.y)
		result.y = start.y;
	else
		result.y = FinalVector.y + (flInvRatio * (StartVector.y - FinalVector.y));

	if (start.z == finish.z)
		result.z = start.z;
	else
		result.z = FinalVector.z + (flInvRatio * (StartVector.z - FinalVector.z));
}

/*
	EAX3ListenerInterpolate
	lpStart			- Initial EAX 3 Listener parameters
	lpFinish		- Final EAX 3 Listener parameters
	flRatio			- Ratio Destination : Source (0.0 == Source, 1.0 == Destination)
	lpResult		- Interpolated EAX 3 Listener parameters
	bCheckValues	- Check EAX 3.0 parameters are in range, default = false (no checking)
*/
bool EAX3ListenerInterpolate(LPEAXLISTENERPROPERTIES lpStart, LPEAXLISTENERPROPERTIES lpFinish,
						float flRatio, LPEAXLISTENERPROPERTIES lpResult, bool bCheckValues)
{
	float flInvRatio;

	if (bCheckValues)
	{
		if (!CheckEAX3LP(lpStart))
			return false;

		if (!CheckEAX3LP(lpFinish))
			return false;
	}

	if (flRatio >= 1.0f)
	{
		memcpy(lpResult, lpFinish, sizeof(EAXLISTENERPROPERTIES));
		return true;
	}
	else if (flRatio <= 0.0f)
	{
		memcpy(lpResult, lpStart, sizeof(EAXLISTENERPROPERTIES));
		return true;
	}

	flInvRatio = (1.0f - flRatio);

	// Environment
	lpResult->ulEnvironment = 26;	// (UNDEFINED environment)

	// Environment Size
	lpResult->flEnvironmentSize = BlendLogarithmic(lpStart->flEnvironmentSize, lpFinish->flEnvironmentSize, flInvRatio, flRatio);
	
	// Environment Diffusion
	lpResult->flEnvironmentDiffusion = BlendLinear(lpStart->flEnvironmentDiffusion, lpFinish->flEnvironmentDiffusion, flInvRatio, flRatio);
	
	// Room
	lpResult->lRoom = BlendLevel(lpStart->lRoom, lpFinish->lRoom, flInvRatio, flRatio);
	
	// Room HF
	lpResult->lRoomHF = BlendLevel(lpStart->lRoomHF, lpFinish->lRoomHF, flInvRatio, flRatio);
	
	// Room LF
	lpResult->lRoomLF = BlendLevel(lpStart->lRoomLF, lpFinish->lRoomLF, flInvRatio, flRatio);
	
	// Decay Time
	lpResult->flDecayTime = BlendLogarithmic(lpStart->flDecayTime, lpFinish->flDecayTime, flInvRatio, flRatio);
	
	// Decay HF Ratio
	lpResult->flDecayHFRatio = BlendLogarithmic(lpStart->flDecayHFRatio, lpFinish->flDecayHFRatio, flInvRatio, flRatio);
	
	// Decay LF Ratio
	lpResult->flDecayLFRatio = BlendLogarithmic(lpStart->flDecayLFRatio, lpFinish->flDecayLFRatio, flInvRatio, flRatio);
	
	// Reflections
	lpResult->lReflections = BlendLevel(lpStart->lReflections, lpFinish->lReflections, flInvRatio, flRatio);
	
	// Reflections Delay
	lpResult->flReflectionsDelay = BlendDelay(lpStart->flReflectionsDelay, lpFinish->flReflectionsDelay, flInvRatio, flRatio);

	// Reflections Pan

	// To interpolate the vector correctly we need to ensure that both the initial and final vectors vectors are clamped to a length of 1.0f
	BlendPan(lpStart->vReflectionsPan, lpFinish->vReflectionsPan, flInvRatio, lpResult->vReflectionsPan);
	
	// Reverb
	lpResult->lReverb = BlendLevel(lpStart->lReverb, lpFinish->lReverb, flInvRatio, flRatio);
	
	// Reverb Delay
	lpResult->flReverbDelay = BlendDelay(lpStart->flReverbDelay, lpFinish->flReverbDelay, flInvRatio, flRatio);
	
	// Reverb Pan

	// To interpolate the vector correctly we need to ensure that both the initial and final vectors are clamped to a length of 1.0f	
	BlendPan(lpStart->vReverbPan, lpFinish->vReverbPan, flInvRatio, lpResult->vReverbPan);
	
	// Echo Time
	lpResult->flEchoTime = BlendLogarithmic(lpStart->flEchoTime, lpFinish->flEchoTime, flInvRatio, flRatio);
	
	// Echo Depth
	lpResult->flEchoDepth = BlendLinear(lpStart->flEchoDepth, lpFinish->flEchoDepth, flInvRatio, flRatio);

	// Modulation Time
	lpResult->flModulationTime = BlendLogarithmic(lpStart->flModulationTime, lpFinish->flModulationTime, flInvRatio, flRatio);
	
	// Modulation Depth
	lpResult->flModulationDepth = BlendLinear(lpStart->flModulationDepth, lpFinish->flModulationDepth, flInvRatio, flRatio);
	
	// Air Absorption HF
	lpResult->flAirAbsorptionHF = BlendLinear(lpStart->flAirAbsorptionHF, lpFinish->flAirAbsorptionHF, flInvRatio, flRatio);
	
	// HF Reference
	lpResult->flHFReference = BlendLogarithmic(lpStart->flHFReference, lpFinish->flHFReference, flInvRatio, flRatio);
	
	// LF Reference
	lpResult->flLFReference = BlendLogarithmic(lpStart->flLFReference, lpFinish->flLFReference, flInvRatio, flRatio);
	
	// Room Rolloff Factor
	lpResult->flRoomRolloffFactor = BlendLinear(lpStart->flRoomRolloffFactor, lpFinish->flRoomRolloffFactor, flInvRatio, flRatio);
	
	// Flags
	lpResult->ulFlags = (lpStart->ulFlags & lpFinish->ulFlags);

	// Clamp Delays
	if (lpResult->flReflectionsDelay > EAXLISTENER_MAXREFLECTIONSDELAY)
		lpResult->flReflectionsDelay = EAXLISTENER_MAXREFLECTIONSDELAY;

	if (lpResult->flReverbDelay > EAXLISTENER_MAXREVERBDELAY)
		lpResult->flReverbDelay = EAXLISTENER_MAXREVERBDELAY;

	return true;
}
