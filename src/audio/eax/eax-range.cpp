#include "common.h"
#include "eax-util.h"

static bool IsOutOfRange(long value, long min, long max)
{
	return value < min || value > max;
}

static bool IsFloatOutOfRange(float value, float min, float max)
{
	return value < min || value > max;
}

static bool AreRoomLevelsInRange(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if ( IsOutOfRange(lpEAX3LP->lRoom, EAXLISTENER_MINROOM, EAXLISTENER_MAXROOM) )
		return false;

	if ( IsOutOfRange(lpEAX3LP->lRoomHF, EAXLISTENER_MINROOMHF, EAXLISTENER_MAXROOMHF) )
		return false;

	if ( IsOutOfRange(lpEAX3LP->lRoomLF, EAXLISTENER_MINROOMLF, EAXLISTENER_MAXROOMLF) )
		return false;

	return true;
}

static bool IsDecayInRange(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if ( (lpEAX3LP->flDecayTime < EAXLISTENER_MINDECAYTIME) || (lpEAX3LP->flDecayTime > EAXLISTENER_MAXDECAYTIME) )
		return false;

	if ( (lpEAX3LP->flDecayHFRatio < EAXLISTENER_MINDECAYHFRATIO) || (lpEAX3LP->flDecayHFRatio > EAXLISTENER_MAXDECAYHFRATIO) )
		return false;

	if ( (lpEAX3LP->flDecayLFRatio < EAXLISTENER_MINDECAYLFRATIO) || (lpEAX3LP->flDecayLFRatio > EAXLISTENER_MAXDECAYLFRATIO) )
		return false;

	return true;
}

static bool IsEnvironmentInRange(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if ( (lpEAX3LP->ulEnvironment < EAXLISTENER_MINENVIRONMENT) || (lpEAX3LP->ulEnvironment > EAXLISTENER_MAXENVIRONMENT) )
		return false;

	if ( (lpEAX3LP->flEnvironmentSize < EAXLISTENER_MINENVIRONMENTSIZE) || (lpEAX3LP->flEnvironmentSize > EAXLISTENER_MAXENVIRONMENTSIZE) )
		return false;

	if ( (lpEAX3LP->flEnvironmentDiffusion < EAXLISTENER_MINENVIRONMENTDIFFUSION) || (lpEAX3LP->flEnvironmentDiffusion > EAXLISTENER_MAXENVIRONMENTDIFFUSION) )
		return false;

	return true;
}

static bool AreReflectionsInRange(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if ( IsOutOfRange(lpEAX3LP->lReflections, EAXLISTENER_MINREFLECTIONS, EAXLISTENER_MAXREFLECTIONS) )
		return false;

	if ( IsFloatOutOfRange(lpEAX3LP->flReflectionsDelay, EAXLISTENER_MINREFLECTIONSDELAY, EAXLISTENER_MAXREFLECTIONSDELAY) )
		return false;

	return true;
}

static bool IsReverbInRange(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if ( (lpEAX3LP->lReverb < EAXLISTENER_MINREVERB) || (lpEAX3LP->lReverb > EAXLISTENER_MAXREVERB) )
		return false;

	if ( (lpEAX3LP->flReverbDelay < EAXLISTENER_MINREVERBDELAY) || (lpEAX3LP->flReverbDelay > EAXLISTENER_MAXREVERBDELAY) )
		return false;

	return true;
}

static bool IsEchoInRange(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if ( (lpEAX3LP->flEchoTime < EAXLISTENER_MINECHOTIME) || (lpEAX3LP->flEchoTime > EAXLISTENER_MAXECHOTIME) )
		return false;

	if ( (lpEAX3LP->flEchoDepth < EAXLISTENER_MINECHODEPTH) || (lpEAX3LP->flEchoDepth > EAXLISTENER_MAXECHODEPTH) )
		return false;

	return true;
}

static bool IsModulationInRange(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if ( (lpEAX3LP->flModulationTime < EAXLISTENER_MINMODULATIONTIME) || (lpEAX3LP->flModulationTime > EAXLISTENER_MAXMODULATIONTIME) )
		return false;

	if ( (lpEAX3LP->flModulationDepth < EAXLISTENER_MINMODULATIONDEPTH) || (lpEAX3LP->flModulationDepth > EAXLISTENER_MAXMODULATIONDEPTH) )
		return false;

	return true;
}

static bool AreFrequenciesInRange(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if ( (lpEAX3LP->flAirAbsorptionHF < EAXLISTENER_MINAIRABSORPTIONHF) || (lpEAX3LP->flAirAbsorptionHF > EAXLISTENER_MAXAIRABSORPTIONHF) )
		return false;

	if ( (lpEAX3LP->flHFReference < EAXLISTENER_MINHFREFERENCE) || (lpEAX3LP->flHFReference > EAXLISTENER_MAXHFREFERENCE) )
		return false;

	if ( (lpEAX3LP->flLFReference < EAXLISTENER_MINLFREFERENCE) || (lpEAX3LP->flLFReference > EAXLISTENER_MAXLFREFERENCE) )
		return false;

	return true;
}

/*
	CheckEAX3LP
	Checks that the parameters in the EAX 3 Listener Properties structure are in-range
*/
static bool
AreOtherValuesInRange(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if (!IsEchoInRange(lpEAX3LP))
		return false;

	if (!IsModulationInRange(lpEAX3LP))
		return false;

	if (!AreFrequenciesInRange(lpEAX3LP))
		return false;

	if ( (lpEAX3LP->flRoomRolloffFactor < EAXLISTENER_MINROOMROLLOFFFACTOR) || (lpEAX3LP->flRoomRolloffFactor > EAXLISTENER_MAXROOMROLLOFFFACTOR) )
		return false;

	if (lpEAX3LP->ulFlags & EAXLISTENERFLAGS_RESERVED)
		return false;

	return true;
}

bool CheckEAX3LP(LPEAXLISTENERPROPERTIES lpEAX3LP)
{
	if (!AreRoomLevelsInRange(lpEAX3LP))
		return false;

	if (!IsEnvironmentInRange(lpEAX3LP))
		return false;

	if (!IsDecayInRange(lpEAX3LP))
		return false;

	if (!AreReflectionsInRange(lpEAX3LP))
		return false;

	if (!IsReverbInRange(lpEAX3LP))
		return false;

	return AreOtherValuesInRange(lpEAX3LP);
}
