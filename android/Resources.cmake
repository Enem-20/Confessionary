# Stage only materials and UI used by the fixed 2D release. The optional
# desktop scenes also reference large model files.
set(assets "${CMAKE_CURRENT_BINARY_DIR}/assets")
set(input "${CMAKE_CURRENT_BINARY_DIR}/textures")
file(MAKE_DIRECTORY "${assets}/licenses" "${input}/materials" "${input}/ui")
file(GLOB images CONFIGURE_DEPENDS RELATIVE "${GAME}/assets" "${GAME}/assets/materials/*.png"
    "${GAME}/assets/materials/*.mat" "${GAME}/assets/ui/*.png" "${GAME}/assets/ui/*.fnt")
foreach(image IN LISTS images)
    configure_file("${GAME}/assets/${image}" "${input}/${image}" COPYONLY)
endforeach()
configure_file("${GAME}/assets/ui/LiberationSans-OFL.txt" "${assets}/licenses/LiberationSans-OFL.txt" COPYONLY)
configure_file("${GAME}/LICENSE" "${assets}/licenses/Confessionary.txt" COPYONLY)
configure_file("${PREPARED}/licenses/AlphaEngine.txt" "${assets}/licenses/AlphaEngine.txt" COPYONLY)
find_program(ALPHA_ANDROID_PACK NAMES AlphaPack HINTS "${PREPARED}/host/pack" NO_CMAKE_FIND_ROOT_PATH REQUIRED)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated/Alpha/Engine")
execute_process(COMMAND "${ALPHA_ANDROID_PACK}" "${input}" "${assets}/Confessionary.pak"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/Alpha/Engine/GameMaterials.hpp" --ps1 --omit-sources
    COMMAND_ERROR_IS_FATAL ANY)
