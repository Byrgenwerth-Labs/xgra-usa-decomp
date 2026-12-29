#ifndef SPLINE_H
#define SPLINE_H

#include "types.h"
#include "names.h"

extern "C" {
bool SplineGetPos(sSpline *pSpline, sVec3 *pPosOut, float t);
bool SplineGetPosVel(sSpline *pSpline, sVec3 *pPosOut, sVec3 *pVelOut, float t);
float SplineAdvancePos(sSpline *pSpline, sVec3 *pPosOut, float t, float distance);
float SplineGetKnotLength(sSpline *pSpline, int knotA);
float SplineGetLength(sSpline *pSpline);
s32 SplineGetKnotNoFromPos(sSpline *pSpline, sVec3 *pPosIn);
sVec3 *SplineGetPosFromKnotNo(sSpline *pSpline, u32 knotNo);
f32 SplinePosAt(sSpline *pSpline, sVec3 *pPosIn, f32 *pDist);
}

#endif
