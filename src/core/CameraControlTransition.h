#pragma once

void CheckJumpCuts(CCamera *cam, int16 ReqMode, bool stairs, bool &switchByJumpCut);
void StartTransitionOrJumpCut(CCamera *cam, int16 ReqMode, bool switchByJumpCut);
