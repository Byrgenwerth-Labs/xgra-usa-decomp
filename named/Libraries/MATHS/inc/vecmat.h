#ifndef VECMAT_H
#define VECMAT_H

#include "maths.h"

extern "C" {

/*
================
Vec4_MulMat43

Applies the four weights to the matrix rows and writes the three resulting coordinates.
================
*/
// our name, following Vec4_MulMat
static inline void Vec4_MulMat43(sVec4 *pDst, const sVec4 *pV1, const sMat43 *pMat)
{
    float x, y, z;

    x = pV1->x * pMat->Xx + pV1->y * pMat->Yx + pV1->z * pMat->Zx + pV1->w * pMat->Wx;
    y = pV1->x * pMat->Xy + pV1->y * pMat->Yy + pV1->z * pMat->Zy + pV1->w * pMat->Wy;
    z = pV1->x * pMat->Xz + pV1->y * pMat->Yz + pV1->z * pMat->Zz + pV1->w * pMat->Wz;
    pDst->x = x;
    pDst->y = y;
    pDst->z = z;
}

/*
================
Vec3_Sub

Subtracts the second vector from the first.
================
*/
static inline void Vec3_Sub(sVec3 *pDst, const sVec3 *pV1, const sVec3 *pV2)
{
    pDst->x = pV1->x - pV2->x;
    pDst->y = pV1->y - pV2->y;
    pDst->z = pV1->z - pV2->z;
}

/*
================
Vec3_Scale

Multiplies each component by the scale factor.
================
*/
static inline void Vec3_Scale(sVec3 *pDst, f32 s)
{
    pDst->x *= s;
    pDst->y *= s;
    pDst->z *= s;
}

/*
================
Vec3_Len

Returns the length of a vector.
================
*/
static inline f32 Vec3_Len(const sVec3 *pVec)
{
    return Math_Sqrt(pVec->x * pVec->x + pVec->y * pVec->y + pVec->z * pVec->z);
}

}

#endif
