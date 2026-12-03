# Box2D 2.1.2: deviations from the cocos2d-iphone 1.0.0 bundle

`BOX2D_FILES.sha256` lists the hashes of the files as cocos2d-iphone 1.0.0 bundled them. The game did not link
that bundle unchanged: it built its own copy (`HouseOfMiceTrunk/libs/Box2D`, path string in the binary). Every
place where the game's copy is proven to differ is changed here to match the game, and listed below. Files
not listed must still match the manifest.

| file | change | evidence | registry |
|---|---|---|---|
| `Box2D/Common/b2Settings.h` | `b2_velocityThreshold` 1.0f -> 0.0f (its only use is the b2ContactSolver ctor restitution test) | `b2ContactSolver` ctor 0x46ae2 compares vRel with #0; lr4, lr5, lr15 bit-identical only with the change | C043 |
| `Box2D/Common/b2Settings.h` | `b2_maxPolygonVertices` 8 -> 12 (b2PolygonShape layout; b2TimeOfImpact push-back bound) | b2PolygonShape::Set 0x42500 assert string `2 <= count && count <= 12`; Clone 0x41e04 `movs r1, #0xd8`; b2TimeOfImpact 0x406ca `movs r0, #0xc` | C045 |

## Port code that reads or writes private members (no source change)

`core/src/world_image.cpp` (the aim-path hint's rebase, COMPAT_DEBT A5) reads and writes private members of b2World
(`m_contactManager`, `m_inv_dt0`, `m_flags`), b2BroadPhase (`m_tree`, `m_proxyCount`, `m_moveBuffer`, `m_moveCapacity`,
`m_moveCount`, `m_queryProxyId`) and b2DynamicTree (`m_root`, `m_nodes`, `m_nodeCount`, `m_nodeCapacity`, `m_freeList`,
`m_path`, `m_insertionCount`) through member pointers named in explicit template instantiations, so the files above
stay as listed. A change to these members' names or types breaks that file's build, not the game silently.
