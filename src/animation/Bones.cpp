#include "common.h"
#include "PedModelInfo.h"
#include "Bones.h"
#include "ValueTable.h"

#ifdef PED_SKIN

static const ValueRow<int, int> BonesForNodes[] = {
	{ PED_TORSO, BONE_waist },
	{ PED_MID, BONE_torso },
	// this is what Xbox/Mobile use
	//		return BONE_mid;	// this is what PS2/PC use
	{ PED_HEAD, BONE_head },
	{ PED_UPPERARML, BONE_upperarml },
	{ PED_UPPERARMR, BONE_upperarmr },
	{ PED_HANDL, BONE_Lhand },
	{ PED_HANDR, BONE_Rhand },
	{ PED_UPPERLEGL, BONE_upperlegl },
	{ PED_UPPERLEGR, BONE_upperlegr },
	{ PED_FOOTL, BONE_footl },
	{ PED_FOOTR, BONE_footr },
	{ PED_LOWERLEGR, BONE_lowerlegl },
};

int
ConvertPedNode2BoneTag(int node)
{
	return FindValue<int, int>(BonesForNodes, node, -1);
}

static const ValueRow<int, const char*> NamesForBones[] = {
	{ BONE_waist, "Swaist" },
	{ BONE_upperlegr, "Supperlegr" },
	{ BONE_lowerlegr, "Slowerlegr" },
	{ BONE_footr, "Sfootr" },
	{ BONE_upperlegl, "Supperlegl" },
	{ BONE_lowerlegl, "Slowerlegl" },
	{ BONE_footl, "Sfootl" },
	{ BONE_mid, "Smid" },
	{ BONE_torso, "Storso" },
	{ BONE_head, "Shead" },
	{ BONE_upperarmr, "Supperarmr" },
	{ BONE_lowerarmr, "Slowerarmr" },
	{ BONE_Rhand, "SRhand" },
	{ BONE_upperarml, "Supperarml" },
	{ BONE_lowerarml, "Slowerarml" },
	{ BONE_Lhand, "SLhand" },
};

const char*
ConvertBoneTag2BoneName(int tag)
{
	return FindValue<int, const char*>(NamesForBones, tag, nil);
}

#endif
