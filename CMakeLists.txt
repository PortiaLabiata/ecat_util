cmake_minimum_required(VERSION 3.12)
project(ecat_util LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(LIB_PATH lib)

set(EXTERNAL_LIBS imgui soem)
set(INTERNAL_LIBS ecat feedback)

if (MSVC)
	add_compile_options(/W4 /WX /DEBUG)
else()
	add_compile_options(
		-Werror
		-Wall
		-Wextra
		-lm
	)
endif()

add_executable(main main.cpp window.cpp side_panel.cpp console.cpp coe_panel.cpp)
include_directories(${LIB_PATH}/imgui)
include_directories(${LIB_PATH}/imgui/backends)
include_directories(${LIB_PATH}/SOEM/include)

foreach (item ${EXTERNAL_LIBS})
	add_subdirectory(${LIB_PATH}/${item})
endforeach()

foreach (item ${INTERNAL_LIBS})
	add_subdirectory(${item})	
endforeach()

target_include_directories(ecat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(main PUBLIC ${INTERNAL_LIBS} ${EXTERNAL_LIBS})
