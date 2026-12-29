// Bezier.cpp -- cubic curves and bicubic patches.

#include "inc/vecmat.h"
#include "inc/bezier.h"

/*
================
BCGetVertex

Weights the four control points stored in the rows of cp to evaluate the cubic.
================
*/
bool BCGetVertex(const sMat43 *cp, sVec3 *pVertOut, float t)
{
    float tt, ttt, tt3;
    sVec4 blend, pos;

    if (t <= 0.0f) {
        *pVertOut = *(const sVec3 *) &cp->Xx;
    } else if (t >= 1.0f) {
        *pVertOut = *(const sVec3 *) &cp->Wx;
    } else {
        tt = t * t;
        tt3 = 3.0f * tt;
        ttt = tt * t;
        blend.x = 1.0f - 3.0f * t + tt3 - ttt;
        blend.y = 3.0f * t - 6.0f * tt + 3.0f * ttt;
        blend.z = tt3 - 3.0f * ttt;
        blend.w = ttt;

        Vec4_MulMat43(&pos, &blend, cp);
        pVertOut->x = pos.x;
        pVertOut->y = pos.y;
        pVertOut->z = pos.z;
    }
    return true;
}

/*
================
BCGetVertexVel

Evaluates the tangent with the derivatives of the cubic weights.
================
*/
bool BCGetVertexVel(const sMat43 *cp, sVec3 *pVertOut, float t)
{
    sVec4 blend, vel;
    float tt, tt3;

    if (t < 0.0f) {
        t = 0.0f;
    } else if (t > 1.0f) {
        t = 1.0f;
    }

    tt = t * t;
    tt3 = 3.0f * tt;
    blend.x = -3.0f + 6.0f * t - tt3;
    blend.y = 3.0f - 12.0f * t + 9.0f * tt;
    blend.z = 6.0f * t - 9.0f * tt;
    blend.w = tt3;

    Vec4_MulMat43(&vel, &blend, cp);
    pVertOut->x = vel.x;
    pVertOut->y = vel.y;
    pVertOut->z = vel.z;
    return true;
}

/*
================
BCSubDivide

Splits a cubic at t by successive linear interpolation of its control points.
================
*/
bool BCSubDivide(const sVec3 *cpIn, sVec3 *cpL, sVec3 *cpR, float t)
{
    float omt, h;

    if (t < 0.0) {
        t = 0.0f;
    }
    if (t > 1.0) {
        t = 1.0f;
    }
    omt = 1.0f - t;

    cpL[0] = cpIn[0];
    cpL[1].x = omt * cpIn[0].x + t * cpIn[1].x;
    cpR[2].x = omt * cpIn[2].x + t * cpIn[3].x;
    h = omt * cpIn[1].x + t * cpIn[2].x;
    cpL[2].x = omt * cpL[1].x + t * h;
    cpR[1].x = omt * h + t * cpR[2].x;
    cpL[3].x = omt * cpL[2].x + t * cpR[1].x;

    cpL[1].y = omt * cpIn[0].y + t * cpIn[1].y;
    cpR[2].y = omt * cpIn[2].y + t * cpIn[3].y;
    h = omt * cpIn[1].y + t * cpIn[2].y;
    cpL[2].y = omt * cpL[1].y + t * h;
    cpR[1].y = omt * h + t * cpR[2].y;
    cpL[3].y = omt * cpL[2].y + t * cpR[1].y;

    cpL[1].z = omt * cpIn[0].z + t * cpIn[1].z;
    cpR[2].z = omt * cpIn[2].z + t * cpIn[3].z;
    h = omt * cpIn[1].z + t * cpIn[2].z;
    cpL[2].z = omt * cpL[1].z + t * h;
    cpR[1].z = omt * h + t * cpR[2].z;
    cpL[3].z = omt * cpL[2].z + t * cpR[1].z;

    cpR[0] = cpL[3];
    cpR[3] = cpIn[3];
    return true;
}

