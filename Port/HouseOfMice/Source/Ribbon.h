// House of Mice: native port of the game's cocos2d CCMotionStreak / CCRibbon / CCRibbonSegment (the bomb's paw track,
// visual_spec §4 Track). Source: cocos2d-iphone CCRibbon.m (Vendor/cocos2d-iphone/1.0.0_135b525336, same algorithm)
// checked against the game's binary, which links a different cocos2d revision:
//  - -[CCMotionStreak update:] 0x62f3c takes `location = [self position]` (0x62f50), not convertToWorldSpace: as in the
//    vendored 1.0.0/1.0.1/rc3 sources, so the ribbon's points are in the streak's parent space (the tiled map): a track
//    stays on its path when the camera scrolls (oracle scr_trail_lr05, K24);
//  - -[CCRibbon addPointAt:width:] 0x6f634: perpendicular via ccpToAngle + pi/2 (0x6f6f0), 50 points per segment
//    (0x6f892, 0x6f8d6); -[CCRibbonSegment draw:fadeTime:color:] 0x6eea8: drawn while begin < 50 (0x6eec0), alpha
//    255 - alive*255 (0x6ef2a/0x6ef30).
// Drawing: one triangle strip per segment (V2F_T2F_C4B, POSITION_TEXTURE_COLOR, blend SRC_ALPHA / ONE_MINUS_SRC_ALPHA),
// texture repeated along the length (GL_REPEAT, v = path length / textureLength), u across the width.
#pragma once

#include <memory>
#include <vector>

#include "axmol.h"
#include "renderer/CustomCommand.h"

class Ribbon : public ax::Node
{
public:
    // +[CCRibbon ribbonWithWidth:image:length:color:fade:]
    static Ribbon* create(ax::Texture2D* tex, float width, float length, ax::Color4B color, float fade);
    void addPointAt(ax::Vec2 location, float w);
    void step(float delta) { _curTime += delta, _delta = delta; }  // -[CCRibbon update:]
    void draw(ax::Renderer* renderer, const ax::Mat4& transform, uint32_t flags) override;

private:
    struct Segment
    {
        float verts[50 * 4];  // two (x, y) vertices per point
        float coords[50 * 4];
        float creationTime[50];
        uint8_t colors[50 * 8];
        unsigned end = 0, begin = 0;
        bool finished = false;
        ax::CustomCommand cmd;
        bool cmdReady = false;
        void reset() { end = 0, begin = 0, finished = false; }
    };
    bool init(ax::Texture2D* tex, float width, float length, ax::Color4B color, float fade);
    static ax::Vec2 rotatePoint(ax::Vec2 v, float a);
    void prepare(Segment& s);

    std::vector<std::unique_ptr<Segment>> _segments;
    ax::Texture2D* _texture = nullptr;
    ax::backend::ProgramState* _ps = nullptr;
    ax::backend::UniformLocation _mvp, _tex;
    float _textureLength = 1.0f, _fadeTime = 1.0f, _curTime = 0.0f, _delta = 0.0f, _texVPos = 0.0f, _lastWidth = 0.0f;
    ax::Vec2 _lastLocation;
    bool _pastFirstPoint = false;
    ax::Color4B _color;

public:
    ~Ribbon() override;
};

// The game's CCMotionStreak: a node on the tiled map that follows the bomb sprite (Bomb update sets its position every
// tick, visual_spec §4) and feeds the ribbon in its parent's space.
class RibbonStreak : public ax::Node
{
public:
    // +[CCMotionStreak streakWithFade:minSeg:image:width:length:color:]
    static RibbonStreak* create(float fade, float minSeg, ax::Texture2D* tex, float width, float length, ax::Color4B color);
    // -[CCMotionStreak update:] 0x62f3c, run once per frame
    void streakUpdate(float delta);

private:
    Ribbon* _ribbon = nullptr;
    float _segThreshold = 0.0f, _width = 0.0f;
    ax::Vec2 _lastLocation;  // CGPointZero at init
};
