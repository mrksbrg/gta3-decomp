#pragma once

#ifdef GTA_SCRIPT_COLLECTIVE

void DecideByCommand(CPed* pPed, int32 command, bool& result, bool& decided);
void JudgeMember(CPed* pPed, int32 command, bool in_area, bool& result);

#endif
