cmake_minimum_required(VERSION 3.21)
project(raytrace VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(RT_NATIVE "Optimize for this machine's CPU (-march=native)" OFF)
option(RT_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(RT_BUILD_TESTS "Build the unit tests" ON)

find_package(Threads REQUIRED)

# Warning flags (and sanitizers, when asked for) shared by every program.
add_library(rt_options INTERFACE)
if(MSVC)
  target_compile_options(rt_options INTERFACE /W4)
else()
  target_compile_options(rt_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow)
  if(RT_NATIVE)
    target_compile_options(rt_options INTERFACE -march=native)
  endif()
  if(RT_SANITIZE)
    target_compile_options(rt_options INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(rt_options INTERFACE -fsanitize=address,undefined)
  endif()
endif()

# Everything except main() lives in a library, so the tests can use it too.
# Folders follow the order a ray tracer is built up in; each depends only
# on the ones before it: math -> geometry -> accel -> scene -> image -> render.
add_library(rtcore
  src/math/Polynomial.cpp
  src/geometry/Box.cpp
  src/geometry/Capsule.cpp
  src/geometry/Cone.cpp
  src/geometry/Cylinder.cpp
  src/geometry/Disk.cpp
  src/geometry/Ellipsoid.cpp
  src/geometry/Plane.cpp
  src/geometry/Rectangle.cpp
  src/geometry/Sphere.cpp
  src/geometry/Torus.cpp
  src/geometry/Triangle.cpp
  src/accel/BVH.cpp
  src/scene/Scene.cpp
  src/scene/SceneParser.cpp
  src/image/Image.cpp
  src/image/Png.cpp
  src/render/Renderer.cpp
)
target_include_directories(rtcore PUBLIC src)
target_link_libraries(rtcore PUBLIC rt_options Threads::Threads)

add_executable(raytrace src/main.cpp)
target_link_libraries(raytrace PRIVATE rtcore)

# The step programs of the build-your-own tutorial (docs/build-your-own/).
# Each is a single file that builds on its own: steps/03_sphere.cpp becomes
# the program step03, which writes step03.png to the current folder.
file(GLOB RT_STEPS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/steps/*.cpp)
foreach(source ${RT_STEPS})
  get_filename_component(stem ${source} NAME_WE)
  string(SUBSTRING ${stem} 0 2 number)
  add_executable(step${number} ${source})
  target_link_libraries(step${number} PRIVATE rt_options)
endforeach()

if(RT_BUILD_TESTS)
  enable_testing()
  add_executable(raytrace_tests
    tests/main.cpp
    tests/test_bvh.cpp
    tests/test_image.cpp
    tests/test_math.cpp
    tests/test_parser.cpp
    tests/test_primitives.cpp
    tests/test_render.cpp
    tests/test_shapes.cpp
  )
  target_link_libraries(raytrace_tests PRIVATE rtcore)
  target_compile_definitions(raytrace_tests PRIVATE RT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  add_test(NAME unit_tests COMMAND raytrace_tests)

  # End-to-end: the command-line program renders every sample scene.
  file(GLOB RT_SAMPLE_SCENES CONFIGURE_DEPENDS
       ${CMAKE_CURRENT_SOURCE_DIR}/input/*/*.txt)
  foreach(scene ${RT_SAMPLE_SCENES})
    file(RELATIVE_PATH name ${CMAKE_CURRENT_SOURCE_DIR}/input ${scene})
    string(REGEX REPLACE "[/.]" "_" name ${name})
    add_test(NAME render_${name}
             COMMAND raytrace ${scene} -r 64x64 -q -o ${CMAKE_CURRENT_BINARY_DIR}/test_${name}.png)
  endforeach()

  # Every tutorial step runs and writes its picture to build/steps/.
  file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/steps)
  foreach(source ${RT_STEPS})
    get_filename_component(stem ${source} NAME_WE)
    string(SUBSTRING ${stem} 0 2 number)
    add_test(NAME step_${stem}
             COMMAND step${number} ${CMAKE_CURRENT_BINARY_DIR}/steps/step${number}.png)
  endforeach()
endif()

# cmake --build build --target renders
#   Renders every scene in input/ at full size to build/renders/*.png.
file(GLOB RT_ALL_SCENES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/input/*/*.txt)
set(RT_RENDER_COMMANDS "")
foreach(scene ${RT_ALL_SCENES})
  file(RELATIVE_PATH name ${CMAKE_CURRENT_SOURCE_DIR}/input ${scene})
  string(REGEX REPLACE "/" "_" name ${name})
  string(REGEX REPLACE "\\.txt$" ".png" name ${name})
  list(APPEND RT_RENDER_COMMANDS COMMAND raytrace ${scene} -o ${CMAKE_CURRENT_BINARY_DIR}/renders/${name})
endforeach()
add_custom_target(renders
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/renders
  ${RT_RENDER_COMMANDS}
  COMMENT "Rendering every scene in input/ to ${CMAKE_CURRENT_BINARY_DIR}/renders"
  VERBATIM)

# cmake --build build --target bench
#   Times a heavy sample scene on 1 thread and on all cores, then 2,500 spheres.
set(RT_BENCH_OUT ${CMAKE_CURRENT_BINARY_DIR}/bench.png)
add_custom_target(bench
  COMMAND raytrace ${CMAKE_CURRENT_SOURCE_DIR}/input/bench/cube_of_spheres.txt -j 1 -o ${RT_BENCH_OUT}
  COMMAND raytrace ${CMAKE_CURRENT_SOURCE_DIR}/input/bench/cube_of_spheres.txt -o ${RT_BENCH_OUT}
  COMMAND raytrace ${CMAKE_CURRENT_SOURCE_DIR}/input/bench/many_spheres.txt -r 640x360 -j 1 -o ${RT_BENCH_OUT}
  COMMENT "Benchmark: 1 thread vs. all cores, then 2,500 spheres"
  VERBATIM)
