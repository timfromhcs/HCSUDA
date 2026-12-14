cmake_minimum_required(VERSION 3.28)

project(HCSUDA
    VERSION 17.0.1
    DESCRIPTION "HCS Unified Compute Runtime"
    LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Windows.h must never define min/max macros; they break <algorithm> in C++.
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)

option(HCS_ENABLE_VULKAN "Build the Vulkan compute backend" ON)
option(HCS_BUILD_TESTS "Build the test suite" ON)
option(HCS_BUILD_TOOLS "Build command line tools" ON)
option(HCS_WARNINGS_AS_ERRORS "Treat project warnings as errors" OFF)
option(HCS_VALIDATION_LAYERS "Enable Vulkan validation layers in tests" OFF)
option(HCS_STATIC_ANALYSIS "Enable MSVC /analyze on project code" OFF)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# Vulkan SDK discovery (build-time only; never required at runtime beyond the
# loader and vendor ICD that the GPU driver installs).
# ---------------------------------------------------------------------------
if(HCS_ENABLE_VULKAN)
    find_path(VULKAN_INCLUDE_DIR vulkan/vulkan.h
        HINTS "$ENV{VULKAN_SDK}/Include" "$ENV{VULKAN_SDK}/include")
    find_program(GLSLC_EXECUTABLE glslc
        HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin")
    if(NOT VULKAN_INCLUDE_DIR OR NOT GLSLC_EXECUTABLE)
        message(WARNING
            "Vulkan headers or glslc not found. Configuring a CPU-only build. "
            "Install the Vulkan SDK to enable the Vulkan backend.")
        set(HCS_ENABLE_VULKAN OFF)
    endif()
endif()

# ---------------------------------------------------------------------------
# Shader compilation and embedding
# ---------------------------------------------------------------------------
set(HCS_SHADER_GENERATED)
if(HCS_ENABLE_VULKAN)
    set(HCS_SPV_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    file(MAKE_DIRECTORY "${HCS_SPV_DIR}")
    set(HCS_SHADERS vecadd vecsub vecmul vecdiv fill copy scale dequant_q8_0 dequant_f16 dequant_q4_0 dequant_q6_k gemv_q4_0_split gemv_q8_0 gemv_q8_0_split gemv_f16 gemv_f16_split reduce_sum reduce_final matmul matadd matsub matscale matvec gemm dot reduce_max reduce_max_final reduce_min reduce_min_final clamp scan transpose scan_add_offsets histogram plasma_rgba dlm_corrupt dlm_masked_ce dlm_denoise dlm_sgd)
    foreach(shader IN LISTS HCS_SHADERS)
        set(src "${CMAKE_CURRENT_SOURCE_DIR}/shaders/hksl/${shader}.comp")
        set(spv "${HCS_SPV_DIR}/${shader}.spv")
        set(gen "${HCS_SPV_DIR}/spv_${shader}.cpp")
        add_custom_command(
            OUTPUT "${spv}"
            COMMAND "${GLSLC_EXECUTABLE}" --target-env=vulkan1.1 -O "${src}" -o "${spv}"
            DEPENDS "${src}"
            COMMENT "glslc ${shader}.comp -> ${shader}.spv"
            VERBATIM)
        add_custom_command(
            OUTPUT "${gen}"
            COMMAND "${CMAKE_COMMAND}" "-DINPUT=${spv}" "-DOUTPUT=${gen}"
                    "-DNAME=${shader}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_spirv.cmake"
            DEPENDS "${spv}"
            COMMENT "Embedding ${shader}.spv"
            VERBATIM)
        list(APPEND HCS_SHADER_GENERATED "${gen}")
    endforeach()
endif()

# ---------------------------------------------------------------------------
# Build-time validation of generated GLSL: hcscc lowers the checked-in HCSIR
# fixture, glslc must compile the result. A broken lowering fails the build.
# ---------------------------------------------------------------------------
if(HCS_ENABLE_VULKAN AND HCS_BUILD_TOOLS)
    set(HCS_IR_DIR "${CMAKE_CURRENT_BINARY_DIR}/ir")
    file(MAKE_DIRECTORY "${HCS_IR_DIR}")
    # Every fixture is lowered by hcscc and compiled by glslc during the build.
    set(HCS_IR_FIXTURES vecadd vecminmax bitops)
    set(HCS_IR_SPV_FILES)
    set(HCS_IR_EMBED_FILES)
    foreach(fixture IN LISTS HCS_IR_FIXTURES)
        set(HCS_IR_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/ir/${fixture}.hcsir")
        set(HCS_IR_GLSL "${HCS_IR_DIR}/${fixture}.comp")
        set(HCS_IR_SPV "${HCS_IR_DIR}/${fixture}.spv")
        add_custom_command(
            OUTPUT "${HCS_IR_GLSL}"
            COMMAND $<TARGET_FILE:hcscc> --input "${HCS_IR_SOURCE}" --output "${HCS_IR_GLSL}"
                    --stats
            DEPENDS hcscc "${HCS_IR_SOURCE}"
            COMMENT "hcscc: lower HCSIR fixture ${fixture} to GLSL"
            VERBATIM)
        add_custom_command(
            OUTPUT "${HCS_IR_SPV}"
            COMMAND "${GLSLC_EXECUTABLE}" --target-env=vulkan1.1 -O "${HCS_IR_GLSL}"
                    -o "${HCS_IR_SPV}"
            DEPENDS "${HCS_IR_GLSL}"
            COMMENT "glslc: validate generated GLSL from hcscc (${fixture})"
            VERBATIM)
        set(HCS_IR_EMBED "${HCS_IR_DIR}/spv_ir_${fixture}.cpp")
        add_custom_command(
            OUTPUT "${HCS_IR_EMBED}"
            COMMAND "${CMAKE_COMMAND}" "-DINPUT=${HCS_IR_SPV}" "-DOUTPUT=${HCS_IR_EMBED}"
                    "-DNAME=ir_${fixture}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_spirv.cmake"
            DEPENDS "${HCS_IR_SPV}"
            COMMENT "Embedding generated HCSIR SPIR-V (${fixture})"
            VERBATIM)
        list(APPEND HCS_IR_SPV_FILES "${HCS_IR_SPV}")
        list(APPEND HCS_IR_EMBED_FILES "${HCS_IR_EMBED}")
    endforeach()
    add_library(hcsuda_ir_spv STATIC ${HCS_IR_EMBED_FILES})
    add_custom_target(hcs_ir_shader_check ALL DEPENDS ${HCS_IR_SPV_FILES})
endif()

# ---------------------------------------------------------------------------
# Studio UI asset embedding (HTML + CSS + JS)
# ---------------------------------------------------------------------------
set(HCS_STUDIO_UI_GENERATED "${CMAKE_CURRENT_BINARY_DIR}/generated/studio_ui_embedded.cpp")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
add_custom_command(
    OUTPUT "${HCS_STUDIO_UI_GENERATED}"
    COMMAND "${CMAKE_COMMAND}"
            "-DHTML_INPUT=${CMAKE_CURRENT_SOURCE_DIR}/src/api/rest/studio/index.html"
            "-DCSS_INPUT=${CMAKE_CURRENT_SOURCE_DIR}/src/api/rest/studio/studio.css"
            "-DJS_INPUT=${CMAKE_CURRENT_SOURCE_DIR}/src/api/rest/studio/app.js"
            "-DOUTPUT=${HCS_STUDIO_UI_GENERATED}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_studio_ui.cmake"
    DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/src/api/rest/studio/index.html"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/api/rest/studio/studio.css"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/api/rest/studio/app.js"
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_studio_ui.cmake"
    COMMENT "Embedding modular Studio UI assets"
    VERBATIM)

# ---------------------------------------------------------------------------
# Core runtime library
# ---------------------------------------------------------------------------
add_library(hcsuda_core STATIC
    src/core/runtime.cpp
    src/ir/hcsir.cpp
    src/ir/lower_glsl.cpp
    src/translation/cuda_source/scanner.cpp
    src/translation/cuda_source/translator.cpp
    src/translation/binary/inspect.cpp
    src/translation/ptx_experimental/ptx_import.cpp
    src/inference/gguf_adapter/gguf_adapter.cpp
    src/inference/gguf_editor/gguf_editor.cpp
    src/inference/runtime/hardware_profile.cpp
    src/inference/image_studio/image_studio.cpp
    src/inference/runtime/inference_runtime.cpp
    src/inference/train_adapter/train_adapter.cpp
    src/model_store/sha256.cpp
    src/model_store/model_vault.cpp
    src/memory/hdd_ram_buffer.cpp
    src/api/mcp/mcp_server.cpp
    src/api/rest/rest_server.cpp
    src/api/rest/ui_page.cpp
    src/service/settings.cpp
    src/service/translation_jobs.cpp
    src/service/download_jobs.cpp
    src/backends/cpu/cpu_backend.cpp
    src/backends/vulkan/vk_backend.cpp
    ${HCS_STUDIO_UI_GENERATED}
    ${HCS_SHADER_GENERATED})

target_include_directories(hcsuda_core
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

# ---------------------------------------------------------------------------
# Shared-library shim for foreign-language bindings (V19-004)
#
# The core runtime is a STATIC archive by design (single-process products).
# Rust/Python bindings load one shared library instead of linking C++ object
# files, so this thin shim re-exports the stable C ABI as hcsuda_shim.dll/.so.
# It adds no behavior: every exported function forwards 1:1 to the hcsuda.h
# entry point. Loaded transitively by tests/rust/ffi_smoke.rs when built.
#
# Linux gate note (V19-009): the runtime's thread_local last-error storage is
# compiled local-exec TLS, which a shared object cannot relocate. The shim is
# therefore Windows-only until a PIC/initial-exec TLS pass is measured â€” the
# Rust FFI smoke SKIPs honestly on Linux (hcsuda-rt build.rs finds no shim).
# ---------------------------------------------------------------------------
if(WIN32)
    add_library(hcsuda_shim SHARED
        src/core/shim/exports.c)
    target_link_libraries(hcsuda_shim PRIVATE hcsuda_core)
    target_include_directories(hcsuda_shim
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
        PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    if(MSVC)
        target_compile_definitions(hcsuda_shim PRIVATE HCS_SHIM_EXPORTS)
    endif()
endif()

target_compile_definitions(hcsuda_core PRIVATE
    HCS_ENABLE_VULKAN=$<BOOL:${HCS_ENABLE_VULKAN}>
    HCS_USE_VALIDATION_LAYERS=$<BOOL:${HCS_VALIDATION_LAYERS}>)

if(HCS_ENABLE_VULKAN)
    target_include_directories(hcsuda_core PRIVATE "${VULKAN_INCLUDE_DIR}")
endif()

if(MSVC)
    target_compile_definitions(hcsuda_core PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_options(hcsuda_core PRIVATE /W4 /permissive- /utf-8 /EHsc)
    # MSVC incremental links have retained stale code after this archive changes.
    target_link_options(hcsuda_core INTERFACE /INCREMENTAL:NO)
    if(HCS_STATIC_ANALYSIS)
        target_compile_options(hcsuda_core PRIVATE /analyze /analyze:WX-)
    endif()
    if(HCS_WARNINGS_AS_ERRORS)
        target_compile_options(hcsuda_core PRIVATE /WX)
    endif()
else()
    target_compile_options(hcsuda_core PRIVATE -Wall -Wextra)
    if(HCS_WARNINGS_AS_ERRORS)
        target_compile_options(hcsuda_core PRIVATE -Werror)
    endif()
endif()

# ---------------------------------------------------------------------------
# Tools
# ---------------------------------------------------------------------------
if(HCS_BUILD_TOOLS)
    add_executable(hcsdoctor tools/hcsdoctor/main.cpp)
    target_link_libraries(hcsdoctor PRIVATE hcsuda_core)

    add_executable(hcsbench tools/hcsbench/main.cpp)
    target_link_libraries(hcsbench PRIVATE hcsuda_core)
    target_include_directories(hcsbench PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

    # DLM Vulkan reference kernels (ADR-DLM-006): CPU oracle + Vulkan parity,
    # tiny denoising sampler and LoRA SGD step. Not a second transformer runtime.
    # The embedded SPIR-V symbols only exist when the Vulkan shader lane is on.
    if(HCS_ENABLE_VULKAN)
        add_executable(hcsdlm tools/hcsdlm/main.cpp)
        target_link_libraries(hcsdlm PRIVATE hcsuda_core)
        target_include_directories(hcsdlm PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    endif()

    # The standalone socket host is Windows-only (winsock2). The REST handler
    # itself is portable and is covered by the unit suite on every platform.
    if(WIN32)
        add_executable(hcsbridge-rest tools/hcsbridge-rest/main.cpp)
        target_link_libraries(hcsbridge-rest PRIVATE hcsuda_core ws2_32)
        target_include_directories(hcsbridge-rest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    endif()

    add_executable(hcsbridge-mcp tools/hcsbridge-mcp/main.cpp)
    target_link_libraries(hcsbridge-mcp PRIVATE hcsuda_core)
    target_include_directories(hcsbridge-mcp PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

    add_executable(hcsgguf tools/hcsgguf/main.cpp)
    target_link_libraries(hcsgguf PRIVATE hcsuda_core)
    target_include_directories(hcsgguf PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

    add_executable(hcsinfer tools/hcsinfer/main.cpp)
    target_link_libraries(hcsinfer PRIVATE hcsuda_core)
    target_include_directories(hcsinfer PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    if(MSVC)
        target_compile_definitions(hcsinfer PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()

    add_executable(hcsport tools/hcsport/main.cpp)
    target_link_libraries(hcsport PRIVATE hcsuda_core)
    target_include_directories(hcsport PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    if(MSVC)
        target_compile_definitions(hcsport PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()

    add_executable(hcscc tools/hcscc/main.cpp)
    target_link_libraries(hcscc PRIVATE hcsuda_core)
    target_include_directories(hcscc PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    if(MSVC)
        target_compile_definitions(hcscc PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()

    add_executable(hcsuda tools/hcsuda/main.cpp)
    target_link_libraries(hcsuda PRIVATE hcsuda_core)

    add_executable(hcscoder tools/hcscoder/main.cpp)
    target_link_libraries(hcscoder PRIVATE hcsuda_core)
    target_include_directories(hcscoder PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    if(MSVC)
        target_compile_definitions(hcscoder PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()

    foreach(tool hcsuda hcscoder hcsdoctor hcsbench hcscc hcsport hcsgguf hcsinfer hcsbridge-mcp hcsbridge-rest)
        if(TARGET ${tool})
            if(MSVC)
                target_compile_options(${tool} PRIVATE /W4 /permissive- /utf-8)
                if(HCS_WARNINGS_AS_ERRORS)
                    target_compile_options(${tool} PRIVATE /WX)
                endif()
            else()
                target_compile_options(${tool} PRIVATE -Wall -Wextra)
                if(HCS_WARNINGS_AS_ERRORS)
                    target_compile_options(${tool} PRIVATE -Werror)
                endif()
            endif()
        endif()
    endforeach()
endif()

# ---------------------------------------------------------------------------
# Native single-file setup executable (embeds the release payload).
# ---------------------------------------------------------------------------
find_package(Python3 COMPONENTS Interpreter QUIET)
if(WIN32 AND HCS_BUILD_TOOLS AND Python3_Interpreter_FOUND)
    set(HCS_SETUP_STAGE "${CMAKE_CURRENT_BINARY_DIR}/setup_payload")
    set(HCS_SETUP_HEADER "${CMAKE_CURRENT_BINARY_DIR}/generated/setup_payload.h")
    file(MAKE_DIRECTORY "${HCS_SETUP_STAGE}" "${CMAKE_CURRENT_BINARY_DIR}/generated")
    set(HCS_SETUP_COPY_COMMANDS)
    foreach(tool hcsuda hcscoder hcsdoctor hcsbench hcscc hcsport hcsgguf hcsinfer hcsbridge-mcp hcsbridge-rest)
        list(APPEND HCS_SETUP_COPY_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    $<TARGET_FILE:${tool}> "${HCS_SETUP_STAGE}/${tool}.exe")
    endforeach()
    foreach(doc LICENSE NOTICE THIRD_PARTY_NOTICES.md README.md)
        list(APPEND HCS_SETUP_COPY_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/${doc}" "${HCS_SETUP_STAGE}/${doc}")
    endforeach()
    foreach(script install.ps1 uninstall.ps1)
        list(APPEND HCS_SETUP_COPY_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/installer/${script}" "${HCS_SETUP_STAGE}/${script}")
    endforeach()
    # V33-002: brand icon ships in the payload for shortcut branding.
    list(APPEND HCS_SETUP_COPY_COMMANDS
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/ui/assets/brand/hcsuda-icon.ico" "${HCS_SETUP_STAGE}/hcsuda-icon.ico")
    add_custom_command(
        OUTPUT "${HCS_SETUP_HEADER}"
        ${HCS_SETUP_COPY_COMMANDS}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/installer/embed_payload.py"
                --input "${HCS_SETUP_STAGE}" --output "${HCS_SETUP_HEADER}"
        DEPENDS hcsuda hcscoder hcsdoctor hcsbench hcscc hcsport hcsgguf hcsinfer hcsbridge-mcp hcsbridge-rest
                "${CMAKE_CURRENT_SOURCE_DIR}/installer/install.ps1"
                "${CMAKE_CURRENT_SOURCE_DIR}/installer/uninstall.ps1"
                "${CMAKE_CURRENT_SOURCE_DIR}/ui/assets/brand/hcsuda-icon.ico"
                "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
                "${CMAKE_CURRENT_SOURCE_DIR}/NOTICE"
                "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
                "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
        COMMENT "Embedding HCSUDA setup payload"
        VERBATIM)
    add_executable(HCSUDA-Setup-x64 WIN32
        tools/hcsuda_setup/main.cpp "${HCS_SETUP_HEADER}")
    target_include_directories(HCSUDA-Setup-x64 PRIVATE
        "${CMAKE_CURRENT_BINARY_DIR}/generated")
    if(MSVC)
        target_compile_options(HCSUDA-Setup-x64 PRIVATE /W4 /permissive- /utf-8)
    endif()
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(HCS_BUILD_TESTS)
    enable_testing()
    set(HCS_TEST_SOURCES
        tests/unit/test_main.cpp
        tests/unit/test_api.cpp
        tests/unit/test_cpu.cpp
        tests/unit/test_flows.cpp
        tests/unit/test_graph.cpp
        tests/unit/test_kernels_extra.cpp
        tests/unit/test_kernel_registry.cpp
        tests/unit/test_hcsport.cpp
        tests/unit/test_binary_inspect.cpp
        tests/unit/test_ptx_import.cpp
        tests/unit/test_gguf_adapter.cpp
    tests/unit/test_hardware_profile.cpp
        tests/unit/test_train_and_compat.cpp
        tests/unit/test_v3_jspace_and_gguf_editor.cpp
        tests/unit/test_image_studio.cpp
        tests/unit/test_hdd_ram_quant.cpp
        tests/unit/test_model_vault.cpp
        tests/unit/test_mcp.cpp
        tests/unit/test_rest.cpp
        tests/unit/test_translation_jobs.cpp
        tests/unit/test_translate.cpp
        tests/unit/test_stress.cpp
        tests/unit/test_settings.cpp
        tests/unit/test_ir.cpp
        tests/unit/test_ir_glsl.cpp
        tests/unit/test_ir_serialization.cpp
        tests/unit/test_vulkan.cpp)
    if(HCS_ENABLE_VULKAN)
        # Needs the generated HCSCC SPIR-V library, which only exists in Vulkan builds.
        list(APPEND HCS_TEST_SOURCES tests/unit/test_ir_vulkan.cpp)
    endif()
    add_executable(hcs_tests ${HCS_TEST_SOURCES})
    target_link_libraries(hcs_tests PRIVATE hcsuda_core)
    if(HCS_ENABLE_VULKAN)
        target_link_libraries(hcs_tests PRIVATE hcsuda_ir_spv)
    endif()
    target_include_directories(hcs_tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/unit"
        "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_definitions(hcs_tests PRIVATE
        HCS_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    if(MSVC)
        target_compile_options(hcs_tests PRIVATE /W4 /permissive- /utf-8)
        if(HCS_WARNINGS_AS_ERRORS)
            target_compile_options(hcs_tests PRIVATE /WX)
        endif()
    else()
        target_compile_options(hcs_tests PRIVATE -Wall -Wextra)
        if(HCS_WARNINGS_AS_ERRORS)
            target_compile_options(hcs_tests PRIVATE -Werror)
        endif()
    endif()
    add_test(NAME hcs_unit COMMAND hcs_tests)

    # V31-011/018: offline registry and research-ledger validators.
    add_test(NAME hcs_skills_registry
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_skills_registry.py")
    set_tests_properties(hcs_skills_registry PROPERTIES TIMEOUT 60)
    add_test(NAME hcs_research_ledger
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_research_ledger.py")
    set_tests_properties(hcs_research_ledger PROPERTIES TIMEOUT 60)
    add_test(NAME hcs_v31_rsi
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/hcs_v31_rsi.py")
    set_tests_properties(hcs_v31_rsi PROPERTIES TIMEOUT 60)

    # DLM Vulkan lanes (ADR-DLM-006): CPU-oracle differential parity, tiny
    # denoising inference step and LoRA SGD step. Only present with Vulkan.
    if(HCS_BUILD_TOOLS AND HCS_ENABLE_VULKAN)
        add_test(NAME hcs_dlm_vulkan COMMAND hcsdlm verify)
        set_tests_properties(hcs_dlm_vulkan PROPERTIES TIMEOUT 120)
    endif()
    add_test(NAME hcs_dlm_reference
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/hcs_dlm_reference.py" selftest)
    set_tests_properties(hcs_dlm_reference PROPERTIES TIMEOUT 60)
    add_test(NAME hcs_dlm_runtime_train
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/hcs_dlm_runtime_train.py" selftest)
    set_tests_properties(hcs_dlm_runtime_train PROPERTIES TIMEOUT 300)
    add_test(NAME hcs_dlm_runtime_train_test
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/hcs_dlm_runtime_train_test.py")
    set_tests_properties(hcs_dlm_runtime_train_test PROPERTIES TIMEOUT 60 DEPENDS hcs_dlm_runtime_train)
    add_test(NAME hcs_dlm_cache
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/hcs_dlm_trajectory_cache.py" selftest)
    set_tests_properties(hcs_dlm_cache PROPERTIES TIMEOUT 60)
    add_test(NAME hcs_dlm_adapter
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/hcs_dlm_adapter.py" selftest)
    set_tests_properties(hcs_dlm_adapter PROPERTIES TIMEOUT 60)
    add_test(NAME hcs_dlm_tools
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/hcs_dlm_tool_fixtures.py" selftest)
    set_tests_properties(hcs_dlm_tools PROPERTIES TIMEOUT 60)
    add_test(NAME hcs_dlm_cli COMMAND hcsuda dlm fixtures)
    set_tests_properties(hcs_dlm_cli PROPERTIES TIMEOUT 60)
    add_test(NAME hcs_ui_keyless
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/hcs_ui_keyless_check.py" check)
    set_tests_properties(hcs_ui_keyless PROPERTIES TIMEOUT 60)

    # V21-006: agent-bench harness self-test (offline, deterministic).
    # Use the CMake-resolved interpreter, not a bare "python": WSL/CI runners
    # can expose broken shims for the bare name (Windows interop exits 127).
    add_test(NAME hcs_agent_bench_selftest
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/agent_bench/harness.py" self-test)
    set_tests_properties(hcs_agent_bench_selftest PROPERTIES TIMEOUT 180)
    add_test(NAME hcs_unsupported_catalogue
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/scripts/test_unsupported_catalogue.py")
    set_tests_properties(hcs_unsupported_catalogue PROPERTIES TIMEOUT 60)
    add_test(NAME hcs_swe_local_selftest
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/agent_bench/swe_local.py" selftest)
    set_tests_properties(hcs_swe_local_selftest PROPERTIES TIMEOUT 180)
    add_test(NAME hcs_agent_bench_v2_selftest
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/agent_bench/agent_bench_v2.py" selftest)
    set_tests_properties(hcs_agent_bench_v2_selftest PROPERTIES TIMEOUT 180)

    add_executable(hcs_c_abi_smoke tests/unit/c_abi_smoke.c)
    target_link_libraries(hcs_c_abi_smoke PRIVATE hcsuda_core)
    target_include_directories(hcs_c_abi_smoke PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    if(MSVC)
        target_compile_options(hcs_c_abi_smoke PRIVATE /W4 /permissive- /utf-8 /std:c11)
        if(HCS_WARNINGS_AS_ERRORS)
            target_compile_options(hcs_c_abi_smoke PRIVATE /WX)
        endif()
    else()
        target_compile_options(hcs_c_abi_smoke PRIVATE -Wall -Wextra -Werror -std=c11)
    endif()
    add_test(NAME hcs_c_abi_smoke COMMAND hcs_c_abi_smoke)
    if(WIN32)
        add_test(NAME hcs_ui_capture
            COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
                    -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/ui/capture_ui.ps1"
                    -ServerExe "$<TARGET_FILE:hcsbridge-rest>")
        set_tests_properties(hcs_ui_capture PROPERTIES TIMEOUT 90 SKIP_REGULAR_EXPRESSION "SKIP:")
        add_test(NAME hcs_ui_a11y
            COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
                    -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/ui/check_a11y.ps1"
                    -ServerExe "$<TARGET_FILE:hcsbridge-rest>")
        set_tests_properties(hcs_ui_a11y PROPERTIES TIMEOUT 90 SKIP_REGULAR_EXPRESSION "SKIP:")
        add_test(NAME hcs_ui_keyboard
            COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
                    -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/ui/check_keyboard.ps1"
                    -ServerExe "$<TARGET_FILE:hcsbridge-rest>")
        set_tests_properties(hcs_ui_keyboard PROPERTIES TIMEOUT 120 SKIP_REGULAR_EXPRESSION "SKIP:")
        add_test(NAME hcs_ui_routes
            COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
                    -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/ui/check_routes.ps1"
                    -ServerExe "$<TARGET_FILE:hcsbridge-rest>")
        set_tests_properties(hcs_ui_routes PROPERTIES TIMEOUT 120 SKIP_REGULAR_EXPRESSION "SKIP:")
        add_test(NAME hcs_ui_e2e
            COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
                    -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/ui/check_e2e_workflows.ps1"
                    -ServerExe "$<TARGET_FILE:hcsbridge-rest>")
        set_tests_properties(hcs_ui_e2e PROPERTIES TIMEOUT 120 SKIP_REGULAR_EXPRESSION "SKIP:")
    endif()
endif()

message(STATUS "HCSUDA ${PROJECT_VERSION}: Vulkan backend ${HCS_ENABLE_VULKAN}, tests ${HCS_BUILD_TESTS}")
