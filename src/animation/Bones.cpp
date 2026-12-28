#include "common.h"
#include "PedModelInfo.h"
#include "Bones.h"
#include "ValueTable.h"

#ifdef PED_SKIN

static const ValueRow<int, int> BonesOfPedNodes[] = {
	{ PED_TORSO, BONE_waist },
	{ PED_MID, BONE_torso },	// this is what Xbox/Mobile use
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
	return FindValue<int, int>(BonesOfPedNodes, node, -1);
}

const char*
ConvertBoneTag2BoneName(int tag)
{
	switch(tag){
	case BONE_waist:	return "Swaist";
	case BONE_upperlegr:	return "Supperlegr";
	case BONE_lowerlegr:	return "Slowerlegr";
	case BONE_footr:	return "Sfootr";
	case BONE_upperlegl:	return "Supperlegl";
	case BONE_lowerlegl:	return "Slowerlegl";
	case BONE_footl:	return "Sfootl";
	case BONE_mid:	return "Smid";
	case BONE_torso:	return "Storso";
	case BONE_head:	return "Shead";
	case BONE_upperarmr:	return "Supperarmr";
	case BONE_lowerarmr:	return "Slowerarmr";
	case BONE_Rhand:	return "SRhand";
	case BONE_upperarml:	return "Supperarml";
	case BONE_lowerarml:	return "Slowerarml";
	case BONE_Lhand:	return "SLhand";
	}
	return nil;
}

#endif
