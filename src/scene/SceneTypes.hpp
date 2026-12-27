#pragma once

#include <Scenes.hpp>
#include <Alpha/Engine/Point2D.hpp>
#include <Alpha/Engine/SceneApplication.hpp>

namespace Gameplay {
struct Commands;
using Point = Alpha::Engine::Point2D;
using Runtime = Alpha::Engine::Runtime;
using Status = Alpha::Engine::Status;
using Object = Alpha::Engine::GameObject;
using Alpha::Engine::fail;
using FramePhase = Alpha::Engine::Game::Phase;
using Alpha::Engine::Game::between;

namespace Phases {
inline constexpr auto Bodies = between<FramePhase::Simulation, FramePhase::Physics>();
inline constexpr auto MotionInput = between<Bodies, FramePhase::Physics>();
inline constexpr auto Service = between<FramePhase::Physics, FramePhase::Animation>();
inline constexpr auto Vision = between<FramePhase::Camera, FramePhase::Rendering>();
inline constexpr auto Sprites = between<Vision, FramePhase::Rendering>();
inline constexpr auto Dialogue = between<Sprites, FramePhase::Rendering>();
}
}
