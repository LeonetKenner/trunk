cmake_minimum_required(VERSION 3.10)
if(POLICY CMP0091)
  cmake_policy(SET CMP0091 NEW)
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "" FORCE)

project(roblox C CXX ASM)

list(APPEND CMAKE_PREFIX_PATH "${CONTRIB_PATH}")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake/Modules")

# Set the CONTRIB_PATH from ENV (required for Windows/Android/Apple contribs, optional on native Linux).
if(WIN32 OR ANDROID OR APPLE)
  if(NOT CONTRIB_PATH)
    file(TO_CMAKE_PATH "$ENV{CONTRIB_PATH}" CONTRIB_PATH)
  endif()
  if(NOT CONTRIB_PATH AND NOT UNIX)
    message(STATUS "CONTRIB_PATH not set; assuming system/SDK libraries are on default search paths")
  elseif(CONTRIB_PATH)
    file(TO_CMAKE_PATH "${CONTRIB_PATH}" CONTRIB_PATH)
    list(APPEND CMAKE_PREFIX_PATH "${CONTRIB_PATH}")
    message(STATUS "CONTRIB_PATH=${CONTRIB_PATH}")
  endif()
endif()

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Release" CACHE STRING "" FORCE)
endif()
string(TOLOWER ${CMAKE_BUILD_TYPE} RBX_BUILD_TYPE)

if(ANDROID)
  message(STATUS "ANDROID_TOOLCHAIN_NAME=${ANDROID_TOOLCHAIN_NAME}")
  message(STATUS "ANDROID_STL=${ANDROID_STL}")
  message(STATUS "ANDROID_ABI=${ANDROID_ABI}")
  message(STATUS "ANDROID_NATIVE_API_LEVEL=${ANDROID_NATIVE_API_LEVEL}")
  message(STATUS "ANDROID_SYSROOT=${ANDROID_SYSROOT}")
  message(STATUS "ANDROID_EXCEPTIONS=${ANDROID_EXCEPTIONS}")
  message(STATUS "ANDROID_RTTI=${ANDROID_RTTI}")
  message(STATUS "ANDROID_NDK_HOST_X64=${ANDROID_NDK_HOST_X64}")
endif()

if(UNIX AND NOT RBX_STL_INCLUDE_DIRS)
  if(NOT ANDROID AND NOT APPLE)
    set(RBX_STL_INCLUDE_DIRS "/usr/include/c++")
  else()
    message(FATAL_ERROR "RBX_STL_INCLUDE_DIRS must be set to stdlib directories.")
  endif()
endif()

# Include any modules we'll need.
include(ListFilter)
include(IncludeProjectFiles)
include(Boost)
include(FMOD)
include(SSL)
include(SDL2)

if(WIN32)
  add_definitions(-DWIN32 -D_CRT_SECURE_NO_WARNINGS -D_SECURE_SCL=0 -DBOOST_THREAD_BUILD_LIB -DBOOST_ALL_NO_LIB -DCURL_STATICLIB -DWINVER=0x0601 -D_WIN32_WINNT=0x0601 -D_HAS_AUTO_PTR_ETC=1 -D_SILENCE_ALL_CXX17_DEPRECATION_WARNINGS -D_ENFORCE_MATCHING_ALLOCATORS=0)
  if(MSVC)
    set(CMAKE_NO_SYSTEM_FROM_IMPORTED ON)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/permissive>)
    string(REPLACE "/Zi" "/Z7" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/Zi" "/Z7" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    string(REPLACE "/MDd" "/MTd" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/MDd" "/MTd" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    string(REPLACE "/MD" "/MT" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
    string(REPLACE "/MD" "/MT" CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}" CACHE STRING "" FORCE)
    set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}" CACHE STRING "" FORCE)
    set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}" CACHE STRING "" FORCE)
  endif()
endif()

