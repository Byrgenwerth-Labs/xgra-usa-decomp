#ifndef MATHS_H
#define MATHS_H

#include "library.h"

extern "C" {

/*
================
Math_Sqrt

Returns the square root of a scalar.
================
*/
static inline f32 Math_Sqrt(f32 f)
{
    if (f <= 0.0f) {
        return 0.0f;
    }
    return sqrtf(f);
}

}

#endif
