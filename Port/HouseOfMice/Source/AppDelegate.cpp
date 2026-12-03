/****************************************************************************
 Copyright (c) 2017-2018 Xiamen Yaji Software Co., Ltd.
 Copyright (c) 2019-present Axmol Engine contributors (see AUTHORS.md).

 https://axmol.dev/

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
 ****************************************************************************/

#include "UiUtil.h"
#include "ScreenFill.h"
#include "HomActionManager.h"
#include "AppDelegate.h"
#include <cmath>
#include "Menus.h"
#include "PlayScene.h"
#include "Document.h"
#include "Audio.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

#define USE_AUDIO_ENGINE 1

#if USE_AUDIO_ENGINE
#    include "audio/AudioEngine.h"
#endif

#if _AX_TESTS
#   include "doctest/doctest.h"
#endif

using namespace ax;


// Source-faithful reference mode: the iPad 1.0.3 portrait canvas, letterboxed (COMPAT_DEBT P2).
static ax::Size designResolutionSize = ax::Size(768, 1024);

AppDelegate::AppDelegate() {}

AppDelegate::~AppDelegate() {}

// if you want a different context, modify the value of gfxContextAttrs
// it will affect all platforms
void AppDelegate::initGfxContextAttrs()
{
    // set graphics context attributes: red,green,blue,alpha,depth,stencil,multisamplesCount
    GfxContextAttrs gfxContextAttrs = {8, 8, 8, 8, 24, 8, 0};
    // since axmol-2.2 vsync was enabled in engine by default
    // gfxContextAttrs.vsync = false;

    RenderView::setGfxContextAttrs(gfxContextAttrs);
}

// An interruption cancels the touch in progress, as on iOS (a system alert or the home button: touchesCancelled, the
// original's ccTouchCancelled path; the core's 'C'). On a PC, a mouse button released while the window is unfocused never
// reaches the view, so a drag or a held bomb stayed down (lifecycle audit 2026-12-01). A cancel for a touch that is not
// active is ignored by the view, and a later release of it too.
static void cancelActiveTouch()
{
    auto rv = Director::getInstance()->getRenderView();
    if (!rv) return;
    intptr_t id = 0;
    float x = 0.0f, y = 0.0f;
#if (AX_TARGET_PLATFORM != AX_PLATFORM_ANDROID) && (AX_TARGET_PLATFORM != AX_PLATFORM_IOS)
    if (auto impl = dynamic_cast<RenderViewImpl*>(rv); impl && impl->getWindow())
    {
        double cx = 0, cy = 0;
        glfwGetCursorPos(impl->getWindow(), &cx, &cy);
        x = static_cast<float>(cx / impl->getFrameZoomFactor());
        y = static_cast<float>(cy / impl->getFrameZoomFactor());
    }
#endif
    rv->handleTouchesCancel(1, &id, &x, &y);
}
// the frame interval: 0 in play (vsync paces)
static float playInterval()
{
    return 0.0f;
}

