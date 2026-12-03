# [TEMP] [CHOSEN, not recovered] Separately compiled retail replay access.
# Each archive includes exactly one production TU. Never add its source to a game manifest.
set(retail_seam_names
    collision_culler
    demo_camera
    sound_quality
    terrain_edges
    player_id
    object_predicate
    message_wrappers
    null_nametag
    helicopter_engine
    projectile_attachment
    object_flags
    map_list
    object_environment
    python_fields
    memory_allocator
    memory_alloc_info
    memory_trace
    memory_pools
    md5
)
if(UNIX)
    list(APPEND retail_seam_names unix_file_info)
endif()

foreach(name IN LISTS retail_seam_names)
    set(target bf2_retail_seam_${name})
    add_library(${target} STATIC EXCLUDE_FROM_ALL ${name}.cpp)
    list(APPEND retail_seam_targets ${target})
    bf2_configure_cpp_target(${target})
    bf2_set_platform_compat(${target})
    bf2_set_image(${target} 1)
    target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
        "${BF2_ROOT}" ${BF2_PYTHON_INCLUDE_DIRS})
    target_compile_definitions(${target} PRIVATE BF2_STATIC_PLUGINS=1 _ITERATOR_DEBUG_LEVEL=0)
    if(BF2_BUILD_POSIX)
        target_compile_definitions(${target} PRIVATE BF2_PLATFORM_POSIX)
        if(APPLE)
            target_compile_definitions(${target} PRIVATE _MACOSX)
        else()
            target_compile_definitions(${target} PRIVATE _LINUX)
        endif()
    endif()
    target_link_libraries(${target} PUBLIC bf2_recovered)
    if(name MATCHES "^memory_")
        target_compile_definitions(${target} PRIVATE BF2_MEMORY_BUILD)
        target_link_libraries(${target} PUBLIC bf2_memory_internal)
    endif()
    if(NOT MSVC)
        target_compile_options(${target} PRIVATE -ffunction-sections -fdata-sections)
        if(APPLE)
            target_link_options(${target} INTERFACE -Wl,-dead_strip)
        else()
            target_link_options(${target} INTERFACE -Wl,--gc-sections)
        endif()
    endif()
endforeach()
add_custom_target(bf2_retail_seams DEPENDS ${retail_seam_targets})

if(UNIX)
    add_executable(bf2_retail_access_check EXCLUDE_FROM_ALL access_check.cpp
        "${bf2_tool_objects_entry}" ${bf2_voipserver_only_sources})
    bf2_configure_cpp_target(bf2_retail_access_check)
    bf2_set_platform_compat(bf2_retail_access_check)
    bf2_set_image(bf2_retail_access_check 1)
    target_compile_definitions(bf2_retail_access_check PRIVATE BF2_MEMORY_BUILD)
    target_link_libraries(bf2_retail_access_check PRIVATE ${retail_seam_targets}
        dice_py Threads::Threads ${CMAKE_DL_LIBS} ${CURSES_LIBRARIES})
    if(BUILD_TESTING)
        if(APPLE)
            # Match the offline server-fixture policy even though this entry opens no sockets.
            add_test(NAME bf2_retail_access_check COMMAND /usr/bin/sandbox-exec
                -D "REFERENCE=$ENV{HOME}/Applications"
                -f "${CMAKE_SOURCE_DIR}/Code/Tests/macos_stage1a/offline.sb"
                /usr/bin/env "DYLD_LIBRARY_PATH=${CMAKE_BINARY_DIR}/bin_macos"
                $<TARGET_FILE:bf2_retail_access_check> +port 16890 +noSound 1)
        else()
            add_test(NAME bf2_retail_access_check COMMAND bf2_retail_access_check)
        endif()
    endif()
endif()
