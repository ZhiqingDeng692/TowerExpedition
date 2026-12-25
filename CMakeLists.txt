
#/****************************************************************************
# Copyright (c) 2013-2014 cocos2d-x.org
# Copyright (c) 2015-2017 Chukong Technologies Inc.
#
# http://www.cocos2d-x.org
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
# ****************************************************************************/

cmake_minimum_required(VERSION 3.12)

set(APP_NAME TowerExpedition)

project(${APP_NAME})

# Store Debug symbols in object files. This avoids MSVC's external PDB server,
# which can become version-mismatched after a Visual Studio toolset update.
if(MSVC)
    add_compile_options(/utf-8 $<$<CONFIG:Debug>:/Z7>)
endif()

if(XCODE)
    if(NOT DEFINED CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET)
        SET(CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET 8.0)
    endif()
endif()

if(NOT DEFINED BUILD_ENGINE_DONE)
    set(COCOS2DX_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cocos2d)
    set(CMAKE_MODULE_PATH ${COCOS2DX_ROOT_PATH}/cmake/Modules/)

    include(CocosBuildSet)
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos ${ENGINE_BINARY_PATH}/cocos/core)
endif()

# ==================================================
# 游戏源文件和头文件
# ==================================================

set(GAME_SOURCE)
set(GAME_HEADER)

# 游戏资源目录
set(GAME_RES_FOLDER
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources"
)

if(APPLE OR WINDOWS)
    cocos_mark_multi_resources(
        common_res_files
        RES_TO "Resources"
        FOLDERS ${GAME_RES_FOLDER}
    )
endif()

# ==================================================
# Cocos2d-x 默认入口文件
# ==================================================

list(APPEND GAME_SOURCE
    Classes/AppDelegate.cpp
    Classes/HelloWorldScene.cpp
)

list(APPEND GAME_HEADER
    Classes/AppDelegate.h
    Classes/HelloWorldScene.h
)

# ==================================================
# 自动收集四人开发模块的 C++ 源文件
# ==================================================

