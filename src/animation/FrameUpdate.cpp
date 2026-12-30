#include "common.h"

#include "NodeName.h"
#include "VisibilityPlugins.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendAssociation.h"
#include "RpAnimBlend.h"

CAnimBlendClumpData *gpAnimBlendClump;

// PS2 names without "NonSkinned"
void FrameUpdateCallBackNonSkinned(AnimBlendFrameData *frame, void *arg);
void FrameUpdateCallBackWithVelocityExtractionNonSkinned(AnimBlendFrameData *frame, void *arg);
void FrameUpdateCallBackWith3dVelocityExtractionNonSkinned(AnimBlendFrameData *frame, void *arg);

void FrameUpdateCallBackSkinned(AnimBlendFrameData *frame, void *arg);
void FrameUpdateCallBackWithVelocityExtractionSkinned(AnimBlendFrameData *frame, void *arg);
void FrameUpdateCallBackWith3dVelocityExtractionSkinned(AnimBlendFrameData *frame, void *arg);


static bool
HasMovingSequence(CAnimBlendNode *node)
{
	return node->sequence && node->sequence->HasTranslation();
}

static bool
IsTranslated(CAnimBlendNode *node)
{
	return HasMovingSequence(node) && node->association->HasTranslation();
}

static void
AddCurrentTranslation(CAnimBlendNode *node, float totalBlendAmount, CVector &vec, CVector &cur)
{
	if(IsTranslated(node)){
		node->GetCurrentTranslation(vec, 1.0f-totalBlendAmount);
		cur += vec;
	}
}

static void
SetRotation(RwMatrix *mat, CQuaternion &rot)
{
	RwMatrixSetIdentity(mat);
	rot.Normalise();
	rot.Get(mat);
}

static void
AddPartialBlendAmounts(AnimBlendFrameUpdateData *updateData, float &totalBlendAmount)
{
	CAnimBlendNode **node;

	if(updateData->foobar)
		for(node = updateData->nodes; *node; node++)
			if((*node)->sequence && (*node)->association->IsPartial())
				totalBlendAmount += (*node)->association->blendAmount;
}

static void
ApplyRotation(AnimBlendFrameData *frame, RwMatrix *mat, CQuaternion &rot)
{
	if((frame->flag & AnimBlendFrameData::IGNORE_ROTATION) == 0){
		SetRotation(mat, rot);
	}
}

static bool
CanTranslate(AnimBlendFrameData *frame)
{
	return (frame->flag & AnimBlendFrameData::IGNORE_TRANSLATION) == 0;
}

static void
ApplyRotationAndTranslation(AnimBlendFrameData *frame, CVector &pos, CQuaternion &rot, RwMatrix *mat)
{
	ApplyRotation(frame, mat, rot);

	if(CanTranslate(frame)){
		mat->pos.x = pos.x;
		mat->pos.y = pos.y;
		mat->pos.z = pos.z;
		mat->pos.x += frame->resetPos.x;
		mat->pos.y += frame->resetPos.y;
		mat->pos.z += frame->resetPos.z;
	}
}

static void
ExtractVelocityNonSkinned(AnimBlendFrameData *frame, void *arg)
{
	if(frame->flag & AnimBlendFrameData::VELOCITY_EXTRACTION_3D)
		FrameUpdateCallBackWith3dVelocityExtractionNonSkinned(frame, arg);
	else
		FrameUpdateCallBackWithVelocityExtractionNonSkinned(frame, arg);
}

static void
AddRotation(CQuaternion &rot, const CQuaternion &q)
{
#ifdef FIX_BUGS
	if(DotProduct(rot, q) < 0.0f)
		rot -= q;
	else
#endif
		rot += q;
}

static bool
IsMovingClump(AnimBlendFrameData *frame)
{
	return frame->flag & AnimBlendFrameData::VELOCITY_EXTRACTION &&
		gpAnimBlendClump->velocity2d;
}

