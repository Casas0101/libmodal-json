cmake_minimum_required(VERSION 3.3)


set(EXAMPLENAME modal-test-json)
add_executable(${EXAMPLENAME} modal_test_json.c)
target_link_libraries(${EXAMPLENAME} LINK_PUBLIC modal_json)


install(
	TARGETS ${EXAMPLENAME}
	LIBRARY			DESTINATION /usr/lib
	RUNTIME			DESTINATION /usr/bin
	PUBLIC_HEADER	DESTINATION /usr/include
)