// House of Mice core unit tests. Expected values come from independent sources (published reference
// values, the oracle dump, IEEE definitions), never from the code under test. Exit code = failures.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "hom/apple_random.h"
#include "hom/hom_math.h"
#include "hom/ref_table.h"

static int g_fail = 0;
#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
            ++g_fail;                                                     \
        }                                                                 \
    } while (0)

static uint32_t bits(float f) {
    uint32_t b;
    std::memcpy(&b, &f, 4);
    return b;
}


namespace hom {
float float_policy_probe(float a, float b, float c);  // src/float_probe.cpp, built with the core's float flags
}

// libm results the oracle-verified port computes with (hom_math.h: double libm, rounded once), recorded on the verified
// Windows build (UCRT) on 2026-12-01. Another platform's libm (bionic on Android, libm on iOS/macOS) may round a value
// differently; this table makes such a difference a failing test, not a silent drift from the original (platform audit).
struct Golden {
    const char* fn;
    uint32_t a, b, want;
};
static const Golden kGolden[] = {
    {"sinf", 0x3dcccccdu, 0, 0x3dcc7577u},
    {"cosf", 0x3dcccccdu, 0, 0x3f7eb898u},
    {"tanf", 0x3dcccccdu, 0, 0x3dcd7c44u},
    {"expf", 0x3ba3d70au, 0, 0x3f80a440u},
    {"logf", 0x3dcccccdu, 0, 0xc0135d8eu},
    {"sinf", 0x3eaaa64cu, 0, 0x3ea781efu},
    {"cosf", 0x3eaaa64cu, 0, 0x3f71e96au},
    {"tanf", 0x3eaaa64cu, 0, 0x3eb14340u},
    {"expf", 0x3c88850au, 0, 0x3f8226a8u},
    {"logf", 0x3eaaa64cu, 0, 0xbf8ca29bu},
    {"sinf", 0x3f490fdbu, 0, 0x3f3504f3u},
    {"cosf", 0x3f490fdbu, 0, 0x3f3504f3u},
    {"tanf", 0x3f490fdbu, 0, 0x3f800000u},
    {"expf", 0x3d20d97cu, 0, 0x3f852066u},
    {"logf", 0x3f490fdbu, 0, 0xbe775cacu},
    {"sinf", 0x3f800000u, 0, 0x3f576aa4u},
    {"cosf", 0x3f800000u, 0, 0x3f0a5140u},
    {"tanf", 0x3f800000u, 0, 0x3fc75923u},
    {"expf", 0x3d4ccccdu, 0, 0x3f86900du},
    {"logf", 0x3f800000u, 0, 0x00000000u},
    {"sinf", 0x3fc90fdbu, 0, 0x3f800000u},
    {"cosf", 0x3fc90fdbu, 0, 0xb33bbd2eu},
    {"expf", 0x3da0d97cu, 0, 0x3f8a755bu},
    {"logf", 0x3fc90fdbu, 0, 0x3ee735dau},
    {"sinf", 0x400ccccdu, 0, 0x3f4ef99eu},
    {"cosf", 0x400ccccdu, 0, 0xbf16a803u},
    {"tanf", 0x400ccccdu, 0, 0xbfafd96eu},
    {"expf", 0x3de147aeu, 0, 0x3f8ee233u},
    {"logf", 0x400ccccdu, 0, 0x3f49d858u},
    {"sinf", 0x40490fdbu, 0, 0xb3bbbd2eu},
    {"cosf", 0x40490fdbu, 0, 0xbf800000u},
    {"tanf", 0x40490fdbu, 0, 0x33bbbd2eu},
    {"expf", 0x3e20d97cu, 0, 0x3f95c578u},
    {"logf", 0x40490fdbu, 0, 0x3f928683u},
    {"sinf", 0x40800000u, 0, 0xbf41bdcfu},
    {"cosf", 0x40800000u, 0, 0xbf275530u},
    {"tanf", 0x40800000u, 0, 0x3f94337du},
    {"expf", 0x3e4ccccdu, 0, 0x3f9c56edu},
    {"logf", 0x40800000u, 0, 0x3fb17218u},
    {"sinf", 0x40b00000u, 0, 0xbf349e4au},
    {"cosf", 0x40b00000u, 0, 0x3f356b62u},
    {"tanf", 0x40b00000u, 0, 0xbf7ede99u},
    {"expf", 0x3e8ccccdu, 0, 0x3fa88414u},
    {"logf", 0x40b00000u, 0, 0x3fda352fu},
    {"sinf", 0x40c90fdbu, 0, 0x343bbd2eu},
    {"cosf", 0x40c90fdbu, 0, 0x3f800000u},
    {"tanf", 0x40c90fdbu, 0, 0x343bbd2eu},
    {"expf", 0x3ea0d97cu, 0, 0x3faf3eecu},
    {"logf", 0x40c90fdbu, 0, 0x3feb3f8eu},
    {"sinf", 0xbe800000u, 0, 0xbe7d5777u},
    {"cosf", 0xbe800000u, 0, 0x3f780aa5u},
    {"tanf", 0xbe800000u, 0, 0xbe82bc2du},
    {"expf", 0xbc4ccccdu, 0, 0x3f7cd1e6u},
    {"sinf", 0xbfa66666u, 0, 0xbf76abc0u},
    {"cosf", 0xbfa66666u, 0, 0x3e88f59du},
    {"tanf", 0xbfa66666u, 0, 0xc06688d6u},
    {"expf", 0xbd851eb8u, 0, 0x3f6fe3a7u},
    {"sinf", 0xc0400000u, 0, 0xbe1081c3u},
    {"cosf", 0xc0400000u, 0, 0xbf7d7026u},
    {"tanf", 0xc0400000u, 0, 0x3e11f7b9u},
    {"expf", 0xbe19999au, 0, 0x3f5c575cu},
    {"sinf", 0x41480000u, 0, 0xbd87d3c6u},
    {"cosf", 0x41480000u, 0, 0x3f7f6fb5u},
    {"tanf", 0x41480000u, 0, 0xbd882080u},
    {"expf", 0x3f200000u, 0, 0x3fef22afu},
    {"logf", 0x41480000u, 0, 0x4021a58au},
    {"sinf", 0x42652ee1u, 0, 0x3f2df53au},
    {"cosf", 0x42652ee1u, 0, 0x3f3bd0c1u},
    {"tanf", 0x42652ee1u, 0, 0x3f6d1c93u},
    {"expf", 0x403758b4u, 0, 0x418c5ce1u},
    {"logf", 0x42652ee1u, 0, 0x40818b13u},
    {"sinf", 0x42c80000u, 0, 0xbf01a12eu},
    {"cosf", 0x42c80000u, 0, 0x3f5cc0eeu},
    {"tanf", 0x42c80000u, 0, 0xbf1653a7u},
    {"expf", 0x40a00000u, 0, 0x431469c5u},
    {"logf", 0x42c80000u, 0, 0x40935d8eu},
    {"sinf", 0x43b3f333u, 0, 0x3f7b81b8u},
    {"cosf", 0x43b3f333u, 0, 0xbe3f034au},
    {"tanf", 0x43b3f333u, 0, 0xc0a889a4u},
    {"expf", 0x418ff5c2u, 0, 0x4c793931u},
    {"logf", 0x43b3f333u, 0, 0x40bc58b0u},
    {"sinf", 0x447a1000u, 0, 0x3f70b812u},
    {"cosf", 0x447a1000u, 0, 0x3eae3ecau},
    {"tanf", 0x447a1000u, 0, 0x4030d4d6u},
    {"expf", 0x42480ccdu, 0, 0x638e4cacu},
    {"logf", 0x447a1000u, 0, 0x40dd0e61u},
    {"acosf", 0xbf800000u, 0, 0x40490fdbu},
    {"asinf", 0xbf800000u, 0, 0xbfc90fdbu},
    {"acosf", 0xbf7fbe77u, 0, 0x40463315u},
    {"asinf", 0xbf7fbe77u, 0, 0xbfc35650u},
    {"acosf", 0xbf3504f3u, 0, 0x4016cbe4u},
    {"asinf", 0xbf3504f3u, 0, 0xbf490fdau},
    {"acosf", 0xbe99999au, 0, 0x3ff01006u},
    {"asinf", 0xbe99999au, 0, 0xbe9c00adu},
    {"acosf", 0x00000000u, 0, 0x3fc90fdbu},
    {"asinf", 0x00000000u, 0, 0x00000000u},
    {"acosf", 0x3df5c28fu, 0, 0x3fb9aa32u},
    {"asinf", 0x3df5c28fu, 0, 0x3df65a8au},
    {"acosf", 0x3f000000u, 0, 0x3f860a92u},
    {"asinf", 0x3f000000u, 0, 0x3f060a92u},
    {"acosf", 0x3f5db3d7u, 0, 0x3f060a92u},
    {"asinf", 0x3f5db3d7u, 0, 0x3f860a91u},
    {"acosf", 0x3f7ff972u, 0, 0x3c67b9d5u},
    {"asinf", 0x3f7ff972u, 0, 0x3fc74067u},
    {"acosf", 0x3f800000u, 0, 0x00000000u},
    {"asinf", 0x3f800000u, 0, 0x3fc90fdbu},
    {"atan2f", 0x3f800000u, 0x3f800000u, 0x3f490fdbu},
    {"atan2f", 0x3f000000u, 0xbf000000u, 0x4016cbe4u},
    {"atan2f", 0xc0000000u, 0x40400000u, 0xbf168757u},
    {"atan2f", 0x40400000u, 0xc0800000u, 0x401fe0bbu},
    {"atan2f", 0x3a83126fu, 0x40e00000u, 0x3915cbedu},
    {"atan2f", 0xc0d00000u, 0xbc23d70au, 0xbfc94244u},
    {"atan2f", 0x00000000u, 0xbf800000u, 0x40490fdbu},
    {"atan2f", 0x41400000u, 0x3e800000u, 0x3fc66549u},
    {"powf", 0x40000000u, 0x3f000000u, 0x3fb504f3u},
    {"powf", 0x41200000u, 0xbfc00000u, 0x3d0186e2u},
    {"powf", 0x3f400000u, 0x40400000u, 0x3ed80000u},
    {"powf", 0x3f8ccccdu, 0x42200000u, 0x42350985u},
};

