#include "game/Game.h"

#include "Renderer2D.h"
#include "uniscope/d2/AssetPaths.h"
#include "uniscope/pal/Assets.h"
#include "uniscope/pal/Clock.h"
#include "uniscope/pal/Log.h"
#include "uniscope/pal/Paths.h"
#include "uniscope/pal/Platform.h"
#include "uniscope/pal/Window.h"

#if defined(__ANDROID__)
#include <android/log.h>
#include <android_native_app_glue.h>
#else
#define GLFW_INCLUDE_NONE
#include <glad/glad.h>
#endif

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <memory>
#include <string>

namespace {

constexpr const char* kAppName = "UniscopeExample";
constexpr const char* kOrganization = "Uniscope";
constexpr const char* kAssetPath = "data/example.txt";
constexpr const char* kBackgroundAssetPath = "data/background.jpg";

void reportFatal(const std::string& message) {
#if defined(__ANDROID__)
    __android_log_print(ANDROID_LOG_ERROR, kAppName, "%s", message.c_str());
#else
    std::fprintf(stderr, "%s: %s\n", kAppName, message.c_str());
#endif
}

void logMessage(uniscope::pal::IPlatform* platform,
                uniscope::pal::LogLevel level,
                const char* category,
                const std::string& message) {
    if (platform != nullptr) {
        platform->log().write(level, category, message.c_str());
    } else {
        reportFatal(message);
    }
}

const char* lifecycleName(uniscope::pal::LifecycleState state) {
    switch (state) {
    case uniscope::pal::LifecycleState::Active:
        return "active";
    case uniscope::pal::LifecycleState::Paused:
        return "paused";
    case uniscope::pal::LifecycleState::SurfaceLost:
        return "surface-lost";
    case uniscope::pal::LifecycleState::Terminated:
        return "terminated";
    }
    return "unknown";
}

int runExample(void* nativeApp, int maxFrames) {
    using namespace uniscope::pal;

    PlatformInit init;
    init.nativeApp = nativeApp;
    init.appName = kAppName;
    init.organization = kOrganization;
    init.dataPackage = "data";
    init.assetNamespace = kAppName;

    std::string error;
    std::unique_ptr<IPlatform> platform = createPlatform(init, &error);
    if (platform == nullptr) {
        reportFatal(error.empty() ? "failed to create the platform" : error);
        return EXIT_FAILURE;
    }

    logMessage(platform.get(), LogLevel::Info, "example", "platform ready");

    WindowDesc windowDesc;
    windowDesc.width = 1280;
    windowDesc.height = 720;
    windowDesc.title = "Uniscope Example";
    windowDesc.resizable = true;
    windowDesc.visible = true;

    std::unique_ptr<IWindow> window = platform->createWindow(windowDesc, &error);
    if (window == nullptr || !window->valid()) {
        reportFatal(error.empty() ? "failed to create the window" : error);
        return EXIT_FAILURE;
    }

    logMessage(platform.get(), LogLevel::Info, "example", "window ready");

    // The example asset is read through the platform asset source: from the
    // filesystem beside the executable on Windows, and from APK assets on
    // Android. Failing here means the package is incomplete, so stop instead
    // of silently running with missing data.
    std::string assetRoot;
#if !defined(__ANDROID__)
    if (std::unique_ptr<IPathProvider> paths = platform->createPathProvider()) {
        assetRoot = paths->paths().executableDir;
    }
#endif
    AssetSourceDesc assetDesc;
    assetDesc.rootPath = assetRoot;

    std::unique_ptr<IAssetSource> assets =
        platform->createAssetSource(assetDesc, &error);
    if (assets == nullptr) {
        reportFatal(error.empty() ? "failed to create the asset source" : error);
        return EXIT_FAILURE;
    }

    std::string loadedText;
    if (!assets->exists(kAssetPath)
        || !assets->readText(kAssetPath, &loadedText)) {
        reportFatal(std::string("failed to load asset: ") + kAssetPath);
        return EXIT_FAILURE;
    }

    while (!loadedText.empty()
           && (loadedText.back() == '\n' || loadedText.back() == '\r')) {
        loadedText.pop_back();
    }
    logMessage(
        platform.get(),
        LogLevel::Info,
        "example",
        std::string("asset loaded: ") + loadedText);

    if (!assets->exists(kBackgroundAssetPath)) {
        reportFatal(std::string("failed to load asset: ") + kBackgroundAssetPath);
        return EXIT_FAILURE;
    }

    std::string backgroundPath;
#if defined(__ANDROID__)
    backgroundPath = kBackgroundAssetPath;
#else
    uniscope::d2::AssetPaths::setRoot(assetRoot);
    backgroundPath = assetRoot.empty()
        ? std::string(kBackgroundAssetPath)
        : assetRoot + "/" + kBackgroundAssetPath;
#endif

    logMessage(
        platform.get(),
        LogLevel::Info,
        "example",
        "running (click/tap Start, Enter/Space to confirm, Esc/Back to exit)");

    std::unique_ptr<uniscope::d2::Renderer2D> renderer;
    std::unique_ptr<uniscope::game::Game> game;
    double lastFrameTime = window->time();

    int frames = 0;
    while (!window->shouldClose()) {
        window->pollEvents();
        if (window->shouldClose()) {
            break;
        }

        LifecycleEvent event;
        while (window->pollLifecycleEvent(&event)) {
            logMessage(
                platform.get(),
                LogLevel::Info,
                "example",
                std::string("lifecycle: ") + lifecycleName(event.state)
                    + (event.isRecovery ? " (recovered)" : ""));
        }
        if (window->lifecycle() == LifecycleState::Terminated) {
            break;
        }

        // Paused or between surfaces (Android): do not touch GL. Wait for the
        // next event instead of spinning at full speed.
        if (window->shouldSuspendRendering()) {
            window->waitEventsTimeout(0.016);
            continue;
        }

        window->makeContextCurrent();

        if (renderer == nullptr) {
            renderer = std::make_unique<uniscope::d2::Renderer2D>();
            if (!renderer->hasDeviceResources()) {
                reportFatal("failed to initialize Renderer2D (shaders or GL context unavailable)");
                window->requestClose();
                break;
            }
            game = std::make_unique<uniscope::game::Game>();
            game->setLogCallback([&](const std::string& message) {
                logMessage(platform.get(), LogLevel::Info, "game", message);
            });
            std::string gameError;
            if (!game->initialize(*renderer, *assets, backgroundPath, &gameError)) {
                reportFatal(gameError.empty() ? "failed to initialize Game" : gameError);
                window->requestClose();
                break;
            }
            lastFrameTime = window->time();
            logMessage(platform.get(), LogLevel::Info, "example", "home menu ready");
        }

        window->beginInputFrame();

        bool closeRequested = false;
        for (const int pressed : window->keyPresses()) {
            if (pressed == key::Escape) {
                closeRequested = true;
            }
        }

        if (closeRequested) {
            window->clearFrameEdges();
            window->requestClose();
            break;
        }

        const double now = window->time();
        const float deltaSeconds = std::clamp(
            static_cast<float>(now - lastFrameTime), 0.0f, 0.05f);
        lastFrameTime = now;

        // Main menu "开始游戏" (or Enter/Space) dispatches GameAction::CreateWorld
        // inside Game::update and switches to rendering the ECS world.
        game->update(*window, *renderer, deltaSeconds);
        window->clearFrameEdges();

        const int width = window->framebufferWidth();
        const int height = window->framebufferHeight();
        if (width > 0 && height > 0) {
            glViewport(0, 0, width, height);
            renderer->beginFrame();
            game->render(
                *renderer,
                width,
                height,
                static_cast<float>(width) / static_cast<float>(height));
            renderer->endFrame();
        }
        window->swapBuffers();

        ++frames;
        if (maxFrames > 0 && frames >= maxFrames) {
            logMessage(
                platform.get(),
                LogLevel::Info,
                "example",
                "frame limit reached, requesting close");
            window->requestClose();
            break;
        }
    }

    logMessage(
        platform.get(),
        LogLevel::Info,
        "example",
        "exiting after " + std::to_string(frames) + " frame(s)");

    game.reset();
    if (renderer != nullptr) {
        if (!window->shouldSuspendRendering()) {
            window->makeContextCurrent();
            renderer->releaseDeviceResources();
        }
        renderer.reset();
    }
    window.reset();
    assets.reset();
    platform.reset();
    return EXIT_SUCCESS;
}

} // namespace