/*
================
BCSubDivide2

Splits a cubic at its midpoint using the fixed weights for each new control point.
================
*/
bool BCSubDivide2(const sVec3 *cpIn, sVec3 *cpL, sVec3 *cpR)
{
    cpL[0] = cpIn[0];
    cpL[1].x = (cpIn[0].x + cpIn[1].x) * 0.5f;
    cpL[1].y = (cpIn[0].y + cpIn[1].y) * 0.5f;
    cpL[1].z = (cpIn[0].z + cpIn[1].z) * 0.5f;

    cpL[2].x = (cpIn[0].x + cpIn[2].x) * 0.25f + cpIn[1].x * 0.5f;
    cpL[2].y = (cpIn[0].y + cpIn[2].y) * 0.25f + cpIn[1].y * 0.5f;
    cpL[2].z = (cpIn[0].z + cpIn[2].z) * 0.25f + cpIn[1].z * 0.5f;

    cpL[3].x = (cpIn[0].x + cpIn[3].x) * 0.125f + (cpIn[1].x + cpIn[2].x) * 0.375f;
    cpR[0].x = cpL[3].x;
    cpL[3].y = (cpIn[0].y + cpIn[3].y) * 0.125f + (cpIn[1].y + cpIn[2].y) * 0.375f;
    cpR[0].y = cpL[3].y;
    cpL[3].z = (cpIn[0].z + cpIn[3].z) * 0.125f + (cpIn[1].z + cpIn[2].z) * 0.375f;
    cpR[0].z = cpL[3].z;

    cpR[1].x = (cpIn[1].x + cpIn[3].x) * 0.25f + cpIn[2].x * 0.5f;
    cpR[1].y = (cpIn[1].y + cpIn[3].y) * 0.25f + cpIn[2].y * 0.5f;
    cpR[1].z = (cpIn[1].z + cpIn[3].z) * 0.25f + cpIn[2].z * 0.5f;

    cpR[2].x = (cpIn[2].x + cpIn[3].x) * 0.5f;
    cpR[2].y = (cpIn[2].y + cpIn[3].y) * 0.5f;
    cpR[2].z = (cpIn[2].z + cpIn[3].z) * 0.5f;
    cpR[3] = cpIn[3];
    return true;
}

/*
================
BCCalculateEx

Samples a cubic at equal parameter steps, writing each coordinate by forward differences.
The output stride is in bytes.
================
*/
bool BCCalculateEx(const sVec3 *cpIn, sVec3 *pVertOut, int n, int stride)
{
    float x, dx, ddx, dddx;
    float y, dy, ddy, dddy;
    float z, dz, ddz, dddz;
    float step, step2, step3;
    float a, b, c;
    float *pOut;
    int i;

    n--;
    step = 1.0f / n;
    step2 = step * step;
    step3 = step2 * step;

    a = -cpIn[0].x + 3.0f * cpIn[1].x - 3.0f * cpIn[2].x + cpIn[3].x;
    b = 3.0f * cpIn[0].x - 6.0f * cpIn[1].x + 3.0f * cpIn[2].x;
    c = -3.0f * cpIn[0].x + 3.0f * cpIn[1].x;
    dddx = 6.0f * a * step3;
    ddx = dddx + 2.0f * b * step2;
    dx = a * step3 + b * step2 + c * step;

    x = cpIn[0].x;
    pOut = &pVertOut->x;
    *pOut = x;
    for (i = 1; i <= n; i++) {
        x += dx;
        dx += ddx;
        ddx += dddx;
        pOut = (float *) ((char *) pOut + stride);
        *pOut = x;
    }

    a = -cpIn[0].y + 3.0f * cpIn[1].y - 3.0f * cpIn[2].y + cpIn[3].y;
    b = 3.0f * cpIn[0].y - 6.0f * cpIn[1].y + 3.0f * cpIn[2].y;
    c = -3.0f * cpIn[0].y + 3.0f * cpIn[1].y;
    dddy = 6.0f * a * step3;
    ddy = dddy + 2.0f * b * step2;
    dy = a * step3 + b * step2 + c * step;

    y = cpIn[0].y;
    pOut = &pVertOut->y;
    *pOut = y;
    for (i = 1; i <= n; i++) {
        y += dy;
        dy += ddy;
        ddy += dddy;
        pOut = (float *) ((char *) pOut + stride);
        *pOut = y;
    }

    a = -cpIn[0].z + 3.0f * cpIn[1].z - 3.0f * cpIn[2].z + cpIn[3].z;
    b = 3.0f * cpIn[0].z - 6.0f * cpIn[1].z + 3.0f * cpIn[2].z;
    c = -3.0f * cpIn[0].z + 3.0f * cpIn[1].z;
    dddz = 6.0f * a * step3;
    ddz = dddz + 2.0f * b * step2;
    dz = a * step3 + b * step2 + c * step;

    z = cpIn[0].z;
    pOut = &pVertOut->z;
    *pOut = z;
    for (i = 1; i <= n; i++) {
        z += dz;
        dz += ddz;
        ddz += dddz;
        pOut = (float *) ((char *) pOut + stride);
        *pOut = z;
    }
    return true;
}

/*
================
BCGetLength

Approximates arc length by summing the chords between ten samples.
================
*/
float BCGetLength(const sVec3 *cpIn)
{
    const int numPts = 10;
    sVec3 pt[numPts];
    sVec3 v;
    float f;
    int i;

    BCCalculate(cpIn, pt, numPts);

    f = 0.0f;
    for (i = 1; i < numPts; i++) {
        Vec3_Sub(&v, &pt[i - 1], &pt[i]);
        f += Vec3_Len(&v);
    }
    return f;
}

/*
================
BCCalculate

Writes n samples to a contiguous array of vertices.
================
*/
bool BCCalculate(const sVec3 *cpIn, sVec3 *pVertOut, int n)
{
    return BCCalculateEx(cpIn, pVertOut, n, sizeof(sVec3));
}

/*
================
BCAdvanceDistance

This version always returns zero.
================
*/
float BCAdvanceDistance(const sVec3 *cpIn, sVec3 *pVertOut, float t, float dist)
{
    return 0.0f;
}

