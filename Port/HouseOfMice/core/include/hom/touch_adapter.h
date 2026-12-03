// House of Mice port: the input adapter between the platform's touch events and Game::touch (COMPAT_DEBT P1). Port
// addition: it gives the core the touch stream UIKit gave the original, whatever the platform sends. Shared by the app
// (PlayScene) and tools/hom_input_stress.cpp, so the stress replay runs the adapter that ships.
// The iOS stream's properties it restores:
// - one finger (the original's view is single-touch: setMultipleTouchEnabled: only on Outfit7's promo views): the
//   first touch owns the game, other fingers are ignored until it ends or is cancelled (audit 2026-12-01);
// - whole points (UITouch locations on the non-retina iPad; a scaled window gives fractions, and the camera drag's
//   per-move truncation lost them: audit 2026-12-01);
// - no move to the point already delivered (UIKit sends touchesMoved only when the location changed; -[RailObj
//   ccTouchMoved:] 0x1ea20 divides by the move's length, so such a move set the rail thumb to NaN: B36).
#pragma once
#include <cmath>
#include <cstdint>

namespace hom {

class TouchAdapter {
public:
    // listener level (touch began): a finger other than the one that owns the game is refused (other_finger), the
    // listener may refuse for its own reasons (menus), and a touch it takes claims the game
    bool other_finger(intptr_t id) const { return finger_ >= 0 && id != finger_; }
    void claim(intptr_t id) { finger_ = id; }
    // touch ended or cancelled (any finger the listener let through)
    void release() { finger_ = -1; }
    bool finger_down() const { return finger_ >= 0; }
    // delivery level: whole points; false (dropped) for a move to the point already delivered
    bool deliver(char phase, float x, float y, float* ox, float* oy) {
        const float tx = std::round(x), ty = std::round(y);
        if (phase == 'M' && tx == last_x_ && ty == last_y_) return false;
        last_x_ = tx, last_y_ = ty;
        *ox = tx, *oy = ty;
        return true;
    }

private:
    intptr_t finger_ = -1;
    float last_x_ = -1.0e9f, last_y_ = -1.0e9f;
};

}  // namespace hom
