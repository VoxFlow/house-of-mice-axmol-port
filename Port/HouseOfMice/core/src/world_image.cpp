// House of Mice port: see world_image.h. Box2D 2.1.2 keeps these members private and the vendored sources stay
// unchanged (their hashes are pinned), so they are reached through pointers to members named in explicit template
// instantiations, where access checking does not apply ([temp.explicit]/12 in C++17): standard C++, no layout tricks.
#include "world_image.h"

#include <cstring>

#include <Box2D/Box2D.h>

namespace hom {
namespace {

template <typename Tag, typename Tag::type M>
struct Steal {
    friend typename Tag::type member(Tag) { return M; }
};

#define HOM_STEAL(NAME, CLASS, TYPE, FIELD)            \
    struct NAME {                                      \
        using type = TYPE CLASS::*;                    \
        friend type member(NAME);                      \
    };                                                 \
    template struct Steal<NAME, &CLASS::FIELD>;

HOM_STEAL(WorldCm, b2World, b2ContactManager, m_contactManager)
HOM_STEAL(WorldInvDt0, b2World, float32, m_inv_dt0)
HOM_STEAL(WorldFlags, b2World, int32, m_flags)
HOM_STEAL(BpTree, b2BroadPhase, b2DynamicTree, m_tree)
HOM_STEAL(BpProxyCount, b2BroadPhase, int32, m_proxyCount)
HOM_STEAL(BpMove, b2BroadPhase, int32*, m_moveBuffer)
HOM_STEAL(BpMoveCap, b2BroadPhase, int32, m_moveCapacity)
HOM_STEAL(BpMoveCount, b2BroadPhase, int32, m_moveCount)
HOM_STEAL(BpQuery, b2BroadPhase, int32, m_queryProxyId)
HOM_STEAL(TreeRoot, b2DynamicTree, int32, m_root)
HOM_STEAL(TreeNodes, b2DynamicTree, b2DynamicTreeNode*, m_nodes)
HOM_STEAL(TreeCount, b2DynamicTree, int32, m_nodeCount)
HOM_STEAL(TreeCap, b2DynamicTree, int32, m_nodeCapacity)
HOM_STEAL(TreeFree, b2DynamicTree, int32, m_freeList)
HOM_STEAL(TreePath, b2DynamicTree, uint32, m_path)
HOM_STEAL(TreeIns, b2DynamicTree, int32, m_insertionCount)
#undef HOM_STEAL

bool is_empty(b2World& w) {
    const b2ContactManager& cm = w.*member(WorldCm{});
    return w.GetBodyCount() == 0 && w.GetJointCount() == 0 && cm.m_contactCount == 0 &&
           cm.m_broadPhase.*member(BpProxyCount{}) == 0;
}

}  // namespace

WorldImage take_world_image(b2World& w) {
    WorldImage img;
    b2BroadPhase& bp = (w.*member(WorldCm{})).m_broadPhase;
    b2DynamicTree& t = bp.*member(BpTree{});
    img.node_capacity = t.*member(TreeCap{});
    const auto* first = reinterpret_cast<const unsigned char*>(t.*member(TreeNodes{}));
    img.nodes.assign(first, first + static_cast<size_t>(img.node_capacity) * sizeof(b2DynamicTreeNode));
    img.root = t.*member(TreeRoot{});
    img.node_count = t.*member(TreeCount{});
    img.free_list = t.*member(TreeFree{});
    img.path = t.*member(TreePath{});
    img.insertion_count = t.*member(TreeIns{});
    const int32 cap = bp.*member(BpMoveCap{});
    const int32* mv = bp.*member(BpMove{});
    img.move.assign(mv, mv + cap);
    img.move_count = bp.*member(BpMoveCount{});
    img.proxy_count = bp.*member(BpProxyCount{});
    img.query_proxy_id = bp.*member(BpQuery{});
    img.inv_dt0 = w.*member(WorldInvDt0{});
    img.flags = w.*member(WorldFlags{});
    img.empty = is_empty(w);
    return img;
}

bool apply_world_image(b2World& w, const WorldImage& img) {
    if (!img.empty || !is_empty(w) || img.node_capacity <= 0 || img.move.empty()) return false;
    b2BroadPhase& bp = (w.*member(WorldCm{})).m_broadPhase;
    b2DynamicTree& t = bp.*member(BpTree{});
    // the node pool: b2Alloc'd by the tree (b2DynamicTree::AllocateNode grows it with b2Alloc / b2Free)
    auto* nodes = static_cast<b2DynamicTreeNode*>(b2Alloc(static_cast<int32>(img.nodes.size())));
    std::memcpy(nodes, img.nodes.data(), img.nodes.size());
    b2Free(t.*member(TreeNodes{}));
    t.*member(TreeNodes{}) = nodes;
    t.*member(TreeCap{}) = img.node_capacity;
    t.*member(TreeRoot{}) = img.root;
    t.*member(TreeCount{}) = img.node_count;
    t.*member(TreeFree{}) = img.free_list;
    t.*member(TreePath{}) = img.path;
    t.*member(TreeIns{}) = img.insertion_count;
    auto* mv = static_cast<int32*>(b2Alloc(static_cast<int32>(img.move.size() * sizeof(int32))));
    std::memcpy(mv, img.move.data(), img.move.size() * sizeof(int32));
    b2Free(bp.*member(BpMove{}));
    bp.*member(BpMove{}) = mv;
    bp.*member(BpMoveCap{}) = static_cast<int32>(img.move.size());
    bp.*member(BpMoveCount{}) = img.move_count;
    bp.*member(BpProxyCount{}) = img.proxy_count;
    bp.*member(BpQuery{}) = img.query_proxy_id;
    w.*member(WorldInvDt0{}) = img.inv_dt0;
    w.*member(WorldFlags{}) = img.flags;
    return true;
}

}  // namespace hom
