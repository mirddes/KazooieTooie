# Kazooie's enemies. The C files are Kazooie's own (decomp/) and what stands in for
# the rest of its engine (port/); bridge.cpp is part of the main program.
file(GLOB KAZOOIE_ENEMIES_C CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/decomp/enemies/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/decomp/cutscenes/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/decomp/race/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/decomp/engine.c
    ${CMAKE_CURRENT_SOURCE_DIR}/decomp/engine/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/port/*.c)
list(FILTER KAZOOIE_ENEMIES_C EXCLUDE REGEX "guard\\.c$")
add_library(kazooie_enemies STATIC ${KAZOOIE_ENEMIES_C})
target_include_directories(kazooie_enemies PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/port ${CMAKE_CURRENT_SOURCE_DIR}/decomp/include)
target_compile_definitions(kazooie_enemies PRIVATE
    VERSION=0 _FINALROM NDEBUG F3DEX_GBI BUILD_VERSION=VERSION_I ANTI_TAMPER=0
    ANTI_PIRACY=0)
# Written for a compiler of 1998, with pointers kept in 32-bit integers.
set(KAZOOIE_ENEMIES_FLAGS -std=gnu99 -fno-strict-aliasing -fwrapv -w
    -Wno-incompatible-function-pointer-types -Wno-int-conversion
    -Wno-incompatible-pointer-types -Werror=implicit-function-declaration)
if (MSVC)
    list(TRANSFORM KAZOOIE_ENEMIES_FLAGS PREPEND "/clang:")
endif()
target_compile_options(kazooie_enemies PRIVATE ${KAZOOIE_ENEMIES_FLAGS})
if (MSVC)
    target_compile_options(kazooie_enemies PRIVATE
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/port/names.h"
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/port/prototypes.h")
else()
    target_compile_options(kazooie_enemies PRIVATE
        "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/port/names.h"
        "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/port/prototypes.h")
endif()

# On its own, because it uses the system's headers and not Kazooie's.
add_library(kazooie_enemies_guard STATIC ${CMAKE_CURRENT_SOURCE_DIR}/port/guard.c)
target_link_libraries(kazooie_enemies PUBLIC kazooie_enemies_guard)
