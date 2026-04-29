cmake_minimum_required(VERSION 3.20)
project(VulkanEngine LANGUAGES C CXX) 



set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "")


# Retrieve the SDK path from the OS environment
file(TO_CMAKE_PATH "$ENV{VULKAN_SDK}" CLEAN_VULKAN_SDK)
# Validate the path
if(NOT CLEAN_VULKAN_SDK)
    message(FATAL_ERROR "VULKAN_SDK environment variable not found.")
else()
    message(STATUS "Vulkan SDK found at: ${CLEAN_VULKAN_SDK}")
endif()

# Anchor the search to the SDK version
set(Vulkan_ROOT ${CLEAN_VULKAN_SDK})
find_package(Vulkan REQUIRED)


find_library(SHADERC_LIB 
    NAMES shaderc_combined
    PATHS "${CLEAN_VULKAN_SDK}/Lib"
    NO_DEFAULT_PATH
)

# Find the Vulkan Import Lib
find_library(VULKAN_LIB 
    NAMES vulkan-1
    PATHS "${CLEAN_VULKAN_SDK}/Lib"
    NO_DEFAULT_PATH
)


#-----------------
# SDL
#------------------
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)

set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE) 

set(CMAKE_MESSAGE_LOG_LEVEL WARNING)
add_subdirectory(vendor/SDL)
set(CMAKE_MESSAGE_LOG_LEVEL STATUS)



# Force all subsequent add_subdirectory calls to produce static libraries (.lib)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# -------------------------------------------------------------------
# FREETYPE (Vendor Build)
# -------------------------------------------------------------------
# Disable FreeType's own demos and extra utilities to keep build times fast
set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
add_subdirectory(vendor/freetype)
set(SKIP_INSTALL_ALL ON)

