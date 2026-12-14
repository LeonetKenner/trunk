include(VMProtect)

include_directories(
  .
  ../ClientBase
  ../Win
  ../App.BulletPhysics
  ../App/include
  ../App/script
  ../App/Luau/VM/include
  ../Base/include
  ../Network
  ../Network/include
  ../Log/include
  ../Rendering/GfxBase/include
  ../Rendering/GfxCore/include
  ../Rendering/AppDraw/include
  ../Rendering/g3d/include
  ../Rendering/RbxG3D/include
  ../ClientShared
)

file(GLOB CLIENT_SOURCES "*.cpp")
file(GLOB CLIENT_HEADERS "*.h")

add_executable(WindowsClient WIN32
  ${CLIENT_SOURCES}
  ${CLIENT_HEADERS}
  ../App/script/LuaVMClient.cpp
  ../ClientShared/SDLGameController.cpp
  ../ClientShared/DataModelEmptySerialize.cpp
  ../ClientBase/MachineConfiguration.cpp
  ../ClientBase/ReflectionMetadata.cpp
  ../ClientBase/RenderSettingsItem.cpp
  ../Win/AuthenticationMarshallar.cpp
  ../Win/DumpErrorUploader.cpp
  ../Win/ErrorUploader.cpp
  ../Win/LogManager.cpp
  ../Win/Tracer.cpp
  ../Win/UserInputUtil.cpp
  ../Win/VersionInfo.cpp
  ../Win/VistaTools.cpp
)

target_link_libraries(WindowsClient
  roblox
  zlibstatic
  SDL2
  sensapi
  wmvcore
  Urlmon
  libcurl_a
  fmod_vc
  winhttp
  opengl32
  version
  dbghelp
  Secur32
  Wldap32
  wininet
  Normaliz
  Crypt32
)
