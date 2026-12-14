include_directories(
  .
  gSOAP
  gSOAP/generated
  ../Base/include
  ../App/include
  ../App/script
  ../App/Luau/VM/include
  ../App/Luau/Compiler/include
  ../Network
  ../Network/include
  ../Network/raknet/Source
  ../Rendering
  ../Rendering/AppDraw/include
  ../Rendering/GfxBase/include
  ../Rendering/RbxG3D/include
  ../Rendering/g3d/include
  ../Rendering/g3d
  ../Rendering/g3d/png
  ../Log/include
  ../ClientShared
  ../App.BulletPhysics
  ../Win
)

set(RCC_SOURCES
  RCCService.cpp
  RCCServiceSoapServiceImpl.cpp
  DummyWindow.cpp
  OperationalSecurity.cpp
  ThumbnailGenerator.cpp
  ../App/script/LuaVMServer.cpp
  ../ClientShared/DataModelSerialize.cpp
  ../ClientShared/RobloxServicesTools.cpp
  ../ClientShared/CountersClient.cpp
  gSOAP/stdsoap2.cpp
  gSOAP/generated/soapC.cpp
  gSOAP/generated/soapRCCServiceSoapService.cpp
)

if(WIN32)
  list(APPEND RCC_SOURCES
    ../Win/DumpErrorUploader.cpp
    ../Win/ErrorUploader.cpp
    ../Win/LogManager.cpp
    ../Win/Tracer.cpp
    ../Win/VersionInfo.cpp
    ../Win/VistaTools.cpp
  )
endif()

add_executable(RCCService ${RCC_SOURCES})

set_source_files_properties(gSOAP/stdsoap2.cpp PROPERTIES COMPILE_FLAGS "-DWITH_NONAMESPACES")
target_compile_definitions(RCCService PRIVATE RBX_RCC_SECURITY)

if(WIN32)
  target_link_libraries(RCCService
    roblox
    zlibstatic
    libcurl_a
    fmod_vc
    winhttp
    opengl32
    version
    dbghelp
    secur32
    wldap32
    wininet
    normaliz
    crypt32
  )
else()
  target_compile_options(RCCService PRIVATE -fpermissive)
  target_link_libraries(RCCService
    roblox
    CURL::libcurl
    OpenGL::GL
    OpenSSL::SSL
    OpenSSL::Crypto
    ZLIB::ZLIB
    ${SDL2_LIBRARIES}
    pthread
    dl
  )
endif()
