idf_component_register(
    SRCS
        "main.c"
        "ip4_loopback_hook.c"
    INCLUDE_DIRS
        "."
)

idf_component_get_property(lwip lwip COMPONENT_LIB)
target_compile_options(${lwip} PRIVATE "-I${CMAKE_CURRENT_LIST_DIR}")
target_compile_definitions(
    ${lwip}
    PRIVATE
        "-DESP_IDF_LWIP_HOOK_FILENAME=\"ip4_loopback_hook.h\""
)
