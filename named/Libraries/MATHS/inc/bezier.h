#ifndef BEZIER_H
#define BEZIER_H

#include "types.h"

extern "C" {
bool BCGetVertex(const sMat43 *cp, sVec3 *pVertOut, float t);
bool BCGetVertexVel(const sMat43 *cp, sVec3 *pVertOut, float t);
bool BCSubDivide(const sVec3 *cpIn, sVec3 *cpL, sVec3 *cpR, float t);
bool BCSubDivide2(const sVec3 *cpIn, sVec3 *cpL, sVec3 *cpR);
bool BCCalculateEx(const sVec3 *cpIn, sVec3 *pVertOut, int n, int stride);
float BCGetLength(const sVec3 *cpIn);
bool BCCalculate(const sVec3 *cpIn, sVec3 *pVertOut, int n);
float BCAdvanceDistance(const sVec3 *cpIn, sVec3 *pVertOut, float t, float dist);
bool BPGetVertex(const sVec3 *cpIn, sVec3 *pVertOut, sVec3 *pNormOut, float s, float t);
bool BPCalculate(const sVec3 *cpIn, sVec3 *pVertOut, sVec3 *pNormOut, int n, int m);
bool BPCalculateEx(const sVec3 *cpIn, sVec3 *pVertOut, sVec3 *pNormOut, int n, int m, int vertStride, int normStride);
}

#endif
