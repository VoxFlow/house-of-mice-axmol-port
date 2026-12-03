// House of Mice port: Apple Libc-594.9.5 rand()/random() (stdlib/FreeBSD/rand.c and random.c, built
// without USE_WEAK_SEEDING). The game seeds rand() with srand(time(NULL)) and uses it for fragments,
// bomb and cat behaviour; cocos2d particles use random(). The oracle fork implements the same
// algorithms (COMPAT_DEBT O4), so a port run fed the oracle's seed reproduces its sequence.
#pragma once
#include <cstdint>

namespace hom {

class AppleRand {  // rand() / srand() / rand_r()
public:
    void seed(uint32_t s) { next_ = s; }
    uint32_t state() const { return next_; }
    int32_t next();
    static int32_t step(uint32_t& ctx);  // do_rand()
private:
    uint32_t next_ = 1;  // Apple: static u_long next = 1;
};

class AppleRandom {  // random() / srandom(), TYPE_3
public:
    AppleRandom();
    void seed(uint32_t s);
    int32_t next();
private:
    uint32_t state_[31];
    int f_ = 3;  // SEP_3
    int r_ = 0;
};

}  // namespace hom
