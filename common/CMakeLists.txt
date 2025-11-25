add_library(common STATIC)

target_sources(common
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/src/viewpoint.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/scene_descriptor_read.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/render_image.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/image_generation_read.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/material.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/color_contribution.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/cylinder.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/sphere.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ray_intersection.cpp
)
target_include_directories(common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(common PUBLIC Microsoft.GSL::GSL)
