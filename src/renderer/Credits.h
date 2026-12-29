#ifndef __GTA_CREDITS_H__
#define __GTA_CREDITS_H__

// How wide and how high a line of the credits is
struct CCreditScale
{
	float scaleX;
	float scaleY;
};

class CCredits
{
	static bool bCreditsGoing;
	static uint32 CreditsStartTime;
public:
	static void Init(void);
	static void Start(void);
	static void Stop(void);
	static bool AreCreditsDone(void);
	static void Render(void);
	static void PrintCreditSpace(float space, uint32 &line);
	static void PrintCreditText(const CCreditScale &scale, wchar *text, uint32 &lineoffset, float scrolloffset);
};

#endif // __GTA_CREDITS_H__
