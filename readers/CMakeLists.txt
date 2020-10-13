cmake_minimum_required(VERSION 3.3)


set(READ_TAG modal_read_apriltag_config)
add_executable(${READ_TAG} modal_read_apriltag_config.c)
target_link_libraries(${READ_TAG} LINK_PUBLIC modal_json)


install(
	TARGETS ${READ_TAG}
	LIBRARY			DESTINATION /usr/lib
	RUNTIME			DESTINATION /usr/bin
	PUBLIC_HEADER	DESTINATION /usr/include
)