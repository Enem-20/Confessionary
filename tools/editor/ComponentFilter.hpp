#pragma once

namespace Editor {
inline bool allowComponent(const auto& candidate, const auto& entries) {
    if (candidate.type == "RigidBody2D" || candidate.type == "Movement")
        for (const auto& entry : entries)
            if (entry.type == (candidate.type == "Movement" ? "RigidBody2D" : "Movement")) return false;
    return true;
}
}
