cmake_minimum_required(VERSION 3.25)
set(CETUS_VERSION "3.0.0" CACHE STRING "Cetus release version")
project(Cetus VERSION ${CETUS_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
  add_compile_options(/W3 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
endif()

set(CETUS_HAS_VULKAN 0)
set(CETUS_HAS_D3D12 0)
set(CETUS_HAS_METAL 0)
set(CETUS_HAS_OPENGL 0)

option(CETUS_BUILD_SHARED "Build Cetus as a shared library" ON)
option(CETUS_BUILD_VULKAN "Enable Vulkan RHI backend" ON)
option(CETUS_BUILD_D3D12 "Enable D3D12 RHI backend" ON)
option(CETUS_BUILD_METAL "Enable Metal RHI backend" OFF)
option(CETUS_BUILD_OPENGL "Enable OpenGL RHI backend (supplementary)" ON)
option(CETUS_BUILD_EXAMPLES "Build examples" ON)
option(CETUS_BUILD_BINDINGS "Build Rust/C# bindings" ON)
option(CETUS_BUILD_TESTS "Build tests" ON)
option(CETUS_WERROR "Treat warnings as errors on the cetus target" OFF)

include(GNUInstallDirs)
include(cmake/CetusShaders.cmake)

set(CETUS_PUBLIC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(CETUS_SOURCES
  src/core/error.cpp
  src/core/log.cpp
  src/core/object.cpp
  src/core/application.cpp
  src/core/model.cpp
  src/core/meta.cpp
  src/core/style.cpp
  src/core/render3d.cpp
  src/core/framegraph.cpp
  src/core/pipelinecache.cpp
  src/core/animation.cpp
  src/core/shapes.cpp
  src/core/particles.cpp
  src/core/canvas.cpp
  src/core/json.cpp
  src/core/theme.cpp
  src/core/undo.cpp
  src/core/markdown.cpp
  src/core/color.cpp
  src/core/richtext.cpp
  src/core/image.cpp
  src/core/regex.cpp
  src/core/csv.cpp
  src/core/semver.cpp
  src/core/spring.cpp
  src/core/keybind.cpp
  src/core/path.cpp
  src/core/random.cpp
  src/core/glob.cpp
  src/core/clock.cpp
  src/core/stringutil.cpp
  src/api/api.cpp
  src/rhi/rhi_factory.cpp
  src/ui/ui.cpp
  src/ui/font.cpp
)
set(CETUS_PRIVATE_INCLUDES
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/volk
  ${CMAKE_BINARY_DIR}/generated
)
set(CETUS_PRIVATE_LIBS)

# ---- platform window ----
if(WIN32)
  list(APPEND CETUS_SOURCES src/platform/window_win32.cpp)
  list(APPEND CETUS_PRIVATE_LIBS user32 gdi32 shell32)
elseif(APPLE)
  enable_language(OBJCXX)
  list(APPEND CETUS_SOURCES src/platform/window_cocoa.mm)
  find_library(COCOA_FRAMEWORK Cocoa REQUIRED)
  list(APPEND CETUS_PRIVATE_LIBS ${COCOA_FRAMEWORK})
else()
  find_package(X11 REQUIRED)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(WAYLAND REQUIRED wayland-client)
  list(APPEND CETUS_SOURCES
    src/platform/window_x11.cpp
    src/platform/window_wayland.cpp
    src/platform/window_linux.cpp
    third_party/xdg-shell-protocol.c
    third_party/xdg-decoration-unstable-v1-protocol.c
  )
  list(APPEND CETUS_PRIVATE_INCLUDES ${X11_INCLUDE_DIR} ${WAYLAND_INCLUDE_DIRS})
  list(APPEND CETUS_PRIVATE_LIBS ${X11_LIBRARIES} ${WAYLAND_LIBRARIES})
endif()

# ---- RHI backends ----
if(CETUS_BUILD_VULKAN)
  find_package(Vulkan QUIET)
  if(Vulkan_FOUND)
    list(APPEND CETUS_SOURCES src/rhi/vulkan/vulkan_loader.cpp src/rhi/vulkan/vulkan_rhi.cpp)
    list(APPEND CETUS_PRIVATE_INCLUDES ${Vulkan_INCLUDE_DIRS})
    set(CETUS_HAS_VULKAN 1)
  else()
    message(STATUS "Cetus: Vulkan SDK not found, Vulkan backend disabled")
  endif()
endif()

if(CETUS_BUILD_D3D12 AND WIN32)
  list(APPEND CETUS_SOURCES src/rhi/d3d12/d3d12_rhi.cpp)
  list(APPEND CETUS_PRIVATE_LIBS d3d12 dxgi d3dcompiler)
  set(CETUS_HAS_D3D12 1)
endif()

if(CETUS_BUILD_METAL AND APPLE)
  enable_language(OBJCXX)
  list(APPEND CETUS_SOURCES
    src/rhi/metal/metal_rhi.mm
    third_party/spirv-cross/spirv_cross.cpp
    third_party/spirv-cross/spirv_msl.cpp
  )
  list(APPEND CETUS_PRIVATE_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/third_party/spirv-cross)
  find_library(METAL_FRAMEWORK Metal REQUIRED)
  find_library(QUARTZ_FRAMEWORK QuartzCore REQUIRED)
  list(APPEND CETUS_PRIVATE_LIBS ${METAL_FRAMEWORK} ${QUARTZ_FRAMEWORK})
  set(CETUS_HAS_METAL 1)
endif()

# ---- OpenGL (supplementary; never displaces Vulkan/D3D12/Metal) ----
if(CETUS_BUILD_OPENGL AND NOT APPLE)
  if(WIN32)
    # opengl32 is a system library shipped with every Windows SDK; link it directly.
    list(APPEND CETUS_SOURCES
      src/rhi/opengl/gl_loader.cpp
      src/rhi/opengl/gl_context.cpp
      src/rhi/opengl/gl_rhi.cpp)
    list(APPEND CETUS_PRIVATE_LIBS opengl32)
    set(CETUS_HAS_OPENGL 1)
  else()
    find_library(CETUS_EGL_LIBRARY EGL)
    find_path(CETUS_EGL_INCLUDE_DIR EGL/egl.h)
    find_library(CETUS_GLX_LIBRARY GL)
    find_path(CETUS_GLX_INCLUDE_DIR GL/glx.h)
    if(CETUS_EGL_LIBRARY AND CETUS_EGL_INCLUDE_DIR AND CETUS_GLX_LIBRARY AND CETUS_GLX_INCLUDE_DIR)
      list(APPEND CETUS_SOURCES
        src/rhi/opengl/gl_loader.cpp
        src/rhi/opengl/gl_context.cpp
        src/rhi/opengl/gl_rhi.cpp)
      list(APPEND CETUS_PRIVATE_INCLUDES ${CETUS_EGL_INCLUDE_DIR} ${CETUS_GLX_INCLUDE_DIR})
      list(APPEND CETUS_PRIVATE_LIBS ${CETUS_EGL_LIBRARY} ${CETUS_GLX_LIBRARY})
      set(CETUS_HAS_OPENGL 1)
    endif()
  endif()
  if(NOT CETUS_HAS_OPENGL)
    message(STATUS "Cetus: OpenGL backend disabled (EGL/opengl32 not found)")
  endif()
endif()

if(NOT CETUS_HAS_VULKAN AND NOT CETUS_HAS_D3D12 AND NOT CETUS_HAS_METAL AND NOT CETUS_HAS_OPENGL)
  message(FATAL_ERROR "Cetus: at least one RHI backend must be available")
endif()

if(CETUS_BUILD_SHARED)
  add_library(cetus SHARED ${CETUS_SOURCES})
else()
  add_library(cetus STATIC ${CETUS_SOURCES})
endif()
add_library(cetus::cetus ALIAS cetus)

target_include_directories(cetus
  PUBLIC
    $<BUILD_INTERFACE:${CETUS_PUBLIC_DIR}>
    $<INSTALL_INTERFACE:include>
  PRIVATE
    ${CETUS_PRIVATE_INCLUDES}
)
target_link_libraries(cetus PRIVATE ${CETUS_PRIVATE_LIBS})
if(CETUS_BUILD_SHARED)
  target_compile_definitions(cetus PRIVATE CETUS_BUILD_SHARED)
else()
  target_compile_definitions(cetus PUBLIC CETUS_STATIC)
endif()
target_compile_definitions(cetus PRIVATE
  CETUS_HAS_VULKAN=$<BOOL:${CETUS_HAS_VULKAN}>
  CETUS_HAS_D3D12=$<BOOL:${CETUS_HAS_D3D12}>
  CETUS_HAS_METAL=$<BOOL:${CETUS_HAS_METAL}>
  CETUS_HAS_OPENGL=$<BOOL:${CETUS_HAS_OPENGL}>
  CETUS_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
  CETUS_VERSION_MINOR=${PROJECT_VERSION_MINOR}
  CETUS_VERSION_PATCH=${PROJECT_VERSION_PATCH}
  CETUS_VERSION_STRING="${PROJECT_VERSION}"
)
if(WIN32)
  target_compile_definitions(cetus PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# ---- warning hygiene (own target only; bundled third-party stays untouched) ----
if(CETUS_WERROR)
  if(MSVC)
    target_compile_options(cetus PRIVATE /WX)
  else()
    target_compile_options(cetus PRIVATE -Werror)
  endif()
endif()

# ---- FreeType (bundled, for multi-format font loading) ----
set(FT_DISABLE_ZLIB TRUE CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 TRUE CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG TRUE CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ TRUE CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI TRUE CACHE BOOL "" FORCE)
set(CETUS_SAVED_BUILD_SHARED "${BUILD_SHARED_LIBS}")
set(BUILD_SHARED_LIBS OFF)
add_subdirectory(third_party/freetype)
set(BUILD_SHARED_LIBS "${CETUS_SAVED_BUILD_SHARED}")
target_link_libraries(cetus PRIVATE freetype)
target_include_directories(cetus PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/freetype/include)

# ---- shaders ----
cetus_compile_shaders(cetus)

# ---- examples ----
if(CETUS_BUILD_EXAMPLES)
  add_executable(cetus_example_cpp examples/cpp/main.cpp)
  target_link_libraries(cetus_example_cpp PRIVATE cetus::cetus)
  target_include_directories(cetus_example_cpp PRIVATE ${CMAKE_BINARY_DIR}/generated)
  add_dependencies(cetus_example_cpp cetus_shader_target)

  add_executable(cetus_example_c examples/c/main.c)
  target_link_libraries(cetus_example_c PRIVATE cetus::cetus)
  target_include_directories(cetus_example_c PRIVATE ${CMAKE_BINARY_DIR}/generated)
  add_dependencies(cetus_example_c cetus_shader_target)

  add_executable(cetus_example_ui examples/cpp/ui.cpp)
  target_link_libraries(cetus_example_ui PRIVATE cetus::cetus)
  target_include_directories(cetus_example_ui PRIVATE ${CMAKE_BINARY_DIR}/generated)
  add_dependencies(cetus_example_ui cetus_shader_target)

  add_executable(cetus_example_animation examples/cpp/animation_demo.cpp)
  target_link_libraries(cetus_example_animation PRIVATE cetus::cetus)
  target_include_directories(cetus_example_animation PRIVATE ${CMAKE_BINARY_DIR}/generated)
  add_dependencies(cetus_example_animation cetus_shader_target)
endif()

# ---- tests ----
if(CETUS_BUILD_TESTS)
  enable_testing()
  add_executable(cetus_test_api tests/test_api.cpp)
  target_link_libraries(cetus_test_api PRIVATE cetus::cetus)
  add_test(NAME cetus_api COMMAND cetus_test_api)

  add_executable(cetus_test_ui tests/test_ui.cpp)
  target_link_libraries(cetus_test_ui PRIVATE cetus::cetus)
  add_test(NAME cetus_ui COMMAND cetus_test_ui)

  add_executable(cetus_test_object tests/test_object.cpp)
  target_link_libraries(cetus_test_object PRIVATE cetus::cetus)
  add_test(NAME cetus_object COMMAND cetus_test_object)

  add_executable(cetus_test_app tests/test_app.cpp)
  target_link_libraries(cetus_test_app PRIVATE cetus::cetus)
  add_test(NAME cetus_app COMMAND cetus_test_app)

  add_executable(cetus_test_animation tests/test_animation.cpp)
  target_link_libraries(cetus_test_animation PRIVATE cetus::cetus)
  add_test(NAME cetus_animation COMMAND cetus_test_animation)

  add_executable(cetus_test_ui_features tests/test_ui_features.cpp)
  target_link_libraries(cetus_test_ui_features PRIVATE cetus::cetus)
  target_include_directories(cetus_test_ui_features PRIVATE ${CMAKE_BINARY_DIR}/generated)
  add_dependencies(cetus_test_ui_features cetus_shader_target)
  add_test(NAME cetus_ui_features COMMAND cetus_test_ui_features)

  add_executable(cetus_test_particles tests/test_particles.cpp)
  target_link_libraries(cetus_test_particles PRIVATE cetus::cetus)
  add_test(NAME cetus_particles COMMAND cetus_test_particles)

  add_executable(cetus_test_canvas tests/test_canvas.cpp)
  target_link_libraries(cetus_test_canvas PRIVATE cetus::cetus)
  add_test(NAME cetus_canvas COMMAND cetus_test_canvas)

  add_executable(cetus_test_json tests/test_json.cpp)
  target_link_libraries(cetus_test_json PRIVATE cetus::cetus)
  add_test(NAME cetus_json COMMAND cetus_test_json)

  add_executable(cetus_test_shapes tests/test_shapes.cpp)
  target_link_libraries(cetus_test_shapes PRIVATE cetus::cetus)
  target_include_directories(cetus_test_shapes PRIVATE ${CMAKE_BINARY_DIR}/generated)
  add_dependencies(cetus_test_shapes cetus_shader_target)
  add_test(NAME cetus_shapes COMMAND cetus_test_shapes)

  add_executable(cetus_test_model tests/test_model.cpp)
  target_link_libraries(cetus_test_model PRIVATE cetus::cetus)
  add_test(NAME cetus_model COMMAND cetus_test_model)

  add_executable(cetus_test_meta tests/test_meta.cpp)
  target_link_libraries(cetus_test_meta PRIVATE cetus::cetus)
  add_test(NAME cetus_meta COMMAND cetus_test_meta)

  add_executable(cetus_test_style tests/test_style.cpp)
  target_link_libraries(cetus_test_style PRIVATE cetus::cetus)
  add_test(NAME cetus_style COMMAND cetus_test_style)

  add_executable(cetus_test_font tests/test_font.cpp)
  target_link_libraries(cetus_test_font PRIVATE cetus::cetus)
  add_test(NAME cetus_font COMMAND cetus_test_font)

  add_executable(cetus_test_window tests/test_window.cpp)
  target_link_libraries(cetus_test_window PRIVATE cetus::cetus)
  add_test(NAME cetus_window COMMAND cetus_test_window)

  add_executable(cetus_test_splitter tests/test_splitter.cpp)
  target_link_libraries(cetus_test_splitter PRIVATE cetus::cetus)
  add_test(NAME cetus_splitter COMMAND cetus_test_splitter)

  add_executable(cetus_test_opengl tests/test_opengl.cpp)
  target_link_libraries(cetus_test_opengl PRIVATE cetus::cetus)
  target_include_directories(cetus_test_opengl PRIVATE ${CMAKE_BINARY_DIR}/generated)
  add_test(NAME cetus_opengl COMMAND cetus_test_opengl)

  add_executable(cetus_test_render3d tests/test_render3d.cpp)
  target_link_libraries(cetus_test_render3d PRIVATE cetus::cetus)
  target_include_directories(cetus_test_render3d PRIVATE ${CMAKE_BINARY_DIR}/generated)
  add_dependencies(cetus_test_render3d cetus_shader_target)
  add_test(NAME cetus_render3d COMMAND cetus_test_render3d)

  add_executable(cetus_test_render_target tests/test_render_target.cpp)
  target_link_libraries(cetus_test_render_target PRIVATE cetus::cetus)
  target_include_directories(cetus_test_render_target PRIVATE ${CMAKE_BINARY_DIR}/generated)
  add_dependencies(cetus_test_render_target cetus_shader_target)
  add_test(NAME cetus_render_target COMMAND cetus_test_render_target)
endif()

# ---- install ----
install(TARGETS cetus EXPORT cetusTargets
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY include/cetus DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT cetusTargets NAMESPACE cetus:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cetus)

include(CMakePackageConfigHelpers)
configure_package_config_file(cmake/cetusConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/cetusConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cetus
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/cetusConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/cetusConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/cetusConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cetus
)

configure_file(cmake/Cetus.pc.in ${CMAKE_CURRENT_BINARY_DIR}/Cetus.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/Cetus.pc
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)
install(FILES LICENSE COPYING.LESSER NOTICE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/cetus)
install(FILES third_party/freetype/LICENSE.TXT third_party/freetype/FTL.TXT third_party/freetype/GPLv2.TXT
        DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/cetus/freetype)
install(FILES assets/cetus-logo-light.svg assets/cetus-logo-dark.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/cetus)

message(STATUS "Cetus ${PROJECT_VERSION} | Vulkan=${CETUS_HAS_VULKAN} D3D12=${CETUS_HAS_D3D12} Metal=${CETUS_HAS_METAL} OpenGL=${CETUS_HAS_OPENGL}")
