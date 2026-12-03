// Float policy probe (COMPAT_DEBT P5, platform audit 2026-12-01): compiled with the core's flags, so a build that fuses
// multiply-add (clang/GCC on ARM64 by default, or any toolchain that drops -ffp-contract=off) is caught by hom_core_tests
// instead of drifting silently from the original, whose ARMv7 VFP code multiplies and adds separately.
namespace hom {
float float_policy_probe(float a, float b, float c) { return a * b + c; }
}  // namespace hom
