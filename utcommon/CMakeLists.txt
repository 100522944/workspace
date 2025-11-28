set(COMMON_SRC_FILES 
  "${CMAKE_SOURCE_DIR}/common/include/vector.hpp"
  "${CMAKE_SOURCE_DIR}/common/include/ray.hpp"
  "${CMAKE_SOURCE_DIR}/common/src/ray_intersection.cpp"
  "${CMAKE_SOURCE_DIR}/common/src/scene_descriptor_read.cpp"
  "${CMAKE_SOURCE_DIR}/common/src/sphere.cpp"     
  "${CMAKE_SOURCE_DIR}/common/src/cylinder.cpp"
  "${CMAKE_SOURCE_DIR}/common/src/material.cpp"
  "${CMAKE_SOURCE_DIR}/common/src/viewpoint.cpp"
  "${CMAKE_SOURCE_DIR}/common/src/image_generation_read.cpp"  
  "${CMAKE_SOURCE_DIR}/common/src/render_image.cpp"
  "${CMAKE_SOURCE_DIR}/common/src/color_contribution.cpp"
)

set(CURRENT_DIR_SRC_FILES 
  "${CMAKE_CURRENT_SOURCE_DIR}/test_vector.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/test_ray.cpp"            
  "${CMAKE_CURRENT_SOURCE_DIR}/test_material.cpp"   
  "${CMAKE_CURRENT_SOURCE_DIR}/test_cylinder.cpp" 
  "${CMAKE_CURRENT_SOURCE_DIR}/test_sphere.cpp"  
  "${CMAKE_CURRENT_SOURCE_DIR}/test_viewpoint.cpp"      
  "${CMAKE_CURRENT_SOURCE_DIR}/test_image_generation_read.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/test_scene_descriptor_read.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/test_render_image.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/test_ray_intersection.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/test_color_contribution.cpp"
)

add_unit_test_target(
  TARGET_NAME utest-common
  SOURCE_FILES ${COMMON_SRC_FILES} ${CURRENT_DIR_SRC_FILES}
  LIBRARY_FILTER common
  COVERAGE_DIR coverage-common
  LIBRARY_TO_LINK common
)
