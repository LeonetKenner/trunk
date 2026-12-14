if(UNIX AND NOT ANDROID AND NOT APPLE)
  find_package(SDL2 REQUIRED)
  include_directories(${SDL2_INCLUDE_DIRS})
elseif(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/thirdparty/SDL2/include/SDL.h")
  set(sdl2_ROOT "${CMAKE_SOURCE_DIR}/thirdparty/SDL2")
  include_directories(
    "${CMAKE_BINARY_DIR}/thirdparty/SDL2/include"
    "${CMAKE_BINARY_DIR}/thirdparty/SDL2/include/SDL2"
    "${CMAKE_BINARY_DIR}/thirdparty/SDL2/include-config-$<LOWER_CASE:$<CONFIG>>/SDL2"
  )
else()
  file(TO_CMAKE_PATH "${CONTRIB_PATH}/SDL2" sdl2_ROOT)
  include_directories("${sdl2_ROOT}/include")
endif()
