cmake_minimum_required(VERSION 3.16)
# tools/bootstrap.py supplies the exact external component revisions.
set(ENV{IDF_COMPONENT_MANAGER} "0")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(paper_catch VERSION 0.8.2)
# The pinned M5GFX revision includes esp_psram.h in its board detector but does
# not declare that IDF 5 component. Keep this compatibility fix outside the dependency.
idf_component_get_property(m5gfx_lib M5GFX COMPONENT_LIB)
target_link_libraries(${m5gfx_lib} PUBLIC idf::esp_psram)
