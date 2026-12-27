#include "common.h"

CMatrix::CMatrix(void)
{
	m_attachment = nil;
	m_hasRwMatrix = false;
}

CMatrix::CMatrix(CMatrix const &m)
{
	m_attachment = nil;
	m_hasRwMatrix = false;
	*this = m;
}

CMatrix::CMatrix(RwMatrix *matrix, bool owner)
{
	m_attachment = nil;
	Attach(matrix, owner);
}

CMatrix::~CMatrix(void)
{
	if (m_hasRwMatrix && m_attachment)
		RwMatrixDestroy(m_attachment);
}

void
CMatrix::Attach(RwMatrix *matrix, bool owner)
{
#ifdef FIX_BUGS
	if (m_attachment && m_hasRwMatrix)
#else
	if (m_hasRwMatrix && m_attachment)
#endif
		RwMatrixDestroy(m_attachment);
	m_attachment = matrix;
	m_hasRwMatrix = owner;
	Update();
}

void
CMatrix::AttachRW(RwMatrix *matrix, bool owner)
{
	if (m_hasRwMatrix && m_attachment)
		RwMatrixDestroy(m_attachment);
	m_attachment = matrix;
	m_hasRwMatrix = owner;
	UpdateRW();
}

void
CMatrix::Detach(void)
{
	if (m_hasRwMatrix && m_attachment)
		RwMatrixDestroy(m_attachment);
	m_attachment = nil;
}

void
CMatrix::Update(void)
{
	GetRight() = m_attachment->right;
	GetForward() = m_attachment->up;
	GetUp() = m_attachment->at;
	GetPosition() = m_attachment->pos;
}

void
CMatrix::UpdateRW(void)
{
	if (m_attachment) {
		m_attachment->right = GetRight();
		m_attachment->up = GetForward();
		m_attachment->at = GetUp();
		m_attachment->pos = GetPosition();
		RwMatrixUpdate(m_attachment);
	}
}

CMatrix&
CMatrix::operator=(CMatrix const &rhs)
{
	memcpy(this, &rhs, sizeof(f));
	if (m_attachment)
		UpdateRW();
	return *this;
}

void
CMatrix::CopyOnlyMatrix(const CMatrix &other)
{
	memcpy(this, &other, sizeof(f));
}

CMatrix &
CMatrix::operator+=(CMatrix const &rhs)
{
	GetRight() += rhs.GetRight();
	GetForward() += rhs.GetForward();
	GetUp() += rhs.GetUp();
	GetPosition() += rhs.GetPosition();
	return *this;
}

void
CMatrix::SetUnity(void)
{
	ResetOrientation();
	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
}

void
CMatrix::ResetOrientation(void)
{
	rx = 1.0f;
	ry = 0.0f;
	rz = 0.0f;
	fx = 0.0f;
	fy = 1.0f;
	fz = 0.0f;
	ux = 0.0f;
	uy = 0.0f;
	uz = 1.0f;
}

void
CMatrix::SetScale(float s)
{
	rx = s;
	ry = 0.0f;
	rz = 0.0f;

	fx = 0.0f;
	fy = s;
	fz = 0.0f;

	ux = 0.0f;
	uy = 0.0f;
	uz = s;

	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
}

void
CMatrix::SetTranslate(float x, float y, float z)
{
	ResetOrientation();

	px = x;
	py = y;
	pz = z;
}


CMatrix &
CMatrix::operator*=(CMatrix const &rhs)
{
#ifdef GTA_PS2
	__asm__ __volatile__("\n\
		.set noreorder\n\
		lqc2    vf01,0x00(%0)\n\
		lqc2    vf02,0x10(%0)\n\
		lqc2    vf03,0x20(%0)\n\
		lqc2    vf04,0x30(%0)\n\
		lqc2    vf05,0x00(%1)\n\
		lqc2    vf06,0x10(%1)\n\
		lqc2    vf07,0x20(%1)\n\
		lqc2    vf08,0x30(%1)\n\
		vmulax.xyz	ACC,vf01,vf05\n\
		vmadday.xyz	ACC,vf02,vf05\n\
		vmaddz.xyz	vf05,vf03,vf05\n\
		vmulax.xyz	ACC,vf01,vf06\n\
		vmadday.xyz	ACC,vf02,vf06\n\
		vmaddz.xyz	vf06,vf03,vf06\n\
		vmulax.xyz	ACC,vf01,vf07\n\
		vmadday.xyz	ACC,vf02,vf07\n\
		vmaddz.xyz	vf07,vf03,vf07\n\
		vmulax.xyz	ACC,vf01,vf08\n\
		vmadday.xyz	ACC,vf02,vf08\n\
		vmaddaz.xyz	ACC,vf03,vf08\n\
		vmaddw.xyz	vf08,vf04,vf00\n\
		sqc2	vf05,0x00(%0)\n\
		sqc2	vf06,0x10(%0)\n\
		sqc2	vf07,0x20(%0)\n\
		sqc2	vf08,0x30(%0)\n\
		.set reorder\n\
		": : "r" (this) , "r" (&rhs) : "memory");
#else
	*this = *this * rhs;
#endif
	return *this;
}