void
FrameUpdateCallBackNonSkinned(AnimBlendFrameData *frame, void *arg)
{
	CVector vec, pos(0.0f, 0.0f, 0.0f);
	CQuaternion q, rot(0.0f, 0.0f, 0.0f, 0.0f);
	float totalBlendAmount = 0.0f;
	RwMatrix *mat = RwFrameGetMatrix(frame->frame);
	CAnimBlendNode **node;
	AnimBlendFrameUpdateData *updateData = (AnimBlendFrameUpdateData*)arg;

	if(IsMovingClump(frame)){
		ExtractVelocityNonSkinned(frame, arg);
		return;
	}

	AddPartialBlendAmounts(updateData, totalBlendAmount);

	for(node = updateData->nodes; *node; node++){
		if((*node)->sequence){
			(*node)->Update(vec, q, 1.0f-totalBlendAmount);
			if((*node)->sequence->HasTranslation())
				pos += vec;
			AddRotation(rot, q);
		}
		++*node;
	}

	ApplyRotationAndTranslation(frame, pos, rot, mat);
	RwMatrixUpdate(mat);
}

static void
AddRestHeight(RwV3d &pos, AnimBlendFrameData *frame)
{
	if(pos.z >= -0.8f) {
		if(pos.z < -0.4f)
			pos.z += (2.5f * pos.z + 2.0f) * frame->resetPos.z;
		else
			pos.z += frame->resetPos.z;
	}
}

static void
AddLoopedVelocity(bool looped, float endx, float endy)
{
	if(looped){
		gpAnimBlendClump->velocity2d->x += endx;
		gpAnimBlendClump->velocity2d->y += endy;
	}
}

static void
AddTranslation2d(CAnimBlendNode *node, const CVector &vec, float &transx, float &transy)
{
	transy += vec.y;
	if(node->association->HasXTranslation())
		transx += vec.x;
}

static void
AddXTranslation(CAnimBlendNode *node, const CVector &vec, float &x)
{
	if(node->association->HasXTranslation())
		x += vec.x;
}

static void
AddXYTranslation(CAnimBlendNode *node, const CVector &vec, float &x, float &y)
{
	y += vec.y;
	AddXTranslation(node, vec, x);
}

struct CAnimMotion2d
{
	float transx;
	float transy;
	float curx;
	float cury;
	float endx;
	float endy;
	bool looped;
};

static void
ExtractVelocity2d(AnimBlendFrameData *frame, RwMatrix *mat, const CVector &pos, const CAnimMotion2d &motion)
{
	if(CanTranslate(frame)){
		gpAnimBlendClump->velocity2d->x = motion.transx - motion.curx;
		gpAnimBlendClump->velocity2d->y = motion.transy - motion.cury;
		AddLoopedVelocity(motion.looped, motion.endx, motion.endy);
		mat->pos.x = pos.x - motion.transx;
		mat->pos.y = pos.y - motion.transy;
		mat->pos.z = pos.z;
		AddRestHeight(mat->pos, frame);
		mat->pos.x += frame->resetPos.x;
		mat->pos.y += frame->resetPos.y;
	}
}

static void
AddCurrentTranslation2d(CAnimBlendNode *node, float totalBlendAmount, float &curx, float &cury)
{
	CVector vec;

	if(IsTranslated(node)){
		node->GetCurrentTranslation(vec, 1.0f-totalBlendAmount);
		AddXYTranslation(node, vec, curx, cury);
	}
}

// What the nodes of an animation add up to on the ground
struct ExtractedMotion2d
{
	CVector pos;
	float transx;
	float transy;
	float endx;
	float endy;
	bool looped;
};

struct NodeUpdate
{
	float totalBlendAmount;
	bool nodelooped;
};

