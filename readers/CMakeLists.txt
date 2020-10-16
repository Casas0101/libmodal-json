cmake_minimum_required(VERSION 3.3)


set(READ_TAG modal-read-apriltag-config)
add_executable(${READ_TAG} ${READ_TAG}.c)
target_link_libraries(${READ_TAG} LINK_PUBLIC modal_json)

set(READ_CAM modal-read-camera-cal)
add_executable(${READ_CAM} ${READ_CAM}.c)
target_link_libraries(${READ_CAM} LINK_PUBLIC modal_json)

set(READ_EXT modal-read-extrinsic-config)
add_executable(${READ_EXT} ${READ_EXT}.c)
target_link_libraries(${READ_EXT} LINK_PUBLIC modal_json)


install(
	TARGETS ${READ_TAG} ${READ_CAM} ${READ_EXT}
	LIBRARY			DESTINATION /usr/lib
	RUNTIME			DESTINATION /usr/bin
	PUBLIC_HEADER	DESTINATION /usr/include
)