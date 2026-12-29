// C++ subset of the project's types.h. The C header defines its own bool.
#ifndef MATHS_TYPES_H
#define MATHS_TYPES_H

typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef float f32;

struct _sVec3 {
    f32 x;
    f32 y;
    f32 z;
};
typedef struct _sVec3 sVec3;

struct _sVec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
};
typedef struct _sVec4 sVec4;

struct _sMat43 {
    f32 Xx;
    f32 Xy;
    f32 Xz;
    f32 Yx;
    f32 Yy;
    f32 Yz;
    f32 Zx;
    f32 Zy;
    f32 Zz;
    f32 Wx;
    f32 Wy;
    f32 Wz;
};
typedef struct _sMat43 sMat43;

struct sSplineKnot {
    sVec3 pos;
    sVec3 in;
    sVec3 out;
    float length;
};
typedef struct sSplineKnot sSplineKnot;

struct _sSpline {
    u16 flags;
    u16 numKnots;
    float length;
    sSplineKnot *pKnot;
};
typedef struct _sSpline sSpline;

#endif
