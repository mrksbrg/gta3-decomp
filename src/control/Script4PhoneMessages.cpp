#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "AnimBlendAssociation.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "General.h"
#include "Heli.h"
#include "Hud.h"
#include "ParticleObject.h"
#include "Phones.h"
#include "Pools.h"
#include "RpAnimBlend.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "World.h"
#include "Zones.h"

int8 CRunningScript::Set6RepeatedPhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text5 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text6 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], { text1, text2, text3, text4, text5, text6 });
	return 0;
}

int8 CRunningScript::Set6PhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text5 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text6 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], { text1, text2, text3, text4, text5, text6 });
	return 0;
}

int8 CRunningScript::Set5RepeatedPhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text5 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], { text1, text2, text3, text4, text5, nil });
	return 0;
}

int8 CRunningScript::Set5PhoneMessages()
{
	CollectParameters(&m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text3 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text4 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	wchar* text5 = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], { text1, text2, text3, text4, text5, nil });
	return 0;
}
