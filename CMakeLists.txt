cmake_minimum_required(VERSION 3.14)
project(eink_reviewer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Dependencies
find_package(Drogon REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBGIT2 REQUIRED libgit2)

# Include Dirs
include_directories(src)
include_directories(${LIBGIT2_INCLUDE_DIRS})
link_directories(${LIBGIT2_LIBRARY_DIRS})

# Server Executable
add_executable(server 
    src/server_main.cc
    src/GitService.cc
    src/controllers/ReviewController.cc
)
target_link_libraries(server PRIVATE Drogon::Drogon ${LIBGIT2_LIBRARIES})
if(APPLE)
    target_link_libraries(server PRIVATE "-framework CoreFoundation -framework Security")
endif()

# CLI Executable
add_executable(kindle-git
    src/cli_main.cc
    src/GitService.cc
)
target_link_libraries(kindle-git PRIVATE Drogon::Drogon ${LIBGIT2_LIBRARIES})
