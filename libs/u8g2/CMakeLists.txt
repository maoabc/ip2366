cmake_minimum_required(VERSION 3.5)
project(u8g2)

file(GLOB COMPONENT_SRCS csrc/*.c)
file(GLOB COMPONENT_HDRS csrc/*.h)

add_library(u8g2 STATIC ${COMPONENT_SRCS})
target_include_directories(u8g2 PUBLIC "${CMAKE_CURRENT_LIST_DIR}/csrc")