static void
AddNodeTranslation2d(CAnimBlendNode **node, CVector &vec, const NodeUpdate &update, ExtractedMotion2d &motion)
{
	motion.pos += vec;
	if((*node)->association->HasTranslation()){
		AddTranslation2d(*node, vec, motion.transx, motion.transy);
		motion.looped |= update.nodelooped;
		if(update.nodelooped){
			(*node)->GetEndTranslation(vec, 1.0f-update.totalBlendAmount);
			AddXYTranslation(*node, vec, motion.endx, motion.endy);
		}
	}
}

void
FrameUpdateCallBackWithVelocityExtractionNonSkinned(AnimBlendFrameData *frame, void *arg)
{
	CVector vec;
	CQuaternion q, rot(0.0f, 0.0f, 0.0f, 0.0f);
	float totalBlendAmount = 0.0f;
	float curx = 0.0f, cury = 0.0f;
	ExtractedMotion2d motion = { CVector(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f, 0.0f, false };
	RwMatrix *mat = RwFrameGetMatrix(frame->frame);
	CAnimBlendNode **node;
	AnimBlendFrameUpdateData *updateData = (AnimBlendFrameUpdateData*)arg;

	AddPartialBlendAmounts(updateData, totalBlendAmount);

	for(node = updateData->nodes; *node; node++)
		AddCurrentTranslation2d(*node, totalBlendAmount, curx, cury);

	for(node = updateData->nodes; *node; node++){
		if((*node)->sequence){
			bool nodelooped = (*node)->Update(vec, q, 1.0f-totalBlendAmount);
			AddRotation(rot, q);
			if((*node)->sequence->HasTranslation())
				AddNodeTranslation2d(node, vec, { totalBlendAmount, nodelooped }, motion);
		}
		++*node;
	}

	ApplyRotation(frame, mat, rot);

	ExtractVelocity2d(frame, mat, motion.pos, { motion.transx, motion.transy, curx, cury, motion.endx, motion.endy, motion.looped });
	RwMatrixUpdate(mat);
}

static void
SetVelocity3d(const CVector &trans, const CVector &cur, const CVector &end, bool looped)
{
	*gpAnimBlendClump->velocity3d = trans - cur;
	if(looped)
		*gpAnimBlendClump->velocity3d += end;
}

// What the nodes of an animation add up to
struct ExtractedMotion3d
{
	CVector pos;
	CVector trans;
	CVector end;
	bool looped;
};

static void
AddNodeMotion3d(CAnimBlendNode **node, float totalBlendAmount, CQuaternion &rot, ExtractedMotion3d &motion)
{
	CVector vec;
	CQuaternion q;

	if(!(*node)->sequence)
		return;
	bool nodelooped = (*node)->Update(vec, q, 1.0f-totalBlendAmount);
	AddRotation(rot, q);
	if((*node)->sequence->HasTranslation()){
		motion.pos += vec;
		if((*node)->association->HasTranslation()){
			motion.trans += vec;
			motion.looped |= nodelooped;
			if(nodelooped){
				(*node)->GetEndTranslation(vec, 1.0f-totalBlendAmount);
				motion.end += vec;
			}
		}
	}
}

// original code uses do loops?
void
FrameUpdateCallBackWith3dVelocityExtractionNonSkinned(AnimBlendFrameData *frame, void *arg)
{
	CVector vec;
	CQuaternion rot(0.0f, 0.0f, 0.0f, 0.0f);
	float totalBlendAmount = 0.0f;
	CVector cur(0.0f, 0.0f, 0.0f);
	ExtractedMotion3d motion = { CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.0f, 0.0f), false };
	RwMatrix *mat = RwFrameGetMatrix(frame->frame);
	CAnimBlendNode **node;
	AnimBlendFrameUpdateData *updateData = (AnimBlendFrameUpdateData*)arg;

	AddPartialBlendAmounts(updateData, totalBlendAmount);

	for(node = updateData->nodes; *node; node++)
		AddCurrentTranslation(*node, totalBlendAmount, vec, cur);

	for(node = updateData->nodes; *node; node++){
		AddNodeMotion3d(node, totalBlendAmount, rot, motion);
		++*node;
	}

	ApplyRotation(frame, mat, rot);

	if(CanTranslate(frame)){
		SetVelocity3d(motion.trans, cur, motion.end, motion.looped);
		mat->pos.x = (motion.pos - motion.trans).x + frame->resetPos.x;
		mat->pos.y = (motion.pos - motion.trans).y + frame->resetPos.y;
		mat->pos.z = (motion.pos - motion.trans).z + frame->resetPos.z;
	}
	RwMatrixUpdate(mat);
}

