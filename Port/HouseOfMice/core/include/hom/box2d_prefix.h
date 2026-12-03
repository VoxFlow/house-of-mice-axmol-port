// Forced include for the vendored Box2D 2.1.2 sources only (see core/CMakeLists.txt).
// The vendored files stay byte-identical; this routes their libm calls through the shared float
// math policy (hom_math.h, COMPAT_DEBT P4). <cmath> is included first so the function-like macros
// below only affect Box2D's own code, not the standard headers.
#pragma once
#include <cmath>
#include <math.h>
#include "hom/hom_math.h"

#define sinf(x) ::hom::sinf(x)
#define cosf(x) ::hom::cosf(x)
#define atan2f(y, x) ::hom::atan2f((y), (x))