# We must MANUALLY set these variables because RmlUi calls find_package(Freetype)
# If these aren't set, RmlUi's script will fail the build immediately.
set(Freetype_FOUND TRUE CACHE BOOL "" FORCE)
set(FREETYPE_FOUND TRUE CACHE BOOL "" FORCE)
set(FREETYPE_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/freetype/include" CACHE PATH "" FORCE)
set(FREETYPE_LIBRARIES freetype CACHE STRING "" FORCE)

# Force RmlUi to stay in its own lane
set(RMLUI_INSTALL OFF CACHE BOOL "" FORCE)

# Map the internal 'freetype' target to the namespaced one RmlUi uses
if(TARGET freetype AND NOT TARGET Freetype::Freetype)
    add_library(Freetype::Freetype ALIAS freetype)
endif()

# -------------------------------------------------------------------
# RMLUI
# -------------------------------------------------------------------
# Force these off to keep the build minimal
set(RMLUI_SAMPLES OFF CACHE BOOL "" FORCE)
set(RMLUI_LOTTIE OFF CACHE BOOL "" FORCE) 
set(RMLUI_LUA_BINDINGS OFF CACHE BOOL "" FORCE)

# Add RmlUi - it will now see 'Freetype_FOUND' is true and skip the search
add_subdirectory(vendor/RmlUi)


# -------------------------------------------------------------------
# SPDLOG
# -------------------------------------------------------------------
set(SPDLOG_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(SPDLOG_COMPILED_LIB ON CACHE BOOL "" FORCE)
add_subdirectory(vendor/spdlog)


# -------------------------------------------------------------------
# FastGLTF
# -------------------------------------------------------------------
add_subdirectory(vendor/fastgltf)

# -------------------------------------------------------------------
# libjpeg-turbo
# -------------------------------------------------------------------
include(ExternalProject)

set(LIBJPEG_TURBO_INSTALL_DIR "${CMAKE_BINARY_DIR}/libjpeg-turbo-install")

ExternalProject_Add(libjpeg-turbo-ext
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/libjpeg-turbo"
    CMAKE_ARGS
        -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
        -DCMAKE_INSTALL_PREFIX=${LIBJPEG_TURBO_INSTALL_DIR}
        -DENABLE_SHARED=OFF
        -DENABLE_STATIC=ON
        -DWITH_TURBOJPEG=OFF
    BUILD_BYPRODUCTS
        "${LIBJPEG_TURBO_INSTALL_DIR}/lib/jpeg-static.lib"
)
file(MAKE_DIRECTORY "${LIBJPEG_TURBO_INSTALL_DIR}/include")
add_library(libjpeg-turbo-static STATIC IMPORTED GLOBAL)
add_dependencies(libjpeg-turbo-static libjpeg-turbo-ext)
set_target_properties(libjpeg-turbo-static PROPERTIES
    IMPORTED_LOCATION "${LIBJPEG_TURBO_INSTALL_DIR}/lib/jpeg-static.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${LIBJPEG_TURBO_INSTALL_DIR}/include"
)


# use avx2 for wuffs
set_source_files_properties(
    src/Implementation/WuffsHelper.c
    PROPERTIES COMPILE_FLAGS "/arch:AVX2"
)

set(LIB_FILES
    "vendor/volk/volk.c" 
)

# Automatically handled by script
set(SRC_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Animation/Animation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Animation/Animation.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Animation/AnimationTypes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset/AssetCommands.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset/AssetManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset/AssetManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset/AssetTypes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset/AssetTypes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset/GltfLoader.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset/GltfLoader.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset/GltfUtils.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset/ImageDecoder.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/DeviceContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/DeviceContext.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/PhysicsContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/PhysicsContext.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/PresentContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/PresentContext.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/RenderContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/RenderContext.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/SceneContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/SceneContext.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/UIContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/UIContext.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/UIRenderContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/UIRenderContext.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/UploadContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts/UploadContext.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Application.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Application.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/CachedMap.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Common.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/DirtyBitset.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/DirtyBitset.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/EntryPoint.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Log.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/MultiRingBuffer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Platform.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Platform.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/PoolAllocator.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/PoolArray.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/PooledResourceManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/PoolSpan.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/ResourceManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/RingBuffer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/SpanView.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/SpatialGrid.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/SpatialGrid3D.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/ThreadedExchange.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/ThreadPool.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Timer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Implementation/stb_impl.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Implementation/vma_impl.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Implementation/WuffsHelper.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Implementation/WuffsHelper.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Input/Input.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Input/Input.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/BoundingSphereManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/BoundingSphereManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/GeometryManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/HierarchyManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/HierarchyManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/MaterialManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/MaterialManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/PhysicsBodyManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/PhysicsBodyManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/PrimitiveManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/PrimitiveManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/SkinJointManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/SkinJointManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/SkinManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/TextureManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/TRSManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/TRSManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/UIGeometryManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers/UITextureManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Material/MaterialPBR.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Material/MaterialTexture.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Material/MaterialTypes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Material/MaterialUnlit.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Material/MaterialVariant.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Maths/Maths.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Maths/Maths.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Mesh/GeometryTypes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Mesh/VertexFull.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Mesh/VertexSimple.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Mesh/VertexTangents.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Physics/Physics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Physics/Physics.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Physics/PhysicsConstants.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Physics/PhysicsProfileTimer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Physics/PhysicsTypes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/BindlessResource.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/BindlessResource.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/Debug/AABBPushConstant.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/Debug/DebugRenderer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/Debug/DebugRenderer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/GpuTimer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/GPUTypes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/PipelineCommon.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/PipelineFlags.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderConstants.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/Renderer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RendererTypes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderFlags.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/DepthPreRenderPass.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/DepthPreRenderPass.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/MainRenderPass.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/MainRenderPass.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/RenderPass.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/RenderPass.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/SelectionRenderPass.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/SelectionRenderPass.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/ShadowRenderPass.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses/ShadowRenderPass.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderUtils.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderUtils.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/ShaderUtils.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/ShaderUtils.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Camera.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/AABBComponent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/AnimationComponent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/ComponentInspector.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/ComponentRegistry.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/EntityFlagsComponent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/ModelInstanceComponent.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/ModelInstanceComponent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/NameComponent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/PendingComponent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/PhysicsComponent.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/PhysicsComponent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/TransformComponent.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components/TransformComponent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Entity.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Entity.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/ObjectHeader.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Scene.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Scene.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/SceneObject.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/DocumentManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/DocumentManager.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/Elements/ElementRegistry.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/Elements/LiveTextureElement.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/Elements/SliderElement.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/EntityViewer/EntityViewerModel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/EntityViewer/EntityViewerModel.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/EntityViewer/EntityViewerTypes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/PerformanceViewer/PerformanceViewerModel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/PerformanceViewer/PerformanceViewerModel.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/RmlFileInterface.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/RmlFileInterface.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/RmlRenderInterface.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/RmlRenderInterface.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/RmlSystemInterface.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/RmlSystemInterface.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/UI.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/UI.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/UIInputUtils.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/UIListeners.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/UIListeners.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/UIWindowData.h"
)

# add_executable(${PROJECT_NAME}
#     ${SRC_FILES}
#     ${LIB_FILES}
# )



set(LIB_FOLDERS
    "${Vulkan_INCLUDE_DIRS}"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/volk"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/VMA/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/glm"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/RmlUi/Include"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/freetype/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/stb"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/entt"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/wuffs" 
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/libjpeg-turbo"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/SDL/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/spdlog/include"
)

# Automatically handled by script
set(SRC_FOLDERS
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Animation"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Asset"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Contexts"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Implementation"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Input"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Managers"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Material"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Maths"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Mesh"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Physics"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/Debug"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/RenderPasses"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/Components"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/Elements"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/EntityViewer"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/UI/PerformanceViewer"
)


 # Change add_executable to add_library
 add_library(${PROJECT_NAME} STATIC
    ${SRC_FILES}
    ${LIB_FILES}
)
# include folders so that  include "path/to/header.h" can just be include "header.h"
target_include_directories(${PROJECT_NAME} PUBLIC
    ${SRC_FOLDERS}
    ${LIB_FOLDERS}
) 

# Linking
target_link_libraries(${PROJECT_NAME} PUBLIC  
    SDL3::SDL3-static
    ${SHADERC_LIB}
    rmlui_core 
    spdlog::spdlog 
    fastgltf
    libjpeg-turbo-static
)

set(ENGINE_COMPILE_DEFS
    VK_NO_PROTOTYPES
    VMA_STATIC_VULKAN_FUNCTIONS=0
    VMA_DYNAMIC_VULKAN_FUNCTIONS=1
    GLM_ENABLE_EXPERIMENTAL
    GLM_FORCE_RADIANS
    GLM_FORCE_DEPTH_ZERO_TO_ONE
    SPDLOG_COMPILED_LIB
    FMT_UNICODE=0
)

target_compile_definitions(${PROJECT_NAME} PUBLIC ${ENGINE_COMPILE_DEFS})  

# internal defs
target_compile_definitions(${PROJECT_NAME} PRIVATE ENGINE_BUILD)



if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE 
    /GL
    )
    target_link_options(${PROJECT_NAME} PRIVATE /LTCG)  
endif()



if(WIN32)
    set(ENGINE_SYSTEM_LIBS "winmm;setupapi;cfgmgr32;version;imm32")
else()
    set(ENGINE_SYSTEM_LIBS "")
endif()


# Write out all the src folder paths to a cmake so that other projects can  do the same thing
# also pass on public engine compile defs and other libs
file(WRITE "${CMAKE_CURRENT_SOURCE_DIR}/EngineIncludes.cmake"
    "set(VULKAN_ENGINE_INCLUDE_DIRS \"${SRC_FOLDERS};${LIB_FOLDERS}\")\n"
    "set(VULKAN_ENGINE_COMPILE_DEFS \"${ENGINE_COMPILE_DEFS}\")\n"
    "set(VULKAN_ENGINE_LIB \"${CMAKE_CURRENT_SOURCE_DIR}/build/VulkanEngineSDK.lib\")\n"
    "set(VULKAN_ENGINE_SYSTEM_LIBS \"${ENGINE_SYSTEM_LIBS}\")\n"
)


add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND lib.exe /OUT:${CMAKE_CURRENT_SOURCE_DIR}/build/VulkanEngineSDK.lib
        "$<TARGET_FILE:${PROJECT_NAME}>"
        "$<TARGET_FILE:SDL3-static>"
        "$<TARGET_FILE:rmlui_core>"
        "$<TARGET_FILE:spdlog>"
        "$<TARGET_FILE:fastgltf>"
        "$<TARGET_FILE:freetype>"
        "${CLEAN_VULKAN_SDK}/Lib/shaderc_combined.lib"
        "${LIBJPEG_TURBO_INSTALL_DIR}/lib/jpeg-static.lib"
    COMMENT "Merging all libs into VulkanEngineSDK.lib"
    VERBATIM
)

