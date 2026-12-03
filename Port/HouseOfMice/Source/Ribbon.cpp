// House of Mice: native port of the game's CCMotionStreak / CCRibbon / CCRibbonSegment (see Ribbon.h).
#include "Ribbon.h"

#include <cmath>

using namespace ax;

Ribbon* Ribbon::create(Texture2D* tex, float width, float length, Color4B color, float fade)
{
    auto r = new Ribbon();
    if (r->init(tex, width, length, color, fade))
    {
        r->autorelease();
        return r;
    }
    delete r;
    return nullptr;
}

Ribbon::~Ribbon()
{
    AX_SAFE_RELEASE(_ps);
    AX_SAFE_RELEASE(_texture);
}

// -[CCRibbon initWithWidth:image:length:color:fade:] 0x6f184
bool Ribbon::init(Texture2D* tex, float width, float length, Color4B color, float fade)
{
    if (!Node::init() || !tex) return false;
    _segments.push_back(std::make_unique<Segment>());  // 1 initial segment
    _textureLength = length;
    _color         = color;
    _fadeTime      = fade;
    _lastLocation  = Vec2::ZERO;
    _lastWidth     = width / 2;
    _texture       = tex;
    _texture->retain();
    // ccTexParams { GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_REPEAT }
    Texture2D::TexParams p;
    p.minFilter = p.magFilter = backend::SamplerFilter::LINEAR;
    p.sAddressMode = p.tAddressMode = backend::SamplerAddressMode::REPEAT;
    _texture->setTexParameters(p);
    auto program = backend::Program::getBuiltinProgram(backend::ProgramType::POSITION_TEXTURE_COLOR);
    _ps          = new backend::ProgramState(program);
    _mvp         = _ps->getUniformLocation("u_MVPMatrix");
    _tex         = _ps->getUniformLocation("u_tex0");
    // V2F_T2F_C4B, as Axmol's MotionStreak sets it up
    const auto& attrs = program->getActiveAttributes();
    auto layout       = _ps->getMutableVertexLayout();
    if (auto it = attrs.find("a_position"); it != attrs.end())
        layout->setAttrib("a_position", it->second.location, backend::VertexFormat::FLOAT2, 0, false);
    if (auto it = attrs.find("a_texCoord"); it != attrs.end())
        layout->setAttrib("a_texCoord", it->second.location, backend::VertexFormat::FLOAT2, 2 * sizeof(float), false);
    if (auto it = attrs.find("a_color"); it != attrs.end())
        layout->setAttrib("a_color", it->second.location, backend::VertexFormat::UBYTE4, 4 * sizeof(float), true);
    layout->setStride(4 * sizeof(float) + 4 * sizeof(uint8_t));
    _ps->setTexture(_tex, 0, _texture->getBackendTexture());
    return true;
}

// -[CCRibbon rotatePoint:rotation:]
Vec2 Ribbon::rotatePoint(Vec2 vec, float a)
{
    const float xtemp = (vec.x * cosf(a)) - (vec.y * sinf(a));
    vec.y             = (vec.x * sinf(a)) + (vec.y * cosf(a));
    vec.x             = xtemp;
    return vec;
}

// -[CCRibbon addPointAt:width:] 0x6f634 (CC_CONTENT_SCALE_FACTOR is 1 on the iPad build)
void Ribbon::addPointAt(Vec2 location, float w)
{
    w = w * 0.5f;
    if (!_pastFirstPoint)
    {
        _lastWidth      = w;
        _lastLocation   = location;
        _pastFirstPoint = true;
        return;
    }
    const Vec2 sub  = _lastLocation - location;
    const float r   = atan2f(sub.y, sub.x) + static_cast<float>(M_PI_2);  // ccpToAngle + M_PI_2
    const Vec2 p1   = rotatePoint(Vec2(-w, 0), r) + location;
    const Vec2 p2   = rotatePoint(Vec2(w, 0), r) + location;
    const float len = sqrtf(powf(_lastLocation.x - location.x, 2) + powf(_lastLocation.y - location.y, 2));
    const float tend = _texVPos + len / _textureLength;

    // finished segments other than the last are dropped (the original keeps them for reuse; not drawn either way)
    Segment* last = _segments.back().get();
    _segments.erase(std::remove_if(_segments.begin(), _segments.end(),
                                   [last](const std::unique_ptr<Segment>& s) { return s.get() != last && s->finished; }),
                    _segments.end());
    Segment* seg = _segments.back().get();
    if (seg->end >= 50)
    {
        auto n             = std::make_unique<Segment>();
        n->creationTime[0] = seg->creationTime[seg->end - 1];
        const unsigned v = (seg->end - 1) * 4, c = (seg->end - 1) * 4;
        for (int k = 0; k < 4; ++k) n->verts[k] = seg->verts[v + k], n->coords[k] = seg->coords[c + k];
        n->end++;
        _segments.push_back(std::move(n));
        seg = _segments.back().get();
    }
    if (seg->end == 0)
    {
        const Vec2 lp1        = rotatePoint(Vec2(-_lastWidth, 0), r) + _lastLocation;
        const Vec2 lp2        = rotatePoint(Vec2(+_lastWidth, 0), r) + _lastLocation;
        seg->creationTime[0]  = _curTime - _delta;
        seg->verts[0]         = lp1.x;
        seg->verts[1]         = lp1.y;
        seg->verts[2]         = lp2.x;
        seg->verts[3]         = lp2.y;
        seg->coords[0]        = 0.0f;
        seg->coords[1]        = _texVPos;
        seg->coords[2]        = 1.0f;
        seg->coords[3]        = _texVPos;
        seg->end++;
    }
    const unsigned v = seg->end * 4, c = seg->end * 4;
    seg->creationTime[seg->end] = _curTime;
    seg->verts[v]               = p1.x;
    seg->verts[v + 1]           = p1.y;
    seg->verts[v + 2]           = p2.x;
    seg->verts[v + 3]           = p2.y;
    seg->coords[c]              = 0.0f;
    seg->coords[c + 1]          = tend;
    seg->coords[c + 2]          = 1.0f;
    seg->coords[c + 3]          = tend;
    _texVPos                    = tend;
    _lastLocation               = location;
    _lastWidth                  = w;
    seg->end++;
}