file(GLOB_RECURSE GAME_MODULE_SOURCE
    Classes/Core/*.cpp
    Classes/Content/*.cpp
    Classes/Adventure/*.cpp
    Classes/Network/*.cpp
    Classes/Scenes/*.cpp
    Classes/UI/*.cpp
    Classes/Common/*.cpp
)

# 自动收集四人开发模块的头文件
file(GLOB_RECURSE GAME_MODULE_HEADER
    Classes/Core/*.h
    Classes/Content/*.h
    Classes/Adventure/*.h
    Classes/Network/*.h
    Classes/Scenes/*.h
    Classes/UI/*.h
    Classes/Common/*.h
)

list(APPEND GAME_SOURCE ${GAME_MODULE_SOURCE})
list(APPEND GAME_HEADER ${GAME_MODULE_HEADER})

# Keep newly added scene entry points explicit for Windows generators whose
# CONFIGURE_DEPENDS glob cache may not refresh correctly under non-ASCII paths.
list(APPEND GAME_SOURCE Classes/Scenes/BattleResultScene.cpp)
list(APPEND GAME_HEADER Classes/Scenes/BattleResultScene.h)
list(APPEND GAME_SOURCE
    Classes/UI/BattleUI/BattleBoard.cpp
    Classes/Adventure/RunState.cpp
    Classes/Adventure/ChapterAdventure.cpp
    Classes/Adventure/MultiplayerRunCoordinator.cpp
    Classes/Network/AdventureActionCodec.cpp
    Classes/Network/AdventureProtocolHandler.cpp
    Classes/Network/AdventureSessionController.cpp
    Classes/Network/AdventureStateCodec.cpp
)
list(APPEND GAME_HEADER
    Classes/Adventure/RunState.h
    Classes/Adventure/ChapterAdventure.h
    Classes/Adventure/MultiplayerRunCoordinator.h
    Classes/Network/AdventureActionCodec.h
    Classes/Network/AdventureProtocolHandler.h
    Classes/Network/AdventureSessionController.h
    Classes/Network/AdventureStateCodec.h
)
list(REMOVE_DUPLICATES GAME_SOURCE)
list(REMOVE_DUPLICATES GAME_HEADER)

# ==================================================
# 不同平台的入口文件
# ==================================================

if(ANDROID)

    set(APP_NAME MyGame)

    list(APPEND GAME_SOURCE
        proj.android/app/jni/hellocpp/main.cpp
    )

elseif(LINUX)

    list(APPEND GAME_SOURCE
        proj.linux/main.cpp
    )

elseif(WINDOWS)

    list(APPEND GAME_HEADER
        proj.win32/main.h
        proj.win32/resource.h
    )

    list(APPEND GAME_SOURCE
        proj.win32/main.cpp
        proj.win32/game.rc
        ${common_res_files}
    )

elseif(APPLE)

    if(IOS)

        list(APPEND GAME_HEADER
            proj.ios_mac/ios/AppController.h
            proj.ios_mac/ios/RootViewController.h
        )

        set(APP_UI_RES
            proj.ios_mac/ios/LaunchScreen.storyboard
            proj.ios_mac/ios/LaunchScreenBackground.png
            proj.ios_mac/ios/Images.xcassets
        )

        list(APPEND GAME_SOURCE
            proj.ios_mac/ios/main.m
            proj.ios_mac/ios/AppController.mm
            proj.ios_mac/ios/RootViewController.mm
            proj.ios_mac/ios/Prefix.pch
            ${APP_UI_RES}
        )

    elseif(MACOSX)

        set(APP_UI_RES
            proj.ios_mac/mac/Icon.icns
            proj.ios_mac/mac/Info.plist
        )

        list(APPEND GAME_SOURCE
            proj.ios_mac/mac/main.cpp
            proj.ios_mac/mac/Prefix.pch
            ${APP_UI_RES}
        )

    endif()

    list(APPEND GAME_SOURCE ${common_res_files})

endif()

# ==================================================
# 创建游戏程序
# ==================================================

set(all_code_files
    ${GAME_HEADER}
    ${GAME_SOURCE}
)

if(NOT ANDROID)

    add_executable(${APP_NAME} ${all_code_files} "Classes/Common/BattleTypes.h" "Classes/Common/BattleConfig.h" "Classes/Common/BattleState.h" "Classes/Common/ActionResult.h" "Classes/Common/IBattleController.h" "Classes/Common/BattleEvents.h" "Classes/Common/IBattleContentProvider.h" "Classes/Common/EnemyIntent.h" "Classes/Common/IEnemyBehavior.h")

else()

    add_library(${APP_NAME} SHARED ${all_code_files})

    add_subdirectory(
        ${COCOS2DX_ROOT_PATH}/cocos/platform/android
        ${ENGINE_BINARY_PATH}/cocos/platform
    )

    target_link_libraries(
        ${APP_NAME}
        -Wl,--whole-archive cpp_android_spec -Wl,--no-whole-archive
    )

endif()

# ==================================================
# 链接 Cocos2d-x 引擎
# ==================================================

target_link_libraries(${APP_NAME} cocos2d)

target_include_directories(${APP_NAME}
    PRIVATE Classes
    PRIVATE ${COCOS2DX_ROOT_PATH}/cocos/audio/include/
)

target_compile_features(${APP_NAME} PRIVATE cxx_std_17)

# ==================================================
# 游戏资源和平台配置
# ==================================================

setup_cocos_app_config(${APP_NAME})

# ==================================================
# Lightweight network protocol tests
# ==================================================

include(CTest)

if(BUILD_TESTING)
    add_executable(NetworkProtocolTests
        Tests/Network/NetworkProtocolTests.cpp
        Classes/Network/NetworkManager.cpp
        Classes/Network/NetworkMessage.cpp
        Classes/Network/PacketCodec.cpp
        Classes/Network/TcpSocket.cpp
    )

    target_include_directories(NetworkProtocolTests
        PRIVATE Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/external
    )
    target_compile_features(NetworkProtocolTests PRIVATE cxx_std_17)

    if(WIN32)
        target_link_libraries(NetworkProtocolTests PRIVATE ws2_32)
    endif()

    add_test(NAME NetworkProtocolTests COMMAND NetworkProtocolTests)

    add_executable(RoomManagerTests
        Tests/Network/RoomManagerTests.cpp
        Classes/Network/RoomManager.cpp
        Classes/Network/RoomState.cpp
    )

    target_include_directories(RoomManagerTests PRIVATE Classes)
    target_compile_features(RoomManagerTests PRIVATE cxx_std_17)

    add_test(NAME RoomManagerTests COMMAND RoomManagerTests)

    add_executable(RoomProtocolHandlerTests
        Tests/Network/RoomProtocolHandlerTests.cpp
        Classes/Network/NetworkMessage.cpp
        Classes/Network/RoomManager.cpp
        Classes/Network/RoomProtocolHandler.cpp
        Classes/Network/RoomState.cpp
        Classes/Network/RoomStateCodec.cpp
    )

    target_include_directories(RoomProtocolHandlerTests
        PRIVATE Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/external
    )
    target_compile_features(RoomProtocolHandlerTests PRIVATE cxx_std_17)

    add_test(NAME RoomProtocolHandlerTests COMMAND RoomProtocolHandlerTests)

    add_executable(RoomSessionControllerTests
        Tests/Network/RoomSessionControllerTests.cpp
        Classes/Network/NetworkManager.cpp
        Classes/Network/NetworkMessage.cpp
        Classes/Network/PacketCodec.cpp
        Classes/Network/RoomManager.cpp
        Classes/Network/RoomProtocolHandler.cpp
        Classes/Network/RoomSessionController.cpp
        Classes/Network/RoomState.cpp
        Classes/Network/RoomStateCodec.cpp
        Classes/Network/TcpSocket.cpp
    )

    target_include_directories(RoomSessionControllerTests
        PRIVATE Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/external
    )
    target_compile_features(RoomSessionControllerTests PRIVATE cxx_std_17)

    if(WIN32)
        target_link_libraries(RoomSessionControllerTests PRIVATE ws2_32)
    endif()

    add_test(NAME RoomSessionControllerTests COMMAND RoomSessionControllerTests)

    add_executable(BattleProtocolTests
        Tests/Network/BattleProtocolTests.cpp
        Classes/Content/BanditBehavior.cpp
        Classes/Content/BanditLeaderBehavior.cpp
        Classes/Content/GameContentProvider.cpp
        Classes/Content/ExtraContent.cpp
        Classes/Content/PoisonArcherBehavior.cpp
        Classes/Core/BattleEngine.cpp
        Classes/Core/BattleEventManager.cpp
        Classes/Core/EffectResolver.cpp
        Classes/Core/TurnManager.cpp
        Classes/Network/BattleActionCodec.cpp
        Classes/Network/BattleProtocolHandler.cpp
        Classes/Network/BattleSnapshotStore.cpp
        Classes/Network/BattleStateCodec.cpp
        Classes/Network/NetworkMessage.cpp
    )

    target_include_directories(BattleProtocolTests
        PRIVATE Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/external
    )
    target_compile_features(BattleProtocolTests PRIVATE cxx_std_17)

    add_test(NAME BattleProtocolTests COMMAND BattleProtocolTests)

    add_executable(BattleSessionControllerTests
        Tests/Network/BattleSessionControllerTests.cpp
        Classes/Network/BattleActionCodec.cpp
        Classes/Network/BattleProtocolHandler.cpp
        Classes/Network/BattleSessionController.cpp
        Classes/Network/BattleSnapshotStore.cpp
        Classes/Network/BattleStateCodec.cpp
        Classes/Network/NetworkManager.cpp
        Classes/Network/NetworkMessage.cpp
        Classes/Network/PacketCodec.cpp
        Classes/Network/TcpSocket.cpp
    )

    target_include_directories(BattleSessionControllerTests
        PRIVATE Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/external
    )
    target_compile_features(BattleSessionControllerTests PRIVATE cxx_std_17)
    if(WIN32)
        target_link_libraries(BattleSessionControllerTests PRIVATE ws2_32)
    endif()

    add_test(NAME BattleSessionControllerTests COMMAND BattleSessionControllerTests)

    set(CHAPTER_TEST_SOURCES
        Classes/Adventure/ChapterAdventure.cpp
        Classes/Adventure/RunState.cpp
        Classes/Content/BanditBehavior.cpp
        Classes/Content/BanditLeaderBehavior.cpp
        Classes/Content/GameContentProvider.cpp
        Classes/Content/ExtraContent.cpp
        Classes/Content/PoisonArcherBehavior.cpp
        Classes/Core/BattleEngine.cpp
        Classes/Core/BattleEventManager.cpp
        Classes/Core/EffectResolver.cpp
        Classes/Core/TurnManager.cpp
    )
    add_executable(ChapterIntegrationTests Tests/Adventure/ChapterIntegrationTests.cpp ${CHAPTER_TEST_SOURCES})
    target_include_directories(ChapterIntegrationTests PRIVATE Classes)
    target_compile_features(ChapterIntegrationTests PRIVATE cxx_std_17)
    add_test(NAME ChapterIntegrationTests COMMAND ChapterIntegrationTests)

    add_executable(NetworkRunIntegrationTests
        Tests/Adventure/NetworkRunIntegrationTests.cpp
        ${CHAPTER_TEST_SOURCES}
        Classes/Adventure/MultiplayerRunCoordinator.cpp
        Classes/Network/AdventureActionCodec.cpp
        Classes/Network/AdventureProtocolHandler.cpp
        Classes/Network/AdventureStateCodec.cpp
        Classes/Network/NetworkMessage.cpp
    )
    target_include_directories(NetworkRunIntegrationTests
        PRIVATE Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/external
    )
    target_compile_features(NetworkRunIntegrationTests PRIVATE cxx_std_17)
    add_test(NAME NetworkRunIntegrationTests COMMAND NetworkRunIntegrationTests)
endif()

if(APPLE)

    set_target_properties(
        ${APP_NAME}
        PROPERTIES RESOURCE "${APP_UI_RES}"
    )

    if(MACOSX)

        set_xcode_property(
            ${APP_NAME}
            INFOPLIST_FILE
            "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/mac/Info.plist"
        )

    elseif(IOS)

        set_xcode_property(
            ${APP_NAME}
            INFOPLIST_FILE
            "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/ios/Info.plist"
        )

        set_xcode_property(
            ${APP_NAME}
            ASSETCATALOG_COMPILER_APPICON_NAME
            "AppIcon"
        )

    endif()

elseif(WINDOWS)

    cocos_copy_target_dll(${APP_NAME})

endif()

if(LINUX OR WINDOWS)

    cocos_get_resource_path(APP_RES_DIR ${APP_NAME})

    cocos_copy_target_res(
        ${APP_NAME}
        LINK_TO ${APP_RES_DIR}
        FOLDERS ${GAME_RES_FOLDER}
    )

endif()
