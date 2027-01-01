cmake_minimum_required(VERSION 3.21)

project(fileattr LANGUAGES C)

add_executable(app src/app.c)
set_target_properties(app
	PROPERTIES
		C_STANDARD 23
		C_STANDARD_REQUIRED ON
		C_EXTENSIONS OFF
)
