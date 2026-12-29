// Spline.cpp -- evaluates a spline one cubic segment at a time.

#include "inc/vecmat.h"
#include "inc/bezier.h"
#include "inc/spline.h"

/*
================
SplineGetPos

Evaluates the position without requesting a tangent.
================
*/
bool SplineGetPos(sSpline *pSpline, sVec3 *pPosOut, float t)
{
    return SplineGetPosVel(pSpline, pPosOut, NULL, t);
}

/*
================
SplineGetPosVel

Converts t to a segment and a local parameter, then evaluates either or both outputs.
================
*/
bool SplineGetPosVel(sSpline *pSpline, sVec3 *pPosOut, sVec3 *pVelOut, float t)
{
    sMat43 cp;
    int knotA, knotB, knotRange;

    if (!pSpline || (!pPosOut && !pVelOut) || pSpline->numKnots < 2) {
        return false;
    }

    knotRange = pSpline->numKnots - 1;
    if (pSpline->flags & SPLINE_CLOSED) {
        knotRange++;
        t -= floorf(t);
    }
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }

    t *= knotRange;
    knotA = (int) t;
    t -= knotA;
    knotB = knotA + 1;
    if (knotB == pSpline->numKnots) {
        knotB = 0;
    }

    // Each row holds one control point.
    *(sVec3 *) &cp.Xx = pSpline->pKnot[knotA].pos;
    *(sVec3 *) &cp.Yx = pSpline->pKnot[knotA].out;
    *(sVec3 *) &cp.Zx = pSpline->pKnot[knotB].in;
    *(sVec3 *) &cp.Wx = pSpline->pKnot[knotB].pos;

    if (pVelOut) {
        BCGetVertexVel(&cp, pVelOut, t);
        // Convert the segment derivative to the derivative over the whole spline.
        Vec3_Scale(pVelOut, knotRange);
    }
    if (pPosOut) {
        BCGetVertex(&cp, pPosOut, t);
    }
    return true;
}

/*
================
SplineAdvancePos

Estimates a parameter step from the tangent length and samples the new position.
================
*/
float SplineAdvancePos(sSpline *pSpline, sVec3 *pPosOut, float t, float distance)
{
    sVec3 vel;
    float v, dt;

    SplineGetPosVel(pSpline, NULL, &vel, t);
    v = Vec3_Len(&vel);

    dt = distance / v;
    t += dt;
    SplineGetPos(pSpline, pPosOut, t);
    return t;
}

/*
================
SplineGetKnotLength

Measures the cubic segment starting at knotA, wrapping on closed splines.
================
*/
float SplineGetKnotLength(sSpline *pSpline, int knotA)
{
    sVec3 curve[4];
    int knotB;
    float f;

    if (pSpline->flags & SPLINE_LENGTH_VALID) {
        return pSpline->pKnot[knotA].length;
    }

    knotB = knotA + 1;
    if ((pSpline->flags & SPLINE_CLOSED) && knotB == pSpline->numKnots) {
        knotB = 0;
    }
    if (knotB >= pSpline->numKnots) {
        return 0.0f;
    }

    curve[0] = pSpline->pKnot[knotA].pos;
    curve[1] = pSpline->pKnot[knotA].out;
    curve[2] = pSpline->pKnot[knotB].in;
    curve[3] = pSpline->pKnot[knotB].pos;

    f = BCGetLength(curve);
    pSpline->pKnot[knotA].length = f;
    return f;
}

/*
================
SplineGetLength

Sums the segment lengths and caches the lengths in the spline.
================
*/
float SplineGetLength(sSpline *pSpline)
{
    int knotNo, numKnots;
    float f;

    if (pSpline->flags & SPLINE_LENGTH_VALID) {
        return pSpline->length;
    }

    numKnots = pSpline->numKnots;
    if ((pSpline->flags & SPLINE_CLOSED) == 0) {
        numKnots--;
    }

    f = 0.0f;
    for (knotNo = 0; knotNo < numKnots; knotNo++) {
        f += SplineGetKnotLength(pSpline, knotNo);
    }

    pSpline->length = f;
    pSpline->flags |= SPLINE_LENGTH_VALID;
    return f;
}

/*
================
SplineGetKnotNoFromPos

Finds the nearest knot by squared distance, returning zero for an empty spline.
================
*/
s32 SplineGetKnotNoFromPos(sSpline *pSpline, sVec3 *pPosIn)
{
    sSplineKnot *pKnot;
    int knotNo, numKnots, knotAt = -1;
    float closest;
    float x = pPosIn->x;
    float y = pPosIn->y;
    float z = pPosIn->z;

    numKnots = pSpline->numKnots;
    pKnot = pSpline->pKnot;
    closest = 1.0e38f;

    for (knotNo = 0; knotNo < numKnots; knotNo++) {
        float xd = pKnot->pos.x - x;
        float yd = pKnot->pos.y - y;
        float zd = pKnot->pos.z - z;
        float dist = xd * xd + yd * yd + zd * zd;

        if (dist < closest) {
            knotAt = knotNo;
            closest = dist;
        }
        pKnot++;
    }

    if (knotAt == -1) {
        return 0;
    }
    return knotAt;
}

