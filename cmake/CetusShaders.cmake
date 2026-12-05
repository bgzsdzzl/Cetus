# HLSL -> DXIL / SPIR-V shader compilation for Cetus.

find_program(CETUS_DXC_EXECUTABLE dxc HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/Bin/x64")
if(NOT CETUS_DXC_EXECUTABLE)
  message(FATAL_ERROR "Cetus: DXC (dxc.exe) is required to compile HLSL shaders. Install the Vulkan SDK.")
endif()

set(CETUS_SHADER_OUTPUT "${CMAKE_BINARY_DIR}/generated/shaders")
file(TO_CMAKE_PATH "${CETUS_SHADER_OUTPUT}" CETUS_SHADER_OUTPUT_CMAKE)
file(TO_CMAKE_PATH "${CMAKE_SOURCE_DIR}" CETUS_SOURCE_DIR_CMAKE)
file(MAKE_DIRECTORY "${CETUS_SHADER_OUTPUT}")

function(cetus_compile_shaders target)
  set(stamps "")
  set(header "#pragma once\n#define CETUS_SOURCE_DIR L\"${CETUS_SOURCE_DIR_CMAKE}\"\n#define CETUS_SOURCE_DIR_A \"${CETUS_SOURCE_DIR_CMAKE}\"\n")

  foreach(name "triangle" "textured" "mesh3d" "post_gray" "post_invert" "post_sepia" "post_tonemap")
    set(src "${CMAKE_SOURCE_DIR}/shaders/${name}.hlsl")
    foreach(entry "vs:vs_main:dxil" "fs:fs_main:dxil" "vs:vs_main:spv" "fs:fs_main:spv")
      string(REPLACE ":" ";" parts "${entry}")
      list(GET parts 0 stage)
      list(GET parts 1 ep)
      list(GET parts 2 fmt)
      if(stage STREQUAL "fs")
        set(profile "ps_6_0")
      else()
        set(profile "vs_6_0")
      endif()
      if(fmt STREQUAL "dxil")
        set(ext "dxil")
        set(extra "")
      else()
        set(ext "spv")
        set(extra "-spirv" "-fspv-target-env=vulkan1.2" "-fspv-entrypoint-name=main" "-DCETUS_VULKAN_FLIP_Y")
      endif()
      set(output "${CETUS_SHADER_OUTPUT}/${name}_${stage}.${ext}")
      set(stamp "${CETUS_SHADER_OUTPUT}/.${name}_${stage}.${ext}.stamp")
      add_custom_command(
        OUTPUT "${stamp}"
        COMMAND "${CETUS_DXC_EXECUTABLE}" -T "${profile}" -E "${ep}" ${extra} -Fo "${output}" "${src}"
        COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
        DEPENDS "${src}"
        COMMENT "Cetus: compiling ${name} ${stage} -> ${fmt}"
        VERBATIM
      )
      list(APPEND stamps "${stamp}")
      string(TOUPPER "${name}" name_upper)
      string(TOUPPER "${stage}" stage_upper)
      string(TOUPPER "${ext}" ext_upper)
      string(APPEND header "#define CETUS_${name_upper}_${stage_upper}_${ext_upper} L\"${CETUS_SHADER_OUTPUT_CMAKE}/${name}_${stage}.${ext}\"\n")
      string(APPEND header "#define CETUS_${name_upper}_${stage_upper}_${ext_upper}_A \"${CETUS_SHADER_OUTPUT_CMAKE}/${name}_${stage}.${ext}\"\n")
    endforeach()
  endforeach()

  # OpenGL companion shaders are plain GLSL and loaded by the optional GL backend.
  set(CETUS_OGL_SHADERS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/opengl)
  set(CETUS_OGL_OUTPUT "${CETUS_SHADER_OUTPUT}/opengl")
  file(MAKE_DIRECTORY "${CETUS_OGL_OUTPUT}")
  file(COPY "${CETUS_OGL_SHADERS}/" DESTINATION "${CETUS_OGL_OUTPUT}")
  set(oglHeader "#pragma once\n#ifndef CETUS_OGL_SHADER_DIR_A\n#define CETUS_OGL_SHADER_DIR_A \"share/cetus/shaders/opengl\"\n#endif\n")
  foreach(name "triangle" "textured" "mesh3d" "post_gray" "post_invert" "post_sepia" "post_tonemap")
    string(TOUPPER "${name}" name_upper)
    foreach(stage "vert" "frag")
      string(TOUPPER "${stage}" stage_upper)
      string(APPEND oglHeader "#define CETUS_OGL_${name_upper}_${stage_upper}_A \"${CETUS_SHADER_OUTPUT_CMAKE}/opengl/${name}.${stage}\"\n")
    endforeach()
  endforeach()
  file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/generated/cetus/opengl_shader_paths.h" CONTENT "${oglHeader}")
  set(oglInstallHeader "#pragma once\n#ifndef CETUS_OGL_SHADER_DIR_A\n#define CETUS_OGL_SHADER_DIR_A \"share/cetus/shaders/opengl\"\n#endif\n")
  foreach(name "triangle" "textured" "mesh3d" "post_gray" "post_invert" "post_sepia" "post_tonemap")
    string(TOUPPER "${name}" name_upper)
    foreach(stage "vert" "frag")
      string(TOUPPER "${stage}" stage_upper)
      string(APPEND oglInstallHeader "#define CETUS_OGL_${name_upper}_${stage_upper}_A CETUS_OGL_SHADER_DIR_A \"/${name}.${stage}\"\n")
    endforeach()
  endforeach()
  file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/generated/install/cetus/opengl_shader_paths.h" CONTENT "${oglInstallHeader}")

  add_custom_target(cetus_shader_target DEPENDS ${stamps})
  add_dependencies(${target} cetus_shader_target)

  # Build-tree header: paths point at the generated shaders in this build.
  file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/generated/cetus/shader_paths.h" CONTENT "${header}")

  # Installed header: the shader directory is injected by cetusConfig.cmake,
  # so `cmake --install --prefix <dir>` works regardless of the configure-time prefix.
  set(installHeader "#pragma once\n#ifndef CETUS_SHADER_DIR_A\n#define CETUS_SHADER_DIR_A \"share/cetus/shaders\"\n#endif\n")
  foreach(name "triangle" "textured" "mesh3d" "post_gray" "post_invert" "post_sepia" "post_tonemap")
    string(TOUPPER "${name}" name_upper)
    foreach(stage "vs" "fs")
      string(TOUPPER "${stage}" stage_upper)
      foreach(ext "dxil" "spv")
        string(TOUPPER "${ext}" ext_upper)
        string(APPEND installHeader "#define CETUS_${name_upper}_${stage_upper}_${ext_upper}_A CETUS_SHADER_DIR_A \"/${name}_${stage}.${ext}\"\n")
      endforeach()
    endforeach()
  endforeach()
  file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/generated/install/cetus/shader_paths.h" CONTENT "${installHeader}")
  install(FILES
            "${CMAKE_BINARY_DIR}/generated/install/cetus/shader_paths.h"
            "${CMAKE_BINARY_DIR}/generated/install/cetus/opengl_shader_paths.h"
          DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/cetus")
  install(DIRECTORY "${CETUS_SHADER_OUTPUT}/" DESTINATION "share/cetus/shaders"
          FILES_MATCHING PATTERN "*.spv" PATTERN "*.dxil")
endfunction()