#ifdef PED_SKIN

static void
SetRotation(RpHAnimStdInterpFrame *xform, CQuaternion &rot)
{
	rot.Normalise();
	xform->q.imag.x = rot.x;
	xform->q.imag.y = rot.y;
	xform->q.imag.z = rot.z;
	xform->q.real = rot.w;
}

static void
ExtractVelocitySkinned(AnimBlendFrameData *frame, void *arg)
{
	if(frame->flag & AnimBlendFrameData::VELOCITY_EXTRACTION_3D)
		FrameUpdateCallBackWith3dVelocityExtractionSkinned(frame, arg);
	else
		FrameUpdateCallBackWithVelocityExtractionSkinned(frame, arg);
}

static void
ApplyTranslation(AnimBlendFrameData *frame, const CVector &pos, RpHAnimStdInterpFrame *xform)
{
	if(CanTranslate(frame)){
		xform->t.x = pos.x;
		xform->t.y = pos.y;
		xform->t.z = pos.z;
		xform->t.x += frame->resetPos.x;
		xform->t.y += frame->resetPos.y;
		xform->t.z += frame->resetPos.z;
	}
}

static void
ApplyRotationSkinned(AnimBlendFrameData *frame, RpHAnimStdInterpFrame *xform, CQuaternion &rot)
{
	if((frame->flag & AnimBlendFrameData::IGNORE_ROTATION) == 0){
		SetRotation(xform, rot);
	}
}

void
FrameUpdateCallBackSkinned(AnimBlendFrameData *frame, void *arg)
{
	CVector vec, pos(0.0f, 0.0f, 0.0f);
	CQuaternion q, rot(0.0f, 0.0f, 0.0f, 0.0f);
	float totalBlendAmount = 0.0f;
	RpHAnimStdInterpFrame *xform = frame->hanimFrame;
	CAnimBlendNode **node;
	AnimBlendFrameUpdateData *updateData = (AnimBlendFrameUpdateData*)arg;

	if(frame->flag & AnimBlendFrameData::VELOCITY_EXTRACTION &&
	   gpAnimBlendClump->velocity2d){
		ExtractVelocitySkinned(frame, arg);
		return;
	}

	AddPartialBlendAmounts(updateData, totalBlendAmount);

	for(node = updateData->nodes; *node; node++){
		if((*node)->sequence){
			(*node)->Update(vec, q, 1.0f-totalBlendAmount);
			if((*node)->sequence->HasTranslation())
				pos += vec;
#ifdef FIX_BUGS
			if(DotProduct(rot, q) < 0.0f)
				rot -= q;
			else
#endif
				rot += q;
		}
		++*node;
	}

	ApplyRotationSkinned(frame, xform, rot);

	ApplyTranslation(frame, pos, xform);
}

static void
RaiseToResetPos(RpHAnimStdInterpFrame *xform, AnimBlendFrameData *frame)
{
	if(xform->t.z >= -0.8f) {
		if(xform->t.z < -0.4f)
			xform->t.z += (2.5f * xform->t.z + 2.0f) * frame->resetPos.z;
		else
			xform->t.z += frame->resetPos.z;
	}
}