void
CMatrix::Reorthogonalise(void)
{
	CVector &r = GetRight();
	CVector &f = GetForward();
	CVector &u = GetUp();
	u = CrossProduct(r, f);
	u.Normalise();
	r = CrossProduct(f, u);
	r.Normalise();
	f = CrossProduct(u, r);
}

CMatrix
operator*(const CMatrix &m1, const CMatrix &m2)
{
	CMatrix out;
#ifdef GTA_PS2
	__asm__ __volatile__("\n\
		.set noreorder\n\
		lqc2    vf01,0x00(%1)\n\
		lqc2    vf02,0x10(%1)\n\
		lqc2    vf03,0x20(%1)\n\
		lqc2    vf04,0x30(%1)\n\
		lqc2    vf05,0x00(%2)\n\
		lqc2    vf06,0x10(%2)\n\
		lqc2    vf07,0x20(%2)\n\
		lqc2    vf08,0x30(%2)\n\
		vmulax.xyz	ACC,vf01,vf05\n\
		vmadday.xyz	ACC,vf02,vf05\n\
		vmaddz.xyz	vf05,vf03,vf05\n\
		vmulax.xyz	ACC,vf01,vf06\n\
		vmadday.xyz	ACC,vf02,vf06\n\
		vmaddz.xyz	vf06,vf03,vf06\n\
		vmulax.xyz	ACC,vf01,vf07\n\
		vmadday.xyz	ACC,vf02,vf07\n\
		vmaddz.xyz	vf07,vf03,vf07\n\
		vmulax.xyz	ACC,vf01,vf08\n\
		vmadday.xyz	ACC,vf02,vf08\n\
		vmaddaz.xyz	ACC,vf03,vf08\n\
		vmaddw.xyz	vf08,vf04,vf00\n\
		sqc2	vf05,0x00(%0)\n\
		sqc2	vf06,0x10(%0)\n\
		sqc2	vf07,0x20(%0)\n\
		sqc2	vf08,0x30(%0)\n\
		.set reorder\n\
		": : "r" (&out), "r" (&m1) , "r" (&m2) : "memory");
#else
	out.rx = m1.rx * m2.rx + m1.fx * m2.ry + m1.ux * m2.rz;
	out.ry = m1.ry * m2.rx + m1.fy * m2.ry + m1.uy * m2.rz;
	out.rz = m1.rz * m2.rx + m1.fz * m2.ry + m1.uz * m2.rz;
	out.fx = m1.rx * m2.fx + m1.fx * m2.fy + m1.ux * m2.fz;
	out.fy = m1.ry * m2.fx + m1.fy * m2.fy + m1.uy * m2.fz;
	out.fz = m1.rz * m2.fx + m1.fz * m2.fy + m1.uz * m2.fz;
	out.ux = m1.rx * m2.ux + m1.fx * m2.uy + m1.ux * m2.uz;
	out.uy = m1.ry * m2.ux + m1.fy * m2.uy + m1.uy * m2.uz;
	out.uz = m1.rz * m2.ux + m1.fz * m2.uy + m1.uz * m2.uz;
	out.px = m1.rx * m2.px + m1.fx * m2.py + m1.ux * m2.pz + m1.px;
	out.py = m1.ry * m2.px + m1.fy * m2.py + m1.uy * m2.pz + m1.py;
	out.pz = m1.rz * m2.px + m1.fz * m2.py + m1.uz * m2.pz + m1.pz;
#endif
	return out;
}

#ifndef GTA_PS2
static void
TransposeOrientation(const CMatrix &src, CMatrix &dst)
{
	dst.f[0][0] = src.f[0][0];
	dst.f[0][1] = src.f[1][0];
	dst.f[0][2] = src.f[2][0];
#ifndef FIX_BUGS
	dst.f[0][3] = src.f[3][0];
#endif
	dst.f[1][0] = src.f[0][1];
	dst.f[1][1] = src.f[1][1];
	dst.f[1][2] = src.f[2][1];
#ifndef FIX_BUGS
	dst.f[1][3] = src.f[3][1];
#endif
	dst.f[2][0] = src.f[0][2];
	dst.f[2][1] = src.f[1][2];
	dst.f[2][2] = src.f[2][2];
#ifndef FIX_BUGS
	dst.f[2][3] = src.f[3][2];
#endif
}
#endif

