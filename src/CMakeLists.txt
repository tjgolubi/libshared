cmake_minimum_required (VERSION 3.10)
include_directories (${CMAKE_CURRENT_SOURCE_DIR}
                     ${CMAKE_CURRENT_SOURCE_DIR}/..)

set (shared_HEADERS Color.h
                    Configuration.h
                    Datetime.h
                    Duration.h
                    FS.h
                    JSON.h
                    Pig.h
                    RX.h
                    Table.h
                    Timer.h
                    clipped.h
                    shared.h
                    format.h
                    unicode.h
                    utf8.h
                    wcwidth.h)

set (shared_SRCS Color.cpp
                 Configuration.cpp
                 Datetime.cpp
                 Duration.cpp
                 FS.cpp
                 JSON.cpp
                 Pig.cpp
                 RX.cpp
                 Table.cpp
                 Timer.cpp
                 clipped.cpp
                 format.cpp
                 shared.cpp
                 unicode.cpp
                 utf8.cpp
                 ${shared_HEADERS})

add_library (shared STATIC ${shared_SRCS})

# Shared rendering interfaces expose fmt styles to consumers.
target_link_libraries (shared PUBLIC tjg::tjg)

if (LIBSHARED_IS_TOP_LEVEL)
  set (CMAKE_INSTALL_LIBDIR lib CACHE PATH "Output directory for libraries")
  install (TARGETS shared DESTINATION lib)
  install (FILES ${shared_HEADERS} DESTINATION include)
  install (FILES tjg/format_specs.hpp DESTINATION include/tjg)
endif ()
