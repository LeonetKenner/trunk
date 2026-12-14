include_directories(
  include
  sgCore
  ../ClientBase
  ../Win
  ../Base/include
  ../Network
  ../Network/include
  ../Log/include
  ../Rendering/g3d/include
  ../Rendering/RbxG3D/include
  ../App/include
)

add_library(CSG STATIC
  CSGKernel.cpp
)

if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sgCore/sgCore.lib")
  target_link_libraries(CSG PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/sgCore/sgCore.lib")
endif()
