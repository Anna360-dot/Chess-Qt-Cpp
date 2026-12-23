cmake_minimum_required(VERSION 3.16)
project(CHESS LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(chess_core
    core/BoardState.cpp
    core/MoveGenerator.cpp
    core/AttackDetector.cpp
    core/MoveExecutor.cpp
    core/GameRules.cpp
    core/Game.cpp
    core/PositionKey.cpp
    core/ChessNotation.cpp
    core/ChessAI.cpp
    core/Puzzles.cpp
    core/ChessEducation.cpp
    core/ChessHistory.cpp
)
target_include_directories(chess_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)

add_executable(chess_tests tests/ChessEngineTests.cpp)
target_link_libraries(chess_tests PRIVATE chess_core)
enable_testing()
add_test(NAME chess_engine COMMAND chess_tests)

add_executable(chess_cli app/main_cli.cpp)
target_link_libraries(chess_cli PRIVATE chess_core)

# Shakhmati mijuky ev CLI-n ashxatum en aranc Qt-i.
# Online xaghi hamar petq en Qt Network, Widgets ev Concurrent modulnery.
find_package(Qt6 COMPONENTS Widgets Concurrent Network QUIET)
if(Qt6_FOUND)
    set(CHESS_QT Qt6)
else()
    find_package(Qt5 COMPONENTS Widgets Concurrent Network QUIET)
    if(Qt5_FOUND)
        set(CHESS_QT Qt5)
    endif()
endif()
if(CHESS_QT)
    add_executable(chess_qt
        app/main_qt.cpp
        app/ChessSquareButton.cpp
        app/GameOverBackdrop.cpp
        app/resources.qrc
        network/OnlineClient.cpp)
    set_target_properties(chess_qt PROPERTIES AUTORCC ON)
    target_include_directories(chess_qt PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/network)
    target_link_libraries(chess_qt PRIVATE chess_core
        ${CHESS_QT}::Widgets ${CHESS_QT}::Concurrent ${CHESS_QT}::Network)

    add_executable(chess_server server/main.cpp network/OnlineServer.cpp)
    target_include_directories(chess_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/network)
    target_link_libraries(chess_server PRIVATE chess_core ${CHESS_QT}::Network)

    add_executable(chess_network_tests tests/ChessNetworkTests.cpp
        network/OnlineServer.cpp network/OnlineClient.cpp)
    target_include_directories(chess_network_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/network)
    target_link_libraries(chess_network_tests PRIVATE chess_core ${CHESS_QT}::Network)
    add_test(NAME chess_network COMMAND chess_network_tests)
endif()

add_executable(chess_feature_tests tests/ChessFeatureTests.cpp)
target_link_libraries(chess_feature_tests PRIVATE chess_core)
add_test(NAME chess_features COMMAND chess_feature_tests)

add_executable(chess_library_tests tests/ChessLibraryTests.cpp)
target_link_libraries(chess_library_tests PRIVATE chess_core)
add_test(NAME chess_library COMMAND chess_library_tests)

# Bvandakutyan testery stugum en sksnakneri dasery ev patmakan partianeri gradarany.
add_executable(chess_content_tests tests/ChessContentTests.cpp)
target_link_libraries(chess_content_tests PRIVATE chess_core)
add_test(NAME chess_content COMMAND chess_content_tests)
