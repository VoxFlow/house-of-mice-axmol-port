// House of Mice: the out-of-game screens (SourceTruth/menus_spec_20261111.md): logo, main menu with options, stage
// select + level select, extra, movies. Positions are the original iPad values (768 x 1024, y up).
#pragma once

#include <functional>

#include "axmol.h"

namespace Menus
{
ax::Scene* initialLoading();                      // Scene_Loading param 0 (section 6.1): the app's first scene
ax::Scene* logo();                                // Scene_Logo (section 1)
// Layer_Loading_InterScene (section 6.2): mode 1 to a game level, 2 to the menus. Shows the loading scene only when
// DoWeHaveToShowLoadingScene: says so (a texture is not loaded yet), else a 0.25 s fade straight to next().
void go(int mode, std::function<ax::Scene*()> next);
ax::Scene* mainMenu();                            // Scene_MainMenu (section 2)
ax::Scene* levelSel(int stage, int openMode);     // Scene_LevelSel (sections 4, 5): openMode 0 menu, 1 back from a game, 2 unlock
ax::Scene* extra();                               // Scene_Extra (section 7)
// Scene_Movie (section 7): plays <name>.mp4 from t, any tap skips, then a 0.25 s fade to next()
ax::Scene* movie(const std::string& name, float t, std::function<ax::Scene*()> next);
ax::TransitionFade* fade(float d, ax::Scene* s);  // CCTransitionFade through black
void tapSound();                                  // sfx_button_tap
}  // namespace Menus
