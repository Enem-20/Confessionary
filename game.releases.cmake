# SDK and tool locations belong to the developer's build/ReleaseLocal.cmake.
if(NOT LINUX_SDK)
    set(LINUX_SDK "${EDITOR_SDK}")
endif()
if(NOT WINDOWS_SDK)
    set(WINDOWS_SDK "${ENGINE}/build/sdk-windows-release/install")
endif()
set(label "${GAME}-luajit")
alpha_release_desktop(linux DIRECTORY luajit-linux-x86_64 ARCH x86_64 NAME "${label}"
    SDK "${LINUX_SDK}" TOOLCHAIN "${LINUX_TOOLCHAIN}" OPTIONS -DALPHA_CPU=X86_64 -DALPHA_LTO=OFF ${LINUX_OPTIONS})
alpha_release_desktop(windows DIRECTORY luajit-windows-x86_64 ARCH x86_64 NAME "${label}"
    SDK "${WINDOWS_SDK}" TOOLCHAIN "${WINDOWS_TOOLCHAIN}" OPTIONS -DALPHA_CPU=X86_64
    -DALPHA_MANAGED_TARGET=windows-x86_64 ${WINDOWS_OPTIONS} SMOKE_RUNNER ${WINDOWS_RUNNER})
set(android_label "${label}")
if(NOT ALPHA_ANDROID_LUAJIT)
    set(android_label "${GAME}-lua")
endif()
alpha_release_android(PREPARED luajit-linux-x86_64 DIRECTORY android-full NAME "${android_label}"
    OPTIONS ${ANDROID_OPTIONS})

if(NOT MEGADRIVE_SDK)
    set(MEGADRIVE_SDK "${ENGINE}/build/megadrive/install")
endif()
set(package "${MEGADRIVE_SDK}/lib/cmake/AlphaEngine")
if(NOT MEGADRIVE_GCC AND NOT DEFINED ENV{ALPHA_MEGADRIVE_GCC_ROOT}
   AND IS_DIRECTORY "${ENGINE}/build/tools/megadrive/gcc16/install/bin")
    set(MEGADRIVE_GCC "${ENGINE}/build/tools/megadrive/gcc16/install")
endif()
alpha_release_console(megadrive DIRECTORY megadrive OPTIONS
    "-DCMAKE_TOOLCHAIN_FILE=${package}/Toolchain.cmake" "-DAlphaEngine_DIR=${package}"
    "-DALPHA_MEGADRIVE_GCC_ROOT=${MEGADRIVE_GCC}" ${MEGADRIVE_OPTIONS})

# Also offer the PlayStation disc in the release picker. Existing unattended
# builds keep the previous set of packages until PS1 is explicitly selected.
if(NOT PS1_SDK)
    set(PS1_SDK "${ENGINE}/build/sdk-ps1-release/install")
endif()
alpha_release_console(ps1 OPTIONAL DIRECTORY ps1-release OPTIONS
    -C "${PS1_SDK}/lib/cmake/AlphaEngine/EditorTarget.cmake" -DALPHA_MANAGED_TARGET=ps1-mipsel ${PS1_OPTIONS})