static void
AddCurrentTranslations(AnimBlendFrameUpdateData *updateData, float totalBlendAmount, float &curx, float &cury)
{
	CAnimBlendNode **node;
	CVector vec;

	for(node = updateData->nodes; *node; node++)
		if(IsTranslated(*node)){
			(*node)->GetCurrentTranslation(vec, 1.0f-totalBlendAmount);
			AddXYTranslation(*node, vec, curx, cury);
		}
}

void
FrameUpdateCallBackWithVelocityExtractionSkinned(AnimBlendFrameData *frame, void *arg)
{
	CVector vec, pos(0.0f, 0.0f, 0.0f);
	CQuaternion q, rot(0.0f, 0.0f, 0.0f, 0.0f);
	float totalBlendAmount = 0.0f;
	float transx = 0.0f, transy = 0.0f;
	float curx = 0.0f, cury = 0.0f;
	float endx = 0.0f, endy = 0.0f;
	bool looped = false;
	RpHAnimStdInterpFrame *xform = frame->hanimFrame;
	CAnimBlendNode **node;
	AnimBlendFrameUpdateData *updateData = (AnimBlendFrameUpdateData*)arg;

	AddPartialBlendAmounts(updateData, totalBlendAmount);

	AddCurrentTranslations(updateData, totalBlendAmount, curx, cury);

	for(node = updateData->nodes; *node; node++){
		if((*node)->sequence){
			bool nodelooped = (*node)->Update(vec, q, 1.0f-totalBlendAmount);
			AddRotation(rot, q);
			if((*node)->sequence->HasTranslation()){
				pos += vec;
				if((*node)->association->HasTranslation()){
					AddTranslation2d(*node, vec, transx, transy);
					looped |= nodelooped;
					if(nodelooped){
						(*node)->GetEndTranslation(vec, 1.0f-totalBlendAmount);
						AddXYTranslation(*node, vec, endx, endy);
					}
				}
			}
		}
		++*node;
	}

	ApplyRotationSkinned(frame, xform, rot);

	if(CanTranslate(frame)){
		gpAnimBlendClump->velocity2d->x = transx - curx;
		gpAnimBlendClump->velocity2d->y = transy - cury;
		AddLoopedVelocity(looped, endx, endy);
		xform->t.x = pos.x - transx;
		xform->t.y = pos.y - transy;
		xform->t.z = pos.z;
		RaiseToResetPos(xform, frame);
		xform->t.x += frame->resetPos.x;
		xform->t.y += frame->resetPos.y;
	}
}

void
FrameUpdateCallBackWith3dVelocityExtractionSkinned(AnimBlendFrameData *frame, void *arg)
{
	CVector vec;
	CQuaternion rot(0.0f, 0.0f, 0.0f, 0.0f);
	float totalBlendAmount = 0.0f;
	CVector cur(0.0f, 0.0f, 0.0f);
	ExtractedMotion3d motion = { CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.0f, 0.0f), false };
	RpHAnimStdInterpFrame *xform = frame->hanimFrame;
	CAnimBlendNode **node;
	AnimBlendFrameUpdateData *updateData = (AnimBlendFrameUpdateData*)arg;

	AddPartialBlendAmounts(updateData, totalBlendAmount);

	for(node = updateData->nodes; *node; node++)
		AddCurrentTranslation(*node, totalBlendAmount, vec, cur);

	for(node = updateData->nodes; *node; node++){
		AddNodeMotion3d(node, totalBlendAmount, rot, motion);
		++*node;
	}

	ApplyRotationSkinned(frame, xform, rot);

	if(CanTranslate(frame)){
		SetVelocity3d(motion.trans, cur, motion.end, motion.looped);
		xform->t.x = (motion.pos - motion.trans).x + frame->resetPos.x;
		xform->t.y = (motion.pos - motion.trans).y + frame->resetPos.y;
		xform->t.z = (motion.pos - motion.trans).z + frame->resetPos.z;
	}
}

#endif
