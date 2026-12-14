find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Network Xml OpenGL Concurrent PrintSupport WebKit WebKitWidgets)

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
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

add_definitions(-DQT_NO_KEYWORDS -DQTITAN_LIBRARY_STATIC -DBOOST_THREAD_PROVIDES_FUTURE_CONTINUATION)

include_directories(
  .
  ../QTitanRibbon/include
  ../QTitanRibbon/src/base
  ../QTitanRibbon/src/ribbon
  ../QTitanRibbon/src/styles
  ../ClientBase
  ../Base/include
  ../Log/include
  ../App/include
  ../App/script
  ../App/Luau/VM/include
  ../App/Luau/VM/src
  ../Network
  ../Network/include
  ../Network/raknet/Source
  ../Rendering/g3d/include
  ../Rendering/RbxG3D/include
  ../Rendering/GfxBase/include
  ../Rendering/GfxCore/include
  ../Rendering/AppDraw/include
  ../Rendering/GfxRender
  ../Rendering/GfxRender/include
  ../App.BulletPhysics
  ../ClientShared
  ../Win
  ../CSG
)

file(GLOB STUDIO_SOURCES "*.cpp")
file(GLOB STUDIO_HEADERS "*.h")
file(GLOB STUDIO_UIS "*.ui")

if(NOT APPLE)
  list(FILTER STUDIO_SOURCES EXCLUDE REGEX "(AppleCrashReporter|Breakpad.*|StudioMacUtilities)\\.cpp$")
  list(FILTER STUDIO_HEADERS EXCLUDE REGEX "(AppleCrashReporter|Breakpad.*|StudioMacUtilities)\\.h$")
endif()

set(STUDIO_EXTRA_SOURCES
  RobloxStudio.qrc
  ../ClientShared/RobloxServicesTools.cpp
  ../ClientShared/DataModelSerialize.cpp
  ../ClientShared/SDLGameController.cpp
  ../ClientShared/CountersClient.cpp
  ../ClientBase/ReflectionMetadata.cpp
  ../ClientBase/RenderSettingsItem.cpp
  ../ClientBase/MachineConfiguration.cpp
  ../App/script/ScriptAnalyzer.cpp
  filewatcher/FileWatcher.cpp
)

if(WIN32)
  list(APPEND STUDIO_EXTRA_SOURCES
    filewatcher/FileWatcherWin32.cpp
    ../Win/DumpErrorUploader.cpp
    ../Win/ErrorUploader.cpp
    ../Win/LogManager.cpp
    ../Win/VersionInfo.cpp
    ../Win/VistaTools.cpp
  )
endif()

add_executable(RobloxStudio
  ${STUDIO_SOURCES}
  ${STUDIO_HEADERS}
  ${STUDIO_UIS}
  ${STUDIO_EXTRA_SOURCES}
)

target_compile_definitions(RobloxStudio PRIVATE RBX_STUDIO_BUILD _STUDIO_BUILD QT_ROBLOX_STUDIO)

if(UNIX)
  set_target_properties(RobloxStudio PROPERTIES COMPILE_FLAGS "-std=gnu++17 -fpermissive")
endif()

target_link_libraries(RobloxStudio
  roblox
  qtnribbon
  CSG
  Qt5::Core
  Qt5::Gui
  Qt5::Widgets
  Qt5::Network
  Qt5::Xml
  Qt5::OpenGL
  Qt5::Concurrent
  Qt5::PrintSupport
  Qt5::WebKit
  Qt5::WebKitWidgets
)

if(WIN32)
  target_link_libraries(RobloxStudio
    zlibstatic
    SDL2
    libcurl_a
    fmod_vc
    winhttp
    opengl32
    version
    dbghelp
    gdi32
    comdlg32
    oleaut32
    imm32
    winmm
    winspool
    ws2_32
    ole32
    user32
    advapi32
    msimg32
    shell32
    kernel32
    uuid
    wmvcore
    Secur32
    Wldap32
    wininet
    Normaliz
    Crypt32
  )
  if(MSVC)
    target_link_options(RobloxStudio PRIVATE /MANIFEST:NO)
  endif()
else()
  target_link_libraries(RobloxStudio
    CURL::libcurl
    OpenGL::GL
    OpenSSL::SSL
    OpenSSL::Crypto
    ZLIB::ZLIB
    ${SDL2_LIBRARIES}
    pthread
    dl
    X11
  )
endif()

add_custom_command(TARGET RobloxStudio POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/../ClientBase/ReflectionMetadata.xml"
    "${CMAKE_CURRENT_SOURCE_DIR}/RobloxStudioRibbon.xml"
    "${CMAKE_CURRENT_SOURCE_DIR}/RobloxStudioRibbonRelease.xml"
    "${CMAKE_CURRENT_SOURCE_DIR}/IntelleSenseMetadata.xml"
    "$<TARGET_FILE_DIR:RobloxStudio>"
)
