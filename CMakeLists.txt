cmake_minimum_required(VERSION 3.21)

project(fileattr LANGUAGES C)

if(CMAKE_C_COMPILER_TARGET)
else()
	execute_process(
		COMMAND ${CMAKE_C_COMPILER} -dumpmachine
		OUTPUT_VARIABLE CMAKE_C_COMPILER_TARGET
		OUTPUT_STRIP_TRAILING_WHITESPACE
	)
endif()

add_executable(app src/app.c)
set_target_properties(app
	PROPERTIES
		C_STANDARD 23
		C_STANDARD_REQUIRED ON
		C_EXTENSIONS OFF
)
target_compile_definitions(app
	PRIVATE
		TARGET_TRIPLE="${CMAKE_C_COMPILER_TARGET}"
)
target_include_directories(app
	PUBLIC
		include
)
