cmake_minimum_required(VERSION 3.3)
project(libmodal_json)

set(CMAKE_C_FLAGS "-std=gnu99 -Wall -Wextra -Wuninitialized \
	-Wunused-variable -Wdouble-promotion -Wmissing-prototypes \
	-Wmissing-declarations -Werror=undef -Wno-unused-function ${CMAKE_C_FLAGS}")

add_subdirectory (library)
add_subdirectory (example)
add_subdirectory (readers)