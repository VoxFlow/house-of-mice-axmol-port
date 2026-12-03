// House of Mice port: float math policy (COMPAT_DEBT P4, oracle side O5).
//
// The original game called Apple's iOS 4 ARM libm (sinf, cosf, atan2f, ...). That library is not
// available, so its exact results cannot be reproduced. Both the oracle (touchHLE fork) and the port
// compute these float functions in double precision and round once to float. This is correctly
// rounded in practice and identical between oracle and port. Label: CORROBORATED_ONLY with respect
// to the real device; retirement test: compare against Apple's libm results if they become available.
//
// sqrtf, floorf, ceilf and fabsf are exact in IEEE 754 and need no policy.
#pragma once
#include <cmath>

namespace hom {
inline float sinf(float x) { return static_cast<float>(std::sin(static_cast<double>(x))); }
inline float cosf(float x) { return static_cast<float>(std::cos(static_cast<double>(x))); }
inline float tanf(float x) { return static_cast<float>(std::tan(static_cast<double>(x))); }
inline float asinf(float x) { return static_cast<float>(std::asin(static_cast<double>(x))); }
inline float acosf(float x) { return static_cast<float>(std::acos(static_cast<double>(x))); }
inline float atan2f(float y, float x) {
    return static_cast<float>(std::atan2(static_cast<double>(y), static_cast<double>(x)));
}
inline float expf(float x) { return static_cast<float>(std::exp(static_cast<double>(x))); }
inline float logf(float x) { return static_cast<float>(std::log(static_cast<double>(x))); }
inline float powf(float x, float y) {
    return static_cast<float>(std::pow(static_cast<double>(x), static_cast<double>(y)));
}
}  // namespace hom
