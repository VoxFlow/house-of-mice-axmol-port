// House of Mice: the frame clock (see FrameClock.h).
#include "FrameClock.h"

namespace frame_clock
{
float frame_dt(long tick)
{
    const unsigned long long epoch_us = 1311292800000000ull, frame_us = 16667ull, base = 1236ull;
    const unsigned long long now = epoch_us + (base + tick - 1) * frame_us, last = epoch_us + (base + tick - 2) * frame_us;
    const long long dsec  = static_cast<long long>(now / 1000000) - static_cast<long long>(last / 1000000);
    const long long dusec = static_cast<long long>(now % 1000000) - static_cast<long long>(last % 1000000);
    float dt = static_cast<float>(dsec) + static_cast<float>(dusec) / 1000000.0f;
    return dt < 0.0f ? 0.0f : dt;
}
}  // namespace frame_clock
