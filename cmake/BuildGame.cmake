include("${CMAKE_CURRENT_LIST_DIR}/Story.cmake")
include("${AlphaEngine_DIR}/PanelLayout.cmake")
alpha_compile_panel(ConfessionLayout "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/Confession.ui.json"
                    "${CMAKE_CURRENT_BINARY_DIR}/scene-code/ConfessionLayout.inc")
include("${AlphaEngine_DIR}/project/starter/BuildGame.cmake")