CMatrix &
Invert(const CMatrix &src, CMatrix &dst)
{
#ifdef GTA_PS2
	__asm__ __volatile__("\n\
		.set noreorder\n\
		lq	$8,0x00(%0)\n\
		lq	$9,0x10(%0)\n\
		lq	$10,0x20(%0)\n\
		lqc2	vf04,0x30(%0)\n\
		vmove	vf05,vf04\n\
		vsub.xyz	vf04,vf04,vf04\n\
		vmove	vf09,vf04\n\
		qmfc2	$11,vf04\n\
		pextlw	$12,$9,$8\n\
		pextuw	$13,$9,$8\n\
		pextlw	$14,$11,$10\n\
		pextuw	$15,$11,$10\n\
		pcpyld	$8,$14,$12\n\
		pcpyud	$9,$12,$14\n\
		pcpyld	$10,$15,$13\n\
		qmtc2	$8,vf06\n\
		qmtc2	$9,vf07\n\
		qmtc2	$10,vf08\n\
		vmulax.xyz	ACC,vf06,vf05\n\
		vmadday.xyz	ACC,vf07,vf05\n\
		vmaddz.xyz	vf04,vf08,vf05\n\
		vsub.xyz	vf04,vf09,vf04\n\
		sq	$8,0x00(%1)\n\
		sq	$9,0x10(%1)\n\
		sq	$10,0x20(%1)\n\
		sqc2	vf04,0x30(%1)\n\
		.set reorder\n\
		": : "r" (&src) , "r" (&dst)
		 : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "memory");
#else
	// GTA handles this as a raw 4x4 orthonormal matrix
	// and trashes the RW flags, let's not do that
	dst.f[3][0] = dst.f[3][1] = dst.f[3][2] = 0.0f;
#ifndef FIX_BUGS
	dst.f[3][3] = src.f[3][3];
#endif

	TransposeOrientation(src, dst);

	dst.f[3][0] += dst.f[0][0] * src.f[3][0];
	dst.f[3][1] += dst.f[0][1] * src.f[3][0];
	dst.f[3][2] += dst.f[0][2] * src.f[3][0];
#ifndef FIX_BUGS
	dst.f[3][3] += dst.f[0][3] * src.f[3][0];
#endif

	dst.f[3][0] += dst.f[1][0] * src.f[3][1];
	dst.f[3][1] += dst.f[1][1] * src.f[3][1];
	dst.f[3][2] += dst.f[1][2] * src.f[3][1];
#ifndef FIX_BUGS
	dst.f[3][3] += dst.f[1][3] * src.f[3][1];
#endif

	dst.f[3][0] += dst.f[2][0] * src.f[3][2];
	dst.f[3][1] += dst.f[2][1] * src.f[3][2];
	dst.f[3][2] += dst.f[2][2] * src.f[3][2];
#ifndef FIX_BUGS
	dst.f[3][3] += dst.f[2][3] * src.f[3][2];
#endif

	dst.f[3][0] = -dst.f[3][0];
	dst.f[3][1] = -dst.f[3][1];
	dst.f[3][2] = -dst.f[3][2];
#ifndef FIX_BUGS
	dst.f[3][3] = src.f[3][3] - dst.f[3][3];
#endif
#endif
	return dst;
}

CMatrix
Invert(const CMatrix &matrix)
{
	CMatrix inv;
	return Invert(matrix, inv);
}

void
CCompressedMatrixNotAligned::CompressFromFullMatrix(CMatrix &other)
{
	m_rightX = 127.0f * other.GetRight().x;
	m_rightY = 127.0f * other.GetRight().y;
	m_rightZ = 127.0f * other.GetRight().z;
	m_upX = 127.0f * other.GetForward().x;
	m_upY = 127.0f * other.GetForward().y;
	m_upZ = 127.0f * other.GetForward().z;
	m_vecPos = other.GetPosition();
}

void
CCompressedMatrixNotAligned::DecompressIntoFullMatrix(CMatrix &other)
{
	other.GetRight().x = m_rightX / 127.0f;
	other.GetRight().y = m_rightY / 127.0f;
	other.GetRight().z = m_rightZ / 127.0f;
	other.GetForward().x = m_upX / 127.0f;
	other.GetForward().y = m_upY / 127.0f;
	other.GetForward().z = m_upZ / 127.0f;
	other.GetUp() = CrossProduct(other.GetRight(), other.GetForward());
	other.GetPosition() = m_vecPos;
	other.Reorthogonalise();
}