bool AppDelegate::applicationDidFinishLaunching()
{
    // initialize director
    auto director = Director::getInstance();
    {
        // cocos2d 1.0's action pass order (Source/HomActionManager.h, B27): before any node exists, so every node uses it
        auto am = new HomActionManager();
        director->getScheduler()->unscheduleUpdate(director->getActionManager());
        director->setActionManager(am);
        am->release();
        director->getScheduler()->scheduleUpdate(am, Scheduler::PRIORITY_SYSTEM, false);
    }
    auto renderView   = director->getRenderView();
    if (!renderView)
    {
#if (AX_TARGET_PLATFORM != AX_PLATFORM_ANDROID) && (AX_TARGET_PLATFORM != AX_PLATFORM_IOS)
        // PC window (COMPAT_DEBT P2): the iPad canvas at 0.8 (fits a 1080p screen), resizable, blurred bars when its shape
        // is not 3:4 (ScreenFill.h); F11 or Alt+Enter toggles fullscreen
        float ww = designResolutionSize.width, wh = designResolutionSize.height, wz = 0.8f;
        renderView = RenderViewImpl::createWithRect("House of Mice", ax::Rect(0, 0, ww, wh), wz, true);
#else
        renderView = RenderViewImpl::create("HouseOfMice");
#endif
        director->setRenderView(renderView);
    }

    // the converted game assets, made by Tools/prepare_assets.py from the player's copy (Content/hom, git-ignored)
    FileUtils::getInstance()->addSearchPath("hom");

    // turn on display FPS
    director->setStatsDisplay(false);

    // set FPS. the default value is 1.0/60 if you don't call this
    // Play: no frame cap of our own. The interval is 0, so vsync alone paces the frames (a 75 Hz display shows 75 fps, a
    // 500 Hz one 500); the game steps 60 ticks per second of real time and draws between them (PlayScene::update,
    // DrawSmoother). Review 2026-12-01: the old 1/240 interval is a sleep gate in the win32 loop that beat against vsync
    // (at 360 Hz a 1/240 gate allows only about 180 fps).
    director->setAnimationInterval(playInterval());
#if (AX_TARGET_PLATFORM != AX_PLATFORM_ANDROID) && (AX_TARGET_PLATFORM != AX_PLATFORM_IOS)
    director->getEventDispatcher()->addCustomEventListener(RenderViewImpl::EVENT_WINDOW_UNFOCUSED,
                                                           [](EventCustom*) { cancelActiveTouch(); });
#endif
    Audio::preloadAll();  // CocosDenshion loads a buffer on its first play and plays on time; Axmol loads asynchronously

    // The design resolution: the iPad's 768x1024 canvas, the bars around it filled with its blurred copy (ScreenFill.h;
    // --letterbox (PC) or HOM_SCREEN_FILL=letterbox: black bars)
    screen_fill::install();

#if !_AX_TESTS
    // create a scene. it's an autorelease object
    ax::Scene* scene = nullptr;
    if (!scene)
        scene = Menus::initialLoading();  // Scene_Loading (Layer_Loading_Initial) -> Scene_Logo -> Scene_MainMenu

    // run
    director->runWithScene(scene);
#    if (AX_TARGET_PLATFORM != AX_PLATFORM_ANDROID) && (AX_TARGET_PLATFORM != AX_PLATFORM_IOS)
    auto keys  = EventListenerKeyboard::create();
    auto alt   = std::make_shared<bool>(false);
    keys->onKeyPressed = [alt](EventKeyboard::KeyCode k, Event*) {
        if (k == EventKeyboard::KeyCode::KEY_LEFT_ALT || k == EventKeyboard::KeyCode::KEY_RIGHT_ALT) *alt = true;
        if (k == EventKeyboard::KeyCode::KEY_F11 || (*alt && k == EventKeyboard::KeyCode::KEY_ENTER))
        {
            auto v = static_cast<RenderViewImpl*>(Director::getInstance()->getRenderView());
            if (v->isFullscreen())
                v->setWindowed(static_cast<int>(designResolutionSize.width), static_cast<int>(designResolutionSize.height));  // the 0.8 frame zoom is applied by the view
            else
                v->setFullscreen();
        }
    };
    keys->onKeyReleased = [alt](EventKeyboard::KeyCode k, Event*) {
        if (k == EventKeyboard::KeyCode::KEY_LEFT_ALT || k == EventKeyboard::KeyCode::KEY_RIGHT_ALT) *alt = false;
    };
    director->getEventDispatcher()->addEventListenerWithFixedPriority(keys, 1);
#    endif
#endif

    return true;
}

// This function will be called when the app is inactive. Note, when receiving a phone call it is invoked.
void AppDelegate::applicationDidEnterBackground()
{
    // -[HoMAppDelegate applicationWillResignActive:] 0x36b4: CDocument::SaveGameData (0x36cc). The first-run flag only
    // lives in memory and comes from 'no save file', so without this save a player who quit before clearing a level
    // saw the intro again on the next launch (audit 2026-11-30)
    Document::get().save();
    cancelActiveTouch();  // the interruption ends the touch in progress
    // with interval 0 a stopped director still loops without sleeping (Application-win32 sleeps only below the interval):
    // the background runs at a 1/30 gate (audit 2026-12-01: minimizing spun a core)
    {
        Director::getInstance()->setAnimationInterval(1.0f / 30.0f);
        Director::getInstance()->stopAnimation();
    }

#if USE_AUDIO_ENGINE
    AudioEngine::pauseAll();
#endif
}

// this function will be called when the app is active again
#if AX_TARGET_PLATFORM == AX_PLATFORM_ANDROID
// Axmol's Android surface change re-applies the old policy and the design size the policy changed, and its
// Application::applicationScreenSizeChanged is empty: without this the canvas offset (touches) and the policy kept the
// first surface's values (audit 2026-12-02)
void AppDelegate::applicationScreenSizeChanged(int, int)
{
    screen_fill::fit();
}
#endif

void AppDelegate::applicationWillEnterForeground()
{
    {
        Director::getInstance()->startAnimation();
        Director::getInstance()->setAnimationInterval(playInterval());
    }

#if USE_AUDIO_ENGINE
    AudioEngine::resumeAll();
#endif
}

// -[HoMAppDelegate applicationWillTerminate:] 0x3744: CDocument::SaveGameData (0x3754) before the director ends
void AppDelegate::applicationWillQuit()
{
    Document::get().save();
}

#if _AX_TESTS
int AppDelegate::run(int argc, char** argv) {
    AXLOGI("Running unit tests...\n");
    fflush(stdout);
    AXLOGI("Default resource path: {}\n", FileUtils::getInstance()->getDefaultResourceRootPath());
    AXLOGI("Writable path: {}\n", FileUtils::getInstance()->getWritablePath());
    {
        for (auto& path : FileUtils::getInstance()->getSearchPaths())
            AXLOGI("Search path: {}\n", path);
    }
    fflush(stdout);

    ax::Director::getInstance()->init();

    doctest::Context context;

    //context.addFilter("test-case-exclude", "*math*"); // exclude test cases with "math" in their name
    //context.setOption("abort-after", 5);              // stop test execution after 5 failed assertions

    //context.setOption("order-by", "name");            // sort the test cases by their name

    context.applyCommandLine(argc, argv);

    // overrides
    context.setOption("no-breaks", true);             // don't break in the debugger when assertions fail

    int res = context.run(); // run
    return res;
}
#endif
