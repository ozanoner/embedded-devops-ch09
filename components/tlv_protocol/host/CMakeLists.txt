cmake_minimum_required(VERSION 3.16)
project(tlv_protocol C)

add_library(tlv_protocol STATIC ../tlv.c)

target_include_directories(tlv_protocol PUBLIC ../include)
target_compile_options(tlv_protocol PRIVATE -Wall -Wextra -Werror)
set_target_properties(tlv_protocol PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