#if defined(__ANDROID__)

extern "C" void android_main(android_app* app) {
    if (app == nullptr) {
        return;
    }

    try {
        uniscope::pal::PlatformInit init;
        init.nativeApp = static_cast<void*>(app);
        const int result = runExample(static_cast<void*>(app), 0);
        if (result != EXIT_SUCCESS) {
            __android_log_print(
                ANDROID_LOG_ERROR, kAppName, "example exited with failure");
        }
    } catch (const std::exception& exception) {
        __android_log_print(
            ANDROID_LOG_ERROR, kAppName, "fatal: %s", exception.what());
    } catch (...) {
        __android_log_print(ANDROID_LOG_ERROR, kAppName, "fatal: unknown exception");
    }
}

#else

int main(int argc, char** argv) {
    int maxFrames = 0;
    for (int index = 1; index < argc; ++index) {
        const std::string arg = argv[index];
        if (arg == "--frames") {
            if (index + 1 >= argc) {
                reportFatal("--frames requires a positive frame count");
                return EXIT_FAILURE;
            }
            maxFrames = std::atoi(argv[++index]);
        } else if (arg.rfind("--frames=", 0) == 0) {
            maxFrames = std::atoi(arg.c_str() + 9);
        } else {
            reportFatal(std::string("unknown argument: ") + arg);
            return EXIT_FAILURE;
        }
    }
    if (maxFrames < 0) {
        reportFatal("--frames must be a positive number");
        return EXIT_FAILURE;
    }

    try {
        return runExample(nullptr, maxFrames);
    } catch (const std::exception& exception) {
        reportFatal(std::string("fatal: ") + exception.what());
        return EXIT_FAILURE;
    } catch (...) {
        reportFatal("fatal: unknown exception");
        return EXIT_FAILURE;
    }
}

#endif