if(NOT RBX_SETTINGS_INITIALIZED)
  if(WIN32)
    if(DEFINED ENV{DXSDK_DIR})
      file(TO_CMAKE_PATH "$ENV{DXSDK_DIR}" DXSDK_DIR)
      include_directories("${DXSDK_DIR}/Include")
      link_directories("${DXSDK_DIR}/Lib/x86")
    endif()
  elseif(UNIX)
    if(ANDROID OR APPLE)
      set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fvisibility=hidden" CACHE STRING "" FORCE)
      set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fvisibility=hidden" CACHE STRING "" FORCE)
    endif()

    if(ANDROID)
      set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -mfloat-abi=softfp -MMD -MP -g" CACHE STRING "" FORCE)
      set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mfloat-abi=softfp -MMD -MP -g" CACHE STRING "" FORCE)
    endif()

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wno-unknown-pragmas -Wno-unused-variable -Wno-unused-local-typedefs -Wno-main" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-reorder -Wno-unused-local-typedefs" CACHE STRING "" FORCE)

    if(NOT ANDROID AND NOT APPLE)
      set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=gnu++17 -fPIC -DRBX_PLATFORM_LINUX=1 -Wno-deprecated-declarations" CACHE STRING "" FORCE)
      set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fPIC" CACHE STRING "" FORCE)
    else()
      set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=gnu++11" CACHE STRING "" FORCE)
    endif()
  endif()

  set(RBX_SETTINGS_INITIALIZED TRUE CACHE INTERNAL "" FORCE)
endif()

