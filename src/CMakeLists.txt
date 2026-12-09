# Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>

# The logonserver serves every client version (classic realm list and Battle.net
# login) and the world server carries every world transport; the expansion of a
# realm comes from its configuration.
add_subdirectory(shared)

# one logonserver for every client version: the classic realm list and the Battle.net login
add_subdirectory(logonserver)

# world transports of the Battle.net clients
add_subdirectory(version)

add_subdirectory(world)
add_subdirectory(collision)

if (BUILD_TOOLS)
    add_subdirectory(tools)
endif ()

if (BUILD_EXTRAS)
    add_subdirectory(tools/extras)
endif ()
