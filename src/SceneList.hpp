#pragma once

#include <Scenes.hpp>
#if ALPHA_PS1
#include <Alpha/Engine/GameList.hpp>
#include <string_view>
#else
#include <vector>
#endif

namespace Gameplay {
template <unsigned N> struct ComponentName {
    char value[N]{};
    consteval ComponentName(const char (&name)[N]) {
        for (unsigned i = 0; i < N; ++i)
            value[i] = name[i];
    }
};

#if ALPHA_PS1
consteval unsigned sceneCapacity(std::string_view component) {
    unsigned capacity = 1;
    for (const auto& level : Layout::levels) {
        unsigned count = 0;
        for (unsigned i = 0; i < level.count; ++i) {
            const auto& obj = level.objects[i];
            for (unsigned j = 0; j < obj.componentCount; ++j)
                if (obj.components[j].type == component) ++count;
        }
        if (count > capacity) capacity = count;
    }
    return capacity;
}
template <class T, ComponentName Name>
using SceneList = Alpha::Engine::GameList<T, sceneCapacity(Name.value)>;
#else
template <class T, ComponentName Name> using SceneList = std::vector<T>;
#endif
}