if(${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
  set(APPLE ON)
  if(${CMAKE_SYSTEM_PROCESSOR} MATCHES "arm")
    set(APPLE_IOS ON)
  endif()
endif()

if(UNIX)
  include_project_files(SystemHeaders "${CMAKE_SYSROOT}/usr/include/*.h;${RBX_STL_INCLUDE_DIRS}")
endif()

if(UNIX AND NOT ANDROID AND NOT APPLE)
  find_package(Boost REQUIRED)
  find_package(CURL REQUIRED)
  find_package(OpenGL REQUIRED)
  find_package(ZLIB REQUIRED)
  find_package(PNG REQUIRED)
else()
  add_subdirectory(boostlibs)
endif()

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/App/Luau/VM/include)
include(${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/CMakeLists.txt)
add_subdirectory(ClientShared)
add_subdirectory(Base)
add_subdirectory(Log)
add_subdirectory(Rendering)
add_subdirectory(Network)
add_subdirectory(App)
if(ANDROID)
  add_subdirectory(Android)
endif()
add_subdirectory(App.BulletPhysics)
add_subdirectory(CSG)

# Configure platform's external dependencies.
if(UNIX AND (ANDROID OR APPLE))
  if(ANDROID)
    include(Curl)
    include_project_files(curl "${CURL_ROOT}/include/*.h")
    set(DEPENDENCIES "${DEPENDENCIES} \"${CURL_ROOT}/lib/libcurl.a\"")
    set(DEPENDENCIES "${DEPENDENCIES} \"${SSL_ROOT}/lib/libssl.a\"")
    set(DEPENDENCIES "${DEPENDENCIES} \"${SSL_ROOT}/lib/libcrypto.a\"")

    include(Breakpad)
    set(DEPENDENCIES "${DEPENDENCIES} \"${BREAKPAD_LIB_ROOT}/libbreakpad_client.a\"")

    set(DEPENDENCIES "${DEPENDENCIES} -landroid -lGLESv2 -lEGL -llog")
  else()
    set(DEPENDENCIES "${DEPENDENCIES} -lGLESv2")
  endif()

  if(RBX_BUILD_TYPE MATCHES "release")
    set(DEPENDENCIES "${DEPENDENCIES} -lfmod")
  else()
    set(DEPENDENCIES "${DEPENDENCIES} -lfmodL")
  endif()
  set(DEPENDENCIES "${DEPENDENCIES} -lz")
endif()

if(ANDROID)
  add_library(roblox SHARED
    $<TARGET_OBJECTS:boost>
    $<TARGET_OBJECTS:Base>
    $<TARGET_OBJECTS:Log>
    $<TARGET_OBJECTS:App>
    $<TARGET_OBJECTS:Network>
    $<TARGET_OBJECTS:G3D>
    $<TARGET_OBJECTS:AppDraw>
    $<TARGET_OBJECTS:RbxG3D>
    $<TARGET_OBJECTS:GfxBase>
    $<TARGET_OBJECTS:GfxCore>
    $<TARGET_OBJECTS:GfxRender>
    $<TARGET_OBJECTS:Android>
    $<TARGET_OBJECTS:App.BulletPhysics>)
elseif(WIN32)
  add_library(roblox STATIC
    $<TARGET_OBJECTS:boost>
    $<TARGET_OBJECTS:Base>
    $<TARGET_OBJECTS:Log>
    $<TARGET_OBJECTS:App>
    $<TARGET_OBJECTS:Network>
    $<TARGET_OBJECTS:G3D>
    $<TARGET_OBJECTS:AppDraw>
    $<TARGET_OBJECTS:RbxG3D>
    $<TARGET_OBJECTS:GfxBase>
    $<TARGET_OBJECTS:GfxCore>
    $<TARGET_OBJECTS:GfxRender>
    $<TARGET_OBJECTS:App.BulletPhysics>)
else()
  add_library(roblox SHARED
    $<TARGET_OBJECTS:Base>
    $<TARGET_OBJECTS:Log>
    $<TARGET_OBJECTS:App>
    $<TARGET_OBJECTS:Network>
    $<TARGET_OBJECTS:G3D>
    $<TARGET_OBJECTS:AppDraw>
    $<TARGET_OBJECTS:RbxG3D>
    $<TARGET_OBJECTS:GfxBase>
    $<TARGET_OBJECTS:GfxCore>
    $<TARGET_OBJECTS:GfxRender>
    $<TARGET_OBJECTS:App.BulletPhysics>)
endif()
set_target_properties(roblox PROPERTIES LINKER_LANGUAGE CXX)

if(UNIX)
  set(RBX_LINKER_DEPENDENCY_FLAGS "-Wl,--no-whole-archive,--no-gc-sections")
endif()

if(UNIX AND NOT ANDROID AND NOT APPLE)
  target_link_libraries(roblox
    Luau.VM
    Luau.Compiler
    Luau.Ast
    Luau.Common
    CURL::libcurl
    OpenGL::GL
    OpenSSL::SSL
    OpenSSL::Crypto
    ZLIB::ZLIB
    PNG::PNG
    ${SDL2_LIBRARIES}
    pthread
    dl)
elseif(WIN32)
  target_link_libraries(roblox
    Luau.VM
    Luau.Compiler
    Luau.Ast
    Luau.Common
    ws2_32
    winmm
    wininet
    crypt32
    secur32
    wldap32
    normaliz)
else()
  string(STRIP "${DEPENDENCIES}" deps_strip_str)
  target_link_libraries(roblox
    ${RBX_LINKER_DEPENDENCY_FLAGS} ${deps_strip_str} Luau.VM Luau.Compiler Luau.Ast Luau.Common)
endif()

option(BUILD_STUDIO "Build RobloxStudio and QTitanRibbon" ON)

if(WIN32)
  add_subdirectory(CoreScriptConverter2)
  add_subdirectory(RCCService)
  add_subdirectory(WindowsClient)
  if(BUILD_STUDIO)
    add_subdirectory(QTitanRibbon)
    add_subdirectory(RobloxStudio)
  endif()
elseif(UNIX AND NOT ANDROID AND NOT APPLE)
  add_subdirectory(CoreScriptConverter2)
  add_subdirectory(RCCService)
  if(BUILD_STUDIO)
    add_subdirectory(QTitanRibbon)
    add_subdirectory(RobloxStudio)
  endif()
endif()
