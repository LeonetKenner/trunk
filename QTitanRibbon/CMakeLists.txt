find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets PrintSupport)

if(CMAKE_CROSSCOMPILING AND CMAKE_HOST_UNIX)
  if(TARGET Qt5::moc AND EXISTS "/usr/bin/moc")
    set_target_properties(Qt5::moc PROPERTIES IMPORTED_LOCATION "/usr/bin/moc")
  endif()
  if(TARGET Qt5::uic AND EXISTS "/usr/bin/uic")
    set_target_properties(Qt5::uic PROPERTIES IMPORTED_LOCATION "/usr/bin/uic")
  endif()
  if(TARGET Qt5::rcc AND EXISTS "/usr/bin/rcc")
    set_target_properties(Qt5::rcc PROPERTIES IMPORTED_LOCATION "/usr/bin/rcc")
  endif()
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_definitions(-DQTITAN_LIBRARY_STATIC)

file(GLOB QTN_RIBBON_SOURCES "src/ribbon/*.cpp")
file(GLOB QTN_RIBBON_HEADERS "src/ribbon/*.h" "include/*.h" "src/base/*.h")
file(GLOB QTN_STYLE_SOURCES "src/styles/*.cpp")
file(GLOB QTN_STYLE_HEADERS "src/styles/*.h")

if(NOT WIN32)
  list(FILTER QTN_RIBBON_SOURCES EXCLUDE REGEX ".*_win\\.cpp$")
  list(FILTER QTN_RIBBON_HEADERS EXCLUDE REGEX ".*_win\\.h$")
  list(FILTER QTN_STYLE_SOURCES EXCLUDE REGEX ".*_win\\.cpp$")
else()
  include_directories(
    ${Qt5Core_PRIVATE_INCLUDE_DIRS}
    ${Qt5Gui_PRIVATE_INCLUDE_DIRS}
    ${Qt5Widgets_PRIVATE_INCLUDE_DIRS}
  )
endif()

add_library(qtnribbon STATIC
  ${QTN_RIBBON_SOURCES}
  ${QTN_RIBBON_HEADERS}
  ${QTN_STYLE_SOURCES}
  ${QTN_STYLE_HEADERS}
  src/ribbon/QtnRibbonResources.qrc
)

target_include_directories(qtnribbon PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/src/base
  ${CMAKE_CURRENT_SOURCE_DIR}/src/ribbon
  ${CMAKE_CURRENT_SOURCE_DIR}/src/styles
)

if(UNIX)
  set_target_properties(qtnribbon PROPERTIES COMPILE_FLAGS "-std=gnu++17 -fpermissive -Wno-deprecated-declarations")
endif()

target_link_libraries(qtnribbon PUBLIC
  Qt5::Core
  Qt5::Gui
  Qt5::Widgets
  Qt5::PrintSupport
)
