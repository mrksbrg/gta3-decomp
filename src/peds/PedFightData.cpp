#include "common.h"
#include "main.h"
#include "RpAnimBlend.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendAssociation.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "Darkel.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "General.h"
#include "Object.h"
#include "Pad.h"
#include "Particle.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Stats.h"
#include "TempColModels.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "WaterLevel.h"
#include "World.h"

extern FightMove tFightMoves[NUM_FIGHTMOVES];

static void
ReadHitLevel(FightMove &move, char hitLevel)
{
	switch (hitLevel) {
		case 'G':
			move.hitLevel = HITLEVEL_GROUND;
			break;
		case 'H':
			move.hitLevel = HITLEVEL_HIGH;
			break;
		case 'L':
			move.hitLevel = HITLEVEL_LOW;
			break;
		case 'M':
			move.hitLevel = HITLEVEL_MEDIUM;
			break;
		case 'N':
			move.hitLevel = HITLEVEL_NULL;
			break;
		default:
			break;
	}
}

static void
ReadLine(char *line, size_t &bp, size_t buflen)
{
	int linelen;

	for (linelen = 0; work_buff[bp] != '\n' && bp < buflen; bp++) {
		line[linelen++] = work_buff[bp];
	}
	bp++;
	line[linelen] = '\0';
}

static void
FindFightAnim(FightMove &move, const char *animName)
{
	CAnimBlendAssociation *animAssoc;

	if (strcmp(animName, "null") != 0) {
		animAssoc = CAnimManager::GetAnimAssociation(ASSOCGRP_STD, animName);
		move.animId = (AnimationId)animAssoc->animId;
	} else {
		move.animId = ANIM_STD_WALK;
	}
}

void
CPed::LoadFightData(void)
{
	float startFireTime, endFireTime, comboFollowOnTime, strikeRadius;
	int damage, flags;
	char line[256], moveName[32], animName[32], hitLevel;
	int moveId = 0;

	size_t bp, buflen;
	int lp;

	buflen = CFileMgr::LoadFile("DATA\\fistfite.dat", work_buff, sizeof(work_buff), "r");

	for (bp = 0; bp < buflen; ) {
		// read file line by line
		ReadLine(line, bp, buflen);

		// skip white space
		for (lp = 0; line[lp] <= ' ' && line[lp] != '\0'; lp++);

		if (line[lp] == '\0' ||
			line[lp] == '#')
			continue;

		sscanf(
			&line[lp],
			"%s %f %f %f %f %c %s %d %d",
			moveName,
			&startFireTime,
			&endFireTime,
			&comboFollowOnTime,
			&strikeRadius,
			&hitLevel,
			animName,
			&damage,
			&flags);

		if (strncmp(moveName, "ENDWEAPONDATA", 13) == 0)
			return;

		tFightMoves[moveId].startFireTime = startFireTime / 30.0f;
		tFightMoves[moveId].endFireTime = endFireTime / 30.0f;
		tFightMoves[moveId].comboFollowOnTime = comboFollowOnTime / 30.0f;
		tFightMoves[moveId].strikeRadius = strikeRadius;
		tFightMoves[moveId].damage = damage;
		tFightMoves[moveId].flags = flags;

		ReadHitLevel(tFightMoves[moveId], hitLevel);

		FindFightAnim(tFightMoves[moveId], animName);
		moveId++;
	}
}
