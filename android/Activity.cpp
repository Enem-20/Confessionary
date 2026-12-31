#include "GameSession.hpp"
#if CONFESSIONARY_FULL
#include "AudioOutput.hpp"
#endif
#include <android/asset_manager.h>
#include <android/input.h>
#include <android/log.h>
#include <android/looper.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include <new>

namespace {
// Events and the frame timer share the activity looper. No rendering thread
// can retain a surface or input queue after its destruction callback.
struct Activity {
    ANativeActivity* app;
    ALooper* loop{ALooper_forThread()};
    int timer{timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC)};
    AAsset* asset{};
    ANativeWindow* window{};
    AInputQueue* input{};
    int windowW{}, windowH{}, width{}, height{}, top{};
    static constexpr int gameHeight = 480;
    bool resumed{}, focused{true}, closing{};

    ~Activity() {
        if (input) AInputQueue_detachLooper(input);
        if (timer >= 0) {
            if (loop) ALooper_removeFd(loop, timer);
            close(timer);
        }
        Mobile::stop();
        if (asset) AAsset_close(asset);
    }

    void finish(const char* message) {
        if (closing) return;
        closing = true;
        __android_log_print(ANDROID_LOG_ERROR, "Confessionary", "%s", message);
        ANativeActivity_finish(app);
    }
    bool running() const { return window && resumed && focused && !closing; }
    void schedule() {
#if CONFESSIONARY_FULL
        Alpha::Engine::Android::audioPaused(!running());
#endif
        itimerspec rate{};
        if (running()) {
            rate.it_interval.tv_nsec = 1'000'000'000 / 60;
            rate.it_value = rate.it_interval;
        } else Mobile::controls().cancel();
        if (timerfd_settime(timer, 0, &rate, nullptr)) finish("Frame timer failed");
    }
    void attach(ANativeWindow* surface) {
        const int w = ANativeWindow_getWidth(surface), h = ANativeWindow_getHeight(surface);
        if (w <= 0 || h <= 0) {
            window = nullptr;
            schedule();
            return;
        }
        if (window == surface && w == width && h == height) return;
        windowW = w;
        windowH = h;
        width = std::clamp(int(double(w) * gameHeight / h + .5), 800, 2048);
        height = std::clamp(int(double(h) * width / w + .5), gameHeight, 4096);
        top = (height - gameHeight) / 2;
        if (ANativeWindow_setBuffersGeometry(surface, width, height, WINDOW_FORMAT_RGBA_8888))
            return finish("Unable to configure display");
        window = surface;
        Mobile::controls().resize(width, gameHeight);
        schedule();
    }
    void draw(float dt) {
        ANativeWindow_Buffer buffer{};
        if (!window || closing || ANativeWindow_lock(window, &buffer, nullptr)) return;
        Mobile::Status result{};
        if (buffer.format == WINDOW_FORMAT_RGBA_8888 && buffer.width == width && buffer.height == height) {
            auto* bitmap = static_cast<std::uint32_t*>(buffer.bits);
            for (int y = 0; y < top; ++y) std::fill_n(bitmap + y * buffer.stride, width, 0xff120e10u);
            for (int y = top + gameHeight; y < height; ++y)
                std::fill_n(bitmap + y * buffer.stride, width, 0xff120e10u);
            result = Mobile::frame(bitmap + top * buffer.stride, width, gameHeight, buffer.stride, dt);
        }
        ANativeWindow_unlockAndPost(window);
        if (!result) finish(result.error().c_str());
    }
    static int tick(int fd, int, void* context) {
        auto& self = *static_cast<Activity*>(context);
        std::uint64_t ticks{};
        if (read(fd, &ticks, sizeof ticks) == sizeof ticks && self.running())
            self.draw(float(std::min<std::uint64_t>(ticks, 4)) / 60.f);
        return !self.closing;
    }
    void motion(AInputEvent* event) {
        auto& controls = Mobile::controls();
        const int action = AMotionEvent_getAction(event);
        const int kind = action & AMOTION_EVENT_ACTION_MASK;
        if (!running() || kind == AMOTION_EVENT_ACTION_CANCEL) return controls.cancel();
        const auto count = AMotionEvent_getPointerCount(event);
        const auto index = (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
        for (std::size_t i = 0; i < count; ++i) {
            if (kind != AMOTION_EVENT_ACTION_MOVE && i != unsigned(index)) continue;
            const int id = AMotionEvent_getPointerId(event, i);
            const float x = AMotionEvent_getX(event, i) * width / windowW;
            const float y = AMotionEvent_getY(event, i) * height / windowH - top;
            if (kind == AMOTION_EVENT_ACTION_MOVE) controls.move(id, x, y);
            if (kind == AMOTION_EVENT_ACTION_DOWN || kind == AMOTION_EVENT_ACTION_POINTER_DOWN)
                controls.down(id, x, y);
            if (kind == AMOTION_EVENT_ACTION_UP || kind == AMOTION_EVENT_ACTION_POINTER_UP)
                controls.up(id, x, y);
        }
    }
    static int events(int, int, void* context) {
        auto& self = *static_cast<Activity*>(context);
        AInputEvent* event{};
        while (self.input && AInputQueue_getEvent(self.input, &event) >= 0) {
            if (AInputQueue_preDispatchEvent(self.input, event)) continue;
            const bool pointer = AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION &&
                (AInputEvent_getSource(event) & AINPUT_SOURCE_CLASS_POINTER);
            if (pointer) self.motion(event);
            AInputQueue_finishEvent(self.input, event, pointer);
        }
        return 1;
    }
};
Activity& state(ANativeActivity* app) { return *static_cast<Activity*>(app->instance); }
}