/*
================
SplineGetPosFromKnotNo

Advances the spline's knot pointer and returns the position at its new start.
================
*/
sVec3 *SplineGetPosFromKnotNo(sSpline *pSpline, u32 knotNo)
{
    pSpline->pKnot += knotNo;
    return &pSpline->pKnot->pos;
}

/*
================
SplinePosAt

Estimates the spline parameter from the nearest knot and its neighbors.
When requested, also returns the distance to that knot.
================
*/
f32 SplinePosAt(sSpline *pSpline, sVec3 *pPosIn, f32 *pDist)
{
    float t = 0.0f;
    float kx, ky, kz;
    float x = pPosIn->x;
    float y = pPosIn->y;
    float z = pPosIn->z;
    float dist_knot, norm_prev;
    float dist_prev = 0.0f, dist_knot2prev = 0.0f;
    float dist_next = 0.0f, dist_knot2next = 0.0f;
    s32 knotNo = SplineGetKnotNoFromPos(pSpline, pPosIn);
    sSplineKnot *pKnot = pSpline->pKnot + knotNo;
    sSplineKnot *pKnotPrev, *pKnotNext;
    int numKnots = pSpline->numKnots;

    if (pSpline->flags & SPLINE_CLOSED) {
        pKnotPrev = knotNo > 0 ? pKnot - 1 : &pSpline->pKnot[numKnots] - 1;
        pKnotNext = knotNo < numKnots - 1 ? pKnot + 1 : pSpline->pKnot;
        numKnots++;
    } else {
        pKnotPrev = knotNo > 0 ? pKnot - 1 : NULL;
        pKnotNext = knotNo < numKnots - 1 ? pKnot + 1 : NULL;
    }

    if (!pKnotPrev && !pKnotNext && !pDist) {
        return (float) knotNo / (numKnots - 1);
    }

    kx = pKnot->pos.x;
    ky = pKnot->pos.y;
    kz = pKnot->pos.z;
    {
        float xd = kx - x;
        float yd = ky - y;
        float zd = kz - z;
        dist_knot = sqrtf(xd * xd + yd * yd + zd * zd);
    }

    if (pDist) {
        *pDist = dist_knot;
    }
    if (!pKnotPrev && !pKnotNext) {
        return (float) knotNo / (numKnots - 1);
    }

    if (pKnotPrev) {
        float px = pKnotPrev->pos.x;
        float py = pKnotPrev->pos.y;
        float pz = pKnotPrev->pos.z;
        float xd, yd, zd;

        xd = px - x;
        yd = py - y;
        zd = pz - z;
        dist_prev = sqrtf(xd * xd + yd * yd + zd * zd);

        xd = px - kx;
        yd = py - ky;
        zd = pz - kz;
        dist_knot2prev = sqrtf(xd * xd + yd * yd + zd * zd);
    }
    if (pKnotNext) {
        float nx = pKnotNext->pos.x;
        float ny = pKnotNext->pos.y;
        float nz = pKnotNext->pos.z;
        float xd, yd, zd;

        xd = nx - x;
        yd = ny - y;
        zd = nz - z;
        dist_next = sqrtf(xd * xd + yd * yd + zd * zd);

        xd = nx - kx;
        yd = ny - ky;
        zd = nz - kz;
        dist_knot2next = sqrtf(xd * xd + yd * yd + zd * zd);
    }

    if (!pKnotPrev && dist_next >= dist_knot2next) {
        return 0.0f;
    }
    if (!pKnotNext && dist_prev >= dist_knot2prev) {
        return 1.0f;
    }

    if (pKnotPrev && pKnotNext) {
        float length_via_pos = dist_prev + dist_next;
        float length_via_knot = dist_knot2prev + dist_knot2next;

        norm_prev = dist_prev / length_via_pos;
        dist_knot2prev /= length_via_knot;
    }

    if (pKnotNext && (!pKnotPrev || norm_prev > dist_knot2prev)) {
        t = knotNo + dist_knot / (dist_knot + dist_next);
    } else {
        t = knotNo - dist_knot / (dist_knot + dist_prev);
    }

    t /= numKnots - 1;
    if (pSpline->flags & SPLINE_CLOSED) {
        if (t < 0.0f) {
            t += 1.0f;
        } else if (t >= 1.0f) {
            t -= 1.0f;
        }
    } else {
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t >= 1.0f) {
            t = 1.0f;
        }
    }
    return t;
}