/*
================
BPGetVertex

This version returns false without writing a vertex.
The two comparisons survive. guess: the parameter clamps are the same as in the prototype.
================
*/
bool BPGetVertex(const sVec3 *cpIn, sVec3 *pVertOut, sVec3 *pNormOut, float s, float t)
{
    if (s < 0.0f) {
        s = 0.0f;
    } else if (s > 1.0f) {
        s = 1.0f;
    }
    if (t < 0.0f) {
        t = 0.0f;
    } else if (t > 1.0f) {
        t = 1.0f;
    }

    return false;
}

/*
================
CalcBlendCoefs

Computes the four cubic blending weights and their derivatives.
================
*/
static void CalcBlendCoefs(float t, float *blendCoef, float *blendCoefDeriv)
{
    float tt, tt3, ttt;

    tt = t * t;
    tt3 = 3.0f * tt;
    ttt = tt * t;

    blendCoef[0] = 1.0f - 3.0f * t + tt3 - ttt;
    blendCoef[1] = 3.0f * t - 6.0f * tt + 3.0f * ttt;
    blendCoef[2] = tt3 - 3.0f * ttt;
    blendCoef[3] = ttt;

    blendCoefDeriv[0] = -3.0f + 6.0f * t - tt3;
    blendCoefDeriv[1] = 3.0f - 12.0f * t + 9.0f * tt;
    blendCoefDeriv[2] = 6.0f * t - 9.0f * tt;
    blendCoefDeriv[3] = tt3;
}

/*
================
BPCalculate

Samples a patch into contiguous vertex and normal arrays.
================
*/
bool BPCalculate(const sVec3 *cpIn, sVec3 *pVertOut, sVec3 *pNormOut, int n, int m)
{
    return BPCalculateEx(cpIn, pVertOut, pNormOut, n, m, sizeof(sVec3), sizeof(sVec3));
}

/*
================
BPCalculateEx

Samples a bicubic patch on an n by m grid. Optional normals come from the cross product
of the two partial derivatives. Both output strides are in bytes.
================
*/
bool BPCalculateEx(const sVec3 *cpIn, sVec3 *pVertOut, sVec3 *pNormOut, int n, int m, int vertStride, int normStride)
{
    float blendCoefS[4], blendCoefDerivS[4];
    float blendCoefT[4], blendCoefDerivT[4];
    float bs, dbs, bt, dbt;
    float bsbt, dbsbt, dbtbs;
    float cx, cy, cz;
    float stx, sty, stz;
    float ttx, tty, ttz;
    float x, y, z;
    float nx, ny, nz;
    float nlen, inv;
    float s, t, ds, dt;
    int i, j, i4;

    if (n < 2) {
        return false;
    }
    if (m < 2) {
        return false;
    }

    ds = 1.0f / (n - 1);
    dt = 1.0f / (m - 1);
    for (t = 0.0f; t < 1.001; t += dt) {
        CalcBlendCoefs(t, blendCoefT, blendCoefDerivT);

        for (s = 0.0f; s < 1.001; s += ds) {
            CalcBlendCoefs(s, blendCoefS, blendCoefDerivS);

            x = y = z = 0.0f;
            stx = sty = stz = 0.0f;
            ttx = tty = ttz = 0.0f;
            for (i = 0; i < 4; i++) {
                bt = blendCoefT[i];
                dbt = blendCoefDerivT[i];
                i4 = i * 4;
                for (j = 0; j < 4; j++) {
                    bs = blendCoefS[j];

                    cx = cpIn[i4 + j].x;
                    cy = cpIn[i4 + j].y;
                    cz = cpIn[i4 + j].z;

                    bsbt = bs * bt;
                    x += bsbt * cx;
                    y += bsbt * cy;
                    z += bsbt * cz;

                    if (!pNormOut) {
                        continue;
                    }
                    dbs = blendCoefDerivS[j];
                    dbtbs = dbt * bs;
                    dbsbt = dbs * bt;

                    stx += dbsbt * cx;
                    sty += dbsbt * cy;
                    stz += dbsbt * cz;

                    ttx += dbtbs * cx;
                    tty += dbtbs * cy;
                    ttz += dbtbs * cz;
                }
            }

            pVertOut->x = x;
            pVertOut->y = y;
            pVertOut->z = z;
            pVertOut = (sVec3 *) ((char *) pVertOut + vertStride);

            if (!pNormOut) {
                continue;
            }

            nx = sty * ttz - stz * tty;
            ny = stz * ttx - stx * ttz;
            nz = stx * tty - sty * ttx;

            nlen = nx * nx + ny * ny + nz * nz;
            if (nlen != 0.0f) {
                inv = 1.0f / Math_Sqrt(nlen);
                nx *= inv;
                ny *= inv;
                nz *= inv;
            }

            pNormOut->x = nx;
            pNormOut->y = ny;
            pNormOut->z = nz;
            pNormOut = (sVec3 *) ((char *) pNormOut + normStride);
        }
    }
    return true;
}
