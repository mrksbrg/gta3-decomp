#include "common.h"

#include "General.h"
#include "RwHelper.h"
#include "ModelInfo.h"
#include "ModelIndices.h"
#include "FileMgr.h"
#include "RpAnimBlend.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendAssociation.h"
#include "AnimBlendAssocGroup.h"
#include "AnimManager.h"

void
CAnimManager::LoadAnimFile(const char *filename)
{
	int fd;
	fd = CFileMgr::OpenFile(filename, "rb");
	assert(fd > 0);
	LoadAnimFile(fd, true);
	CFileMgr::CloseFile(fd);
}

#define ROUNDSIZE(x) if((x) & 3) (x) += 4 - ((x)&3)

struct IfpHeader {
	char ident[4];
	uint32 size;
};

static void
ConvertTimesToDeltas(CAnimBlendSequence *seq)
{
	int l;

	for(l = seq->numFrames-1; l > 0; l--){
		KeyFrame *kf1 = seq->GetKeyFrame(l);
		KeyFrame *kf2 = seq->GetKeyFrame(l-1);
		kf1->deltaTime -= kf2->deltaTime;
	}
}

static bool
NameSequenceAndCheckIfEmpty(CAnimBlendSequence *seq, char *buf, IfpHeader &anim, int numFrames)
{
	seq->SetName(buf);
#ifdef PED_SKIN
	if(anim.size == 44)
		seq->SetBoneTag(*(int*)(buf+40));
#endif
	if(numFrames == 0)
		return true;
	return false;
}

static void
ReadSequence(int fd, char *buf, CAnimBlendSequence *seq, IfpHeader &dgan)
{
	IfpHeader info, cpan, anim;
	int l;
	float *fbuf = (float*)buf;

	// Each node has a name and key frames
	CFileMgr::Read(fd, (char*)&cpan, sizeof(IfpHeader));
	ROUNDSIZE(dgan.size);
	CFileMgr::Read(fd, (char*)&anim, sizeof(IfpHeader));
	ROUNDSIZE(anim.size);
	CFileMgr::Read(fd, buf, anim.size);
	int numFrames = *(int*)(buf+28);
	if(NameSequenceAndCheckIfEmpty(seq, buf, anim, numFrames))
		return;

	bool hasScale = false;
	bool hasTranslation = false;
	CFileMgr::Read(fd, (char*)&info, sizeof(info));
	if(!CGeneral::faststrncmp(info.ident, "KRTS", 4)) {
		hasScale = true;
		seq->SetNumFrames(numFrames, true);
	}else if(!CGeneral::faststrncmp(info.ident, "KRT0", 4)) {
		hasTranslation = true;
		seq->SetNumFrames(numFrames, true);
	}else if(!CGeneral::faststrncmp(info.ident, "KR00", 4)){
		seq->SetNumFrames(numFrames, false);
	}

	for(l = 0; l < numFrames; l++){
		if(hasScale){
			CFileMgr::Read(fd, buf, 0x2C);
			CQuaternion rot(fbuf[0], fbuf[1], fbuf[2], fbuf[3]);
			rot.Invert();
			CVector trans(fbuf[4], fbuf[5], fbuf[6]);

			KeyFrameTrans *kf = (KeyFrameTrans*)seq->GetKeyFrame(l);
			kf->rotation = rot;
			kf->translation = trans;
			// scaling ignored
			kf->deltaTime = fbuf[10];	// absolute time here
		}else if(hasTranslation){
			CFileMgr::Read(fd, buf, 0x20);
			CQuaternion rot(fbuf[0], fbuf[1], fbuf[2], fbuf[3]);
			rot.Invert();
			CVector trans(fbuf[4], fbuf[5], fbuf[6]);

			KeyFrameTrans *kf = (KeyFrameTrans*)seq->GetKeyFrame(l);
			kf->rotation = rot;
			kf->translation = trans;
			kf->deltaTime = fbuf[7];	// absolute time here
		}else{
			CFileMgr::Read(fd, buf, 0x14);
			CQuaternion rot(fbuf[0], fbuf[1], fbuf[2], fbuf[3]);
			rot.Invert();

			KeyFrame *kf = (KeyFrame*)seq->GetKeyFrame(l);
			kf->rotation = rot;
			kf->deltaTime = fbuf[4];	// absolute time here
		}
	}

	// convert absolute time to deltas
	ConvertTimesToDeltas(seq);
}

void
CAnimManager::LoadAnimFile(int fd, bool compress)
{
	IfpHeader anpk, info, name, dgan;
	int numANPK;
	char buf[256];
	int i, j, k;

	CFileMgr::Read(fd, (char*)&anpk, sizeof(IfpHeader));
	if(!CGeneral::faststrncmp(anpk.ident, "ANLF", 4)) {
		ROUNDSIZE(anpk.size);
		CFileMgr::Read(fd, buf, anpk.size);
		numANPK = *(int*)buf;
	} else if(!CGeneral::faststrncmp(anpk.ident, "ANPK", 4)) {
		CFileMgr::Seek(fd, -8, 1);
		numANPK = 1;
	}

	for(i = 0; i < numANPK; i++){
		// block name
		CFileMgr::Read(fd, (char*)&anpk, sizeof(IfpHeader));
		ROUNDSIZE(anpk.size);
		CFileMgr::Read(fd, (char*)&info, sizeof(IfpHeader));
		ROUNDSIZE(info.size);
		CFileMgr::Read(fd, buf, info.size);
		CAnimBlock *animBlock = &ms_aAnimBlocks[ms_numAnimBlocks++];
		strncpy(animBlock->name, buf+4, 24);
		animBlock->numAnims = *(int*)buf;

		animBlock->firstIndex = ms_numAnimations;

		for(j = 0; j < animBlock->numAnims; j++){
			CAnimBlendHierarchy *hier = &ms_aAnimations[ms_numAnimations++];

			// animation name
			CFileMgr::Read(fd, (char*)&name, sizeof(IfpHeader));
			ROUNDSIZE(name.size);
			CFileMgr::Read(fd, buf, name.size);
			hier->SetName(buf);

			// DG info has number of nodes/sequences
			CFileMgr::Read(fd, (char*)&dgan, sizeof(IfpHeader));
			ROUNDSIZE(dgan.size);
			CFileMgr::Read(fd, (char*)&info, sizeof(IfpHeader));
			ROUNDSIZE(info.size);
			CFileMgr::Read(fd, buf, info.size);
			hier->numSequences = *(int*)buf;
			hier->sequences = new CAnimBlendSequence[hier->numSequences];

			CAnimBlendSequence *seq = hier->sequences;
			for(k = 0; k < hier->numSequences; k++, seq++){
				ReadSequence(fd, buf, seq, dgan);
			}

			hier->RemoveQuaternionFlips();
			if(compress)
				hier->RemoveUncompressedData();
			else
				hier->CalcTotalTime();
		}
	}
}
