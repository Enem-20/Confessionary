#pragma once
#include "Touch.hpp"
#include <Alpha/Contracts/Result.hpp>
namespace Mobile {
using Alpha::Engine::Status;
Touch& controls();
Status start(const unsigned char* data, unsigned size, const char* saves);
Status frame(std::uint32_t* pixels, int width, int height, int stride, float dt);
void stop();
#if CONFESSIONARY_FULL
unsigned scene();
unsigned sceneCount();
#endif
Alpha::Engine::Point2D player();
}
