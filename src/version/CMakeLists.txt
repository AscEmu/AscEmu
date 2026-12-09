# Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>

# World transports of the Battle.net clients, all of them are part of every build; the server
# picks the one of its expansion at runtime. WoD and Legion share the RC4 transport in Shared/,
# BfA, Shadowlands, Dragonflight, The War Within, Midnight and Forever the AES transport there;
# the values of a profile come from <profile>/World/WorldProfile.hpp.
set(VERSION_CLIENT_DIRS WoD Legion BfA Shadowlands Dragonflight TheWarWithin Midnight Forever Shared)

set(VERSION_CLIENT_SRCS)
foreach (VERSION_CLIENT_DIR ${VERSION_CLIENT_DIRS})
    file(GLOB_RECURSE VERSION_CLIENT_DIR_SRCS CONFIGURE_DEPENDS
        ${VERSION_CLIENT_DIR}/*.cpp
        ${VERSION_CLIENT_DIR}/*.h
        ${VERSION_CLIENT_DIR}/*.hpp
        ${VERSION_CLIENT_DIR}/*.inc
    )
    list(APPEND VERSION_CLIENT_SRCS ${VERSION_CLIENT_DIR_SRCS})
endforeach ()
unset(VERSION_CLIENT_DIR_SRCS)

add_library(version_client STATIC ${VERSION_CLIENT_SRCS})

target_include_directories(version_client PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/shared
    ${CMAKE_SOURCE_DIR}/src/world
)

target_include_directories(version_client SYSTEM PRIVATE
    ${CMAKE_SOURCE_DIR}/dep/g3dlite/include
)

if (TARGET zlibstatic)
    set(VERSION_CLIENT_ZLIB_TARGET zlibstatic)
elseif (TARGET zlib)
    set(VERSION_CLIENT_ZLIB_TARGET zlib)
elseif (TARGET ZLIB::ZLIB)
    set(VERSION_CLIENT_ZLIB_TARGET ZLIB::ZLIB)
else ()
    message(FATAL_ERROR "version_client requires a zlib target")
endif ()

target_link_libraries(version_client
    PUBLIC
        shared
    PRIVATE
        ${VERSION_CLIENT_ZLIB_TARGET}
        g3dlite
)

unset(VERSION_CLIENT_ZLIB_TARGET)
ascemu_source_group(${CMAKE_CURRENT_SOURCE_DIR})
unset(VERSION_CLIENT_SRCS)
unset(VERSION_CLIENT_DIRS)
