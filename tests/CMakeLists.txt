# Module unit tests (not copied into projects). Built alone against the engine core (mealkit_core):
#   cmake -S tests -B build/tests -G Ninja -DMEALKIT_ROOT=<engine folder> -DMEALKIT_HEADLESS_ONLY=ON
#   cmake --build build/tests && build/tests/bin/health_tests
# Module code is included as in a project, #include "health/..." (forwarding headers in the build folder).
cmake_minimum_required(VERSION 3.25)
project(health_tests LANGUAGES CXX)
file(TO_CMAKE_PATH "${MEALKIT_ROOT}" MEALKIT_ROOT)
include(${MEALKIT_ROOT}/cmake/MealKit.cmake)

# This module plus the sim module it includes (sibling checkout by default; -DMODULE_DIRS="a;b" to add more)
get_filename_component(module_dir "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
file(GLOB_RECURSE module_headers CONFIGURE_DEPENDS "${module_dir}/sim/*.h" "${module_dir}/view/*.h")
foreach(h IN LISTS module_headers)
    file(RELATIVE_PATH rel "${module_dir}" "${h}")
    file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/inc/health/${rel}" CONTENT "#include \"${h}\"\n" @ONLY)
endforeach()

add_executable(health_tests Tests.cpp "${module_dir}/sim/HealthSystem.cpp")
target_link_libraries(health_tests PRIVATE mealkit_core)
target_include_directories(health_tests PRIVATE "${CMAKE_BINARY_DIR}/inc")