static float fl(uint32_t u) {
    float f;
    std::memcpy(&f, &u, 4);
    return f;
}

int main() {
    // Park & Miller 1988 (CACM 31(10)): seed 1, after 10000 steps the state is 1043618065.
    {
        uint32_t s = 1;
        for (int i = 0; i < 10000; ++i) hom::AppleRand::step(s);
        CHECK(s == 1043618065u);
    }
    // rand() with the default seed (Apple: next = 1) returns 16807 first.
    {
        hom::AppleRand r;
        CHECK(r.next() == 16807);
    }
    // random(): same seed, same sequence; different seeds differ.
    {
        hom::AppleRandom a, b, c;
        a.seed(42);
        b.seed(42);
        c.seed(43);
        bool all_same = true, any_diff = false;
        for (int i = 0; i < 100; ++i) {
            int32_t x = a.next(), y = b.next(), z = c.next();
            all_same = all_same && x == y;
            any_diff = any_diff || x != z;
            CHECK(x >= 0);
        }
        CHECK(all_same);
        CHECK(any_diff);
    }
    // Float policy (P5): no fused multiply-add. a = b = 1 + 2^-12, c = -(1 + 2^-11): a * b rounds to 1 + 2^-11, so the
    // unfused result is exactly 0; a fused one keeps the 2^-24 the product rounded away.
    {
        volatile float a = fl(0x3F800800u), b = fl(0x3F800800u), c = fl(0xBF801000u);
        CHECK(bits(hom::float_policy_probe(a, b, c)) == 0u);
        CHECK(bits(std::fma(static_cast<float>(a), static_cast<float>(b), static_cast<float>(c))) == 0x33800000u);  // fused: 2^-24 (the inputs tell the two apart)
    }
    // libm golden values (P4/O5): bit-exact against the verified build
    {
        int bad = 0;
        for (const Golden& g : kGolden) {
            const float a = fl(g.a), b = fl(g.b);
            float r = 0.0f;
            const std::string fn = g.fn;
            if (fn == "sinf") r = hom::sinf(a);
            else if (fn == "cosf") r = hom::cosf(a);
            else if (fn == "tanf") r = hom::tanf(a);
            else if (fn == "asinf") r = hom::asinf(a);
            else if (fn == "acosf") r = hom::acosf(a);
            else if (fn == "atan2f") r = hom::atan2f(a, b);
            else if (fn == "expf") r = hom::expf(a);
            else if (fn == "logf") r = hom::logf(a);
            else if (fn == "powf") r = hom::powf(a, b);
            if (bits(r) != g.want) {
                std::printf("FAIL libm golden %s(%08x, %08x) = %08x, want %08x\n", g.fn, g.a, g.b, bits(r), g.want);
                ++bad;
            }
        }
        CHECK(bad == 0);
    }
    // Math policy: float result is the double result rounded once.
    {
        const float xs[] = {0.0f, 0.5f, 1.0f, -2.75f, 3.14159265f, 100.0f};
        for (float x : xs) {
            CHECK(bits(hom::sinf(x)) == bits(static_cast<float>(std::sin(static_cast<double>(x)))));
            CHECK(bits(hom::cosf(x)) == bits(static_cast<float>(std::cos(static_cast<double>(x)))));
        }
        CHECK(hom::sinf(0.0f) == 0.0f);
        CHECK(hom::cosf(0.0f) == 1.0f);
    }
    // Type table: values checked against the oracle dump (Reports/20261111/oracle_lr1o/refdata.txt).
    {
        CHECK(hom::ref_table().size() == 33);
        const hom::RefData* bomb = hom::find_ref("OBJ_STARRING_BOMB");
        CHECK(bomb != nullptr);
        if (bomb) {
            CHECK(bomb->shape_type == 1);
            CHECK(bits(bomb->radius) == 0x3f200000u);
            CHECK(bits(bomb->weight) == 0x3fd9999au);
            CHECK(bomb->sfx_destroy == "sfx_bomb_explosion.caf");
        }
        const hom::RefData* cat = hom::find_ref("OBJ_STARRING_CAT");
        CHECK(cat != nullptr);
        if (cat) {
            CHECK(cat->verts.size() == 16);
            CHECK(bits(cat->verts[0]) == 0x3f500000u);  // the v54 immediate in BuildRefTable
        }
        const hom::RefData* item = hom::find_ref("OBJ_STARRING_ITEM");
        CHECK(item && item->is_sensor == 1 && item->verts.size() == 6);
        CHECK(hom::find_ref("NO_SUCH_TYPE") == nullptr);
    }
    std::printf("%s: %d failure(s)\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail;
}