void Ribbon::prepare(Segment& s)
{
    if (s.cmdReady) return;
    s.cmd.setDrawType(CustomCommand::DrawType::ARRAY);
    s.cmd.setPrimitiveType(CustomCommand::PrimitiveType::TRIANGLE_STRIP);
    s.cmd.createVertexBuffer(4 * sizeof(float) + 4, 100, CustomCommand::BufferUsage::DYNAMIC);
    s.cmd.getPipelineDescriptor().programState = _ps;
    s.cmdReady = true;
}

// -[CCRibbon draw] 0x6f478 and -[CCRibbonSegment draw:fadeTime:color:] 0x6eea8
void Ribbon::draw(Renderer* renderer, const Mat4& transform, uint32_t flags)
{
    const Mat4 mvp = _director->getMatrix(MATRIX_STACK_TYPE::MATRIX_STACK_PROJECTION) * transform;
    _ps->setUniform(_mvp, mvp.m, sizeof(Mat4));
    const BlendFunc blend{backend::BlendFactor::SRC_ALPHA, backend::BlendFactor::ONE_MINUS_SRC_ALPHA};
    for (auto& sp : _segments)
    {
        Segment& s = *sp;
        if (s.begin >= 50)
        {
            s.finished = true;
            continue;
        }
        // the alpha of every live point; points older than the fade time drop out (begin++)
        for (unsigned i = s.begin; i < s.end; ++i)
        {
            const unsigned idx = i * 8;
            s.colors[idx] = s.colors[idx + 4] = _color.r;
            s.colors[idx + 1] = s.colors[idx + 5] = _color.g;
            s.colors[idx + 2] = s.colors[idx + 6] = _color.b;
            if (_curTime == 0)
            {
                s.colors[idx + 3] = s.colors[idx + 7] = _color.a;  // no alpha over time: glColor4ub(color)
                continue;
            }
            const float alive = (_curTime - s.creationTime[i]) / _fadeTime;
            if (alive > 1)
            {
                s.begin++;
                s.colors[idx + 3] = s.colors[idx + 7] = 0;
            }
            else
                s.colors[idx + 3] = s.colors[idx + 7] = static_cast<uint8_t>(255.f - (alive * 255.f));
        }
        if (s.end <= s.begin + 1) continue;  // fewer than 2 points: a strip of 2 vertices draws nothing
        prepare(s);
        struct V { float x, y, u, v; uint8_t c[4]; };
        V buf[100];
        unsigned n = 0;
        for (unsigned i = s.begin; i < s.end; ++i)
            for (int k = 0; k < 2; ++k, ++n)
            {
                buf[n] = {s.verts[i * 4 + k * 2], s.verts[i * 4 + k * 2 + 1], s.coords[i * 4 + k * 2], s.coords[i * 4 + k * 2 + 1],
                          {s.colors[i * 8 + k * 4], s.colors[i * 8 + k * 4 + 1], s.colors[i * 8 + k * 4 + 2], s.colors[i * 8 + k * 4 + 3]}};
            }
        s.cmd.updateVertexBuffer(buf, n * sizeof(V));
        s.cmd.init(_globalZOrder, blend);
        s.cmd.setVertexDrawInfo(0, n);
        renderer->addCommand(&s.cmd);
    }
}

RibbonStreak* RibbonStreak::create(float fade, float minSeg, Texture2D* tex, float width, float length, Color4B color)
{
    auto m = new RibbonStreak();
    m->init();
    m->autorelease();
    m->_segThreshold = minSeg;
    m->_width        = width;
    m->_lastLocation = Vec2::ZERO;
    m->_ribbon       = Ribbon::create(tex, m->_width, length, color, fade);
    if (m->_ribbon) m->addChild(m->_ribbon);
    return m;
}

void RibbonStreak::streakUpdate(float delta)
{
    if (!_ribbon) return;
    const Vec2 location = getPosition();  // 0x62f50: [self position], parent (map) space
    _ribbon->setPosition(-location);
    const float len = (_lastLocation - location).length();
    if (len > _segThreshold)
    {
        _ribbon->addPointAt(location, _width);
        _lastLocation = location;
    }
    _ribbon->step(delta);
}
