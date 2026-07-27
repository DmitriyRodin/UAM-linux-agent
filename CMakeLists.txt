cmake_minimum_required(VERSION 3.20)
project(uam_agent C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBBPF REQUIRED libbpf)
find_package(Threads REQUIRED)
find_package(SQLite3 REQUIRED)
find_package(Boost 1.65.0 REQUIRED)

set(BPF_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/bpf/process_monitor.bpf.c")
set(BPF_OBJ "${CMAKE_CURRENT_BINARY_DIR}/process_monitor.bpf.o")
set(BPF_SKEL "${CMAKE_CURRENT_BINARY_DIR}/process_monitor.skel.h")

add_custom_command(
    OUTPUT ${BPF_OBJ}
    COMMAND clang -g -O2 -target bpf -D__TARGET_ARCH_x86 
            -I/usr/include/x86_64-linux-gnu
            -c ${BPF_SRC} -o ${BPF_OBJ}
    DEPENDS ${BPF_SRC}
    COMMENT "[eBPF] Compiling C kernel code to BPF bytecode"
)

add_custom_command(
    OUTPUT ${BPF_SKEL}
    COMMAND bpftool gen skeleton ${BPF_OBJ} > ${BPF_SKEL}
    DEPENDS ${BPF_OBJ}
    COMMENT "[eBPF] Generating skeleton header (process_monitor.skel.h)"
)

add_custom_target(generate_bpf_skel DEPENDS ${BPF_SKEL})

set(SOURCES
    src/main.cpp
    src/linux/LinuxProcessMonitor.cpp
    src/SqliteLogger.cpp
)

add_executable(uam_agent ${SOURCES})

target_include_directories(uam_agent PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
    ${LIBBPF_INCLUDE_DIRS}
    ${Boost_INCLUDE_DIRS}
    ${SQLite3_INCLUDE_DIRS}
)

target_link_libraries(uam_agent PRIVATE 
    ${LIBBPF_LIBRARIES}
    SQLite::SQLite3
    Threads::Threads
)

add_dependencies(uam_agent generate_bpf_skel)
