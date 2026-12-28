#include "common.h"

#if defined _WIN32 && !defined __MINGW32__
#if defined __MWERKS__
#include <wctype.h>
#else
#include "ctype.h"
#endif
#else
#include <cwctype>
#endif

#include "General.h"
#include "RwHelper.h"
#include "ModelInfo.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "AnimBlendAssocGroup.h"

static bool
AreBothAtEnd(char c1, char c2)
{
	return c1 == '\0' && c2 == '\0';
}

static bool
AreBothDigits(char c1, char c2)
{
#ifndef ASCII_STRCMP
	return isdigit(c1) && isdigit(c2);
#else
	return __ascii_isdigit(c1) && __ascii_isdigit(c2);
#endif
}

bool
strcmpIgnoringDigits(const char *s1, const char *s2)
{
	char c1, c2;

	for(;;){
		c1 = *s1;
		c2 = *s2;
		if(c1) s1++;
		if(c2) s2++;
		if(AreBothAtEnd(c1, c2)) return true;
		if(AreBothDigits(c1, c2))
			continue;
#ifndef ASCII_STRCMP
		c1 = toupper(c1);
		c2 = toupper(c2);
#else
		c1 = __ascii_toupper(c1);
		c2 = __ascii_toupper(c2);
#endif

		if(c1 != c2)
			return false;
	}
}
