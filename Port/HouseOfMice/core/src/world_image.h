// House of Mice port: the allocation state an empty b2World keeps (port addition for the aim-path hint's rebase,
// COMPAT_DEBT A5; not part of the original). After a level's bodies are destroyed the world holds no bodies, joints or
// contacts, but its broad-phase tree keeps its node pool and free-list order, which decide the proxy ids of the next
// level's fixtures (and so the pair, contact and solver order), plus the move buffer and the last step's 1/dt.
#pragma once

#include <cstdint>
#include <vector>

class b2World;

namespace hom {

struct WorldImage {
    std::vector<unsigned char> nodes;  // the tree's node pool, m_nodeCapacity nodes byte for byte
    int32_t root = -1, node_count = 0, node_capacity = 0, free_list = -1, insertion_count = 0;
    uint32_t path = 0;
    std::vector<int32_t> move;  // m_moveBuffer[0 .. m_moveCapacity)
    int32_t move_count = 0, proxy_count = 0, query_proxy_id = 0;
    float inv_dt0 = 0.0f;
    int32_t flags = 0;
    bool empty = false;  // the world had no bodies, joints or contacts when taken
};

WorldImage take_world_image(b2World& w);
// Only between two empty worlds (returns false and changes nothing otherwise)
bool apply_world_image(b2World& w, const WorldImage& img);

}  // namespace hom
