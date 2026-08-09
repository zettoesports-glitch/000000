cmake_minimum_required(VERSION 3.10)
project(ElionGameServer)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(ElionGameServer
    GameServerAdapter/Main.cpp
    GameServerAdapter/ElionGameServer.cpp
    GameServerAdapter/ElionUserManager.cpp
    GameServerAdapter/ElionJoinServerClient.cpp
    GameServerAdapter/ElionDataServerClient.cpp
    GameServerAdapter/ElionEventHook.cpp
    Protocol/ElionBlowfish.cpp
    Protocol/PacketParser.cpp
    Protocol/PacketTranslator.cpp
    Protocol/ElionResponseBuilder.cpp
)

target_include_directories(ElionGameServer PRIVATE
    ${CMAKE_SOURCE_DIR}/Protocol
    ${CMAKE_SOURCE_DIR}/GameServerAdapter
)

set_target_properties(ElionGameServer PROPERTIES WIN32_EXECUTABLE TRUE)

if(WIN32)
    target_link_libraries(ElionGameServer ws2_32)
endif()