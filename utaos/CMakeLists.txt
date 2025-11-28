set(COMMON_SRC_FILES 
  "${CMAKE_SOURCE_DIR}/aos/src/render_aos_core.cpp"
  "${CMAKE_SOURCE_DIR}/common/include/render_core.hpp"

)

set(CURRENT_DIR_SRC_FILES 
  "${CMAKE_CURRENT_SOURCE_DIR}/test_aos.cpp"
)

add_unit_test_target(
  TARGET_NAME utest-aos
  SOURCE_FILES ${COMMON_SRC_FILES} ${CURRENT_DIR_SRC_FILES}
  LIBRARY_FILTER aos
  COVERAGE_DIR coverage-aos
  LIBRARY_TO_LINK common
  INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/aos/include
)
