// See apple_random.h. Algorithms transcribed from Apple Libc-594.9.5 stdlib/FreeBSD/rand.c and
// random.c (BSD licence); arithmetic is done in 32-bit types as on the original ARMv7 build.
#include "hom/apple_random.h"

namespace hom {

int32_t AppleRand::step(uint32_t& ctx) {
    // Park-Miller "minimal standard" via Schrage's method: x = 7^5 * x mod (2^31 - 1).
    if (ctx == 0) ctx = 123459876;
    const int32_t hi = static_cast<int32_t>(ctx / 127773u);
    const int32_t lo = static_cast<int32_t>(ctx % 127773u);
    int32_t x = static_cast<int32_t>(16807u * static_cast<uint32_t>(lo) - 2836u * static_cast<uint32_t>(hi));
    if (x < 0) x = static_cast<int32_t>(static_cast<uint32_t>(x) + 0x7fffffffu);
    ctx = static_cast<uint32_t>(x);
    return static_cast<int32_t>(static_cast<uint32_t>(x) % 0x80000000u);
}

int32_t AppleRand::next() { return step(next_); }

static const uint32_t kInitialTable[31] = {
    0x991539b1, 0x16a5bce3, 0x6774a4cd, 0x3e01511e, 0x4e508aaa, 0x61048c05, 0xf5500617, 0x846b7115,
    0x6a19892c, 0x896a97af, 0xdb48f936, 0x14898454, 0x37ffd106, 0xb58bff9c, 0x59e17104, 0xcf918a49,
    0x09378c83, 0x52c7a471, 0x8d293ea9, 0x1f4fc301, 0xc3db71be, 0x39b44e1c, 0xf8a44ef9, 0x4c8b80b1,
    0x19edc328, 0x87bf4bdd, 0xc9b240e5, 0xe9ee4b1b, 0x4382aee7, 0x535b6b41, 0xf3bec5da,
};

static uint32_t good_rand(int32_t x) {
    if (x == 0) x = 123459876;
    const int32_t hi = x / 127773;
    const int32_t lo = x % 127773;
    x = static_cast<int32_t>(16807u * static_cast<uint32_t>(lo) - 2836u * static_cast<uint32_t>(hi));
    if (x < 0) x = static_cast<int32_t>(static_cast<uint32_t>(x) + 0x7fffffffu);
    return static_cast<uint32_t>(x);
}

AppleRandom::AppleRandom() {
    for (int i = 0; i < 31; ++i) state_[i] = kInitialTable[i];
}

void AppleRandom::seed(uint32_t s) {
    state_[0] = s;
    for (int i = 1; i < 31; ++i) state_[i] = good_rand(static_cast<int32_t>(state_[i - 1]));
    f_ = 3;
    r_ = 0;
    for (int i = 0; i < 10 * 31; ++i) next();
}

int32_t AppleRandom::next() {
    state_[f_] += state_[r_];
    const uint32_t i = (state_[f_] >> 1) & 0x7fffffffu;
    if (++f_ >= 31) {
        f_ = 0;
        ++r_;
    } else if (++r_ >= 31) {
        r_ = 0;
    }
    return static_cast<int32_t>(i);
}

}  // namespace hom