extern "C" __attribute__((visibility("default")))
void ANativeActivity_onCreate(ANativeActivity* app, void*, std::size_t) {
    auto* a = new (std::nothrow) Activity{app};
    if (!a) return ANativeActivity_finish(app);
    app->instance = a;
    auto& cb = *app->callbacks;
    cb.onDestroy = [](ANativeActivity* owner) { delete &state(owner); owner->instance = nullptr; };
    a->asset = AAssetManager_open(app->assetManager, ALPHA_GAME_PACK, AASSET_MODE_BUFFER);
    if (!a->asset) return a->finish("Missing game archive");
    if (auto status = Mobile::start(static_cast<const unsigned char*>(AAsset_getBuffer(a->asset)),
                                    AAsset_getLength(a->asset), app->internalDataPath); !status)
        return a->finish(status.error().c_str());
    if (!a->loop || a->timer < 0 || ALooper_addFd(a->loop, a->timer, ALOOPER_POLL_CALLBACK,
            ALOOPER_EVENT_INPUT, Activity::tick, a) < 0) return a->finish("Cannot register frame timer");
    cb.onResume = [](ANativeActivity* app) { state(app).resumed = true; state(app).schedule(); };
    cb.onPause = [](ANativeActivity* app) { state(app).resumed = false; state(app).schedule(); };
    cb.onWindowFocusChanged = [](ANativeActivity* app, int focused) {
        state(app).focused = focused;
        state(app).schedule();
    };
    cb.onNativeWindowCreated = [](ANativeActivity* app, ANativeWindow* win) { state(app).attach(win); };
    cb.onNativeWindowResized = cb.onNativeWindowCreated;
    cb.onNativeWindowRedrawNeeded = [](ANativeActivity* app, ANativeWindow*) { state(app).draw(0); };
    cb.onNativeWindowDestroyed = [](ANativeActivity* app, ANativeWindow*) {
        state(app).window = nullptr;
        state(app).schedule();
    };
    cb.onInputQueueCreated = [](ANativeActivity* app, AInputQueue* queue) {
        auto& a = state(app);
        a.input = queue;
        AInputQueue_attachLooper(queue, a.loop, ALOOPER_POLL_CALLBACK, Activity::events, &a);
    };
    cb.onInputQueueDestroyed = [](ANativeActivity* app, AInputQueue* queue) {
        AInputQueue_detachLooper(queue);
        state(app).input = nullptr;
        Mobile::controls().cancel();
    };
}
