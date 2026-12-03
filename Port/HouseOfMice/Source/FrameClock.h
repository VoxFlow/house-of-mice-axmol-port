// House of Mice: the frame clock the game steps on (moved unchanged from AimAssist.h, 2026-12-03, so the play code does
// not depend on the dev assist).
#pragma once

namespace frame_clock
{
// CCDirector calculateDeltaTime (C014) on the oracle's virtual clock (16667 us per frame): the dt of level tick `tick`.
// One definition for the app, the aim-path hint (AimHint.h) and the dev assist's preview
float frame_dt(long tick);
}  // namespace frame_clock
