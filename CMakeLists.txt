cmake_minimum_required(VERSION 3.15)

set(QT_MIN_VERSION "6.7.0")

project(POKERTH)

# Disable vcpkg applocal deployment for cross-compilation
if(CMAKE_CROSSCOMPILING)
    set(VCPKG_APPLOCAL_DEPS OFF CACHE BOOL "" FORCE)
    set(X_VCPKG_APPLOCAL_DEPS_INSTALL OFF CACHE BOOL "" FORCE)
endif()

option(CMAKE_AUTORCC "" ON)
option(CMAKE_AUTOUIC "" ON)
option(CMAKE_AUTOMOC "" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")

list(APPEND CMAKE_AUTOUIC_SEARCH_PATHS "uics/")
list(APPEND CMAKE_AUTOUIC_SEARCH_PATHS "src/gui/qt")
list(APPEND CMAKE_AUTOUIC_SEARCH_PATHS "src/gui/qt/gui_800x480")

if(GUI_800_480)
    add_definitions(-DGUI_800x480)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FindBoost)
include(FindProtobuf)
 
find_package(Boost REQUIRED COMPONENTS iostreams random thread program_options)
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)

if(ANDROID)
    set(Protobuf_USE_STATIC_LIBS ON)
    set(protobuf_MODULE_COMPATIBLE ON)
    # Force Protobuf to use emulated TLS instead of native TLS
    add_compile_options(-femulated-tls)  # WICHTIG: Emuliere TLS für Android
endif()

# vcpkg uses CONFIG mode for all platforms
if(DEFINED VCPKG_TOOLCHAIN OR DEFINED CMAKE_TOOLCHAIN_FILE)
    find_package(Protobuf CONFIG REQUIRED)
else()
    find_package(Protobuf REQUIRED)
endif()

if(ANDROID)
    # Find abseil and utf8_range (required for protobuf >= 5.27)
    find_package(absl CONFIG REQUIRED)
    find_package(utf8_range CONFIG REQUIRED)
endif()

# Stelle sicher, dass das Ausgabeverzeichnis existiert
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/src/third_party/protobuf)

protobuf_generate_cpp(PROTOBUF_GEN_SRC PROTOBUF_GEN_HDRS
    chatcleaner.proto pokerth.proto
    PROTOC_OUT_DIR  ${CMAKE_SOURCE_DIR}/src/third_party/protobuf)

# Füge die generierten Dateien zur Quellenliste hinzu
list(APPEND POKERTH_LIB_SRC ${PROTOBUF_GEN_SRC})

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core Sql Xml WebSockets Widgets Svg Network)
find_package(Qt6 ${QT_MIN_VERSION} COMPONENTS Qml Quick QuickControls2 LinguistTools Multimedia)

# POKERTH.lib

set(POKERTH_LIB_SRC 
    src/engine/game.cpp 
    src/playerdata.cpp 
    src/config/configfile.cpp 
    src/engine/boardinterface.cpp 
    src/engine/enginefactory.cpp 
    src/engine/handinterface.cpp 
    src/engine/playerinterface.cpp 
    src/engine/berointerface.cpp 
    src/gui/guiinterface.cpp 
    src/core/thread.cpp 
    src/core/crypthelper.cpp 
    src/core/avatarmanager.cpp 
    src/core/pokerthexception.cpp 
    src/engine/local_engine/cardsvalue.cpp 
    src/engine/local_engine/localboard.cpp 
    src/engine/local_engine/localenginefactory.cpp 
    src/engine/local_engine/localhand.cpp 
    src/engine/local_engine/localplayer.cpp 
    src/engine/local_engine/localberopreflop.cpp 
    src/engine/local_engine/localberoflop.cpp 
    src/engine/local_engine/localberoturn.cpp 
    src/engine/local_engine/localberoriver.cpp 
    src/engine/local_engine/localberopostriver.cpp 
    src/engine/local_engine/localbero.cpp 
    src/engine/local_engine/localexception.cpp 
    src/engine/local_engine/arraydata.cpp 
    src/engine/log.cpp 
    src/engine/network_engine/clientboard.cpp 
    src/engine/network_engine/clientenginefactory.cpp 
    src/engine/network_engine/clienthand.cpp 
    src/engine/network_engine/clientplayer.cpp 
    src/engine/network_engine/clientbero.cpp 
    src/net/chatcleanermanager.cpp 
    src/net/chatcleanercallback.cpp 
    src/net/clientcallback.cpp 
    src/net/clientcontext.cpp 
    src/net/clientstate.cpp 
    src/net/clientthread.cpp 
    src/net/downloadhelper.cpp 
    src/net/downloaderthread.cpp 
    src/net/netpacket.cpp 
    src/net/netpacketvalidator.cpp 
    src/net/senderhelper.cpp 
    src/net/sendercallback.cpp 
    src/net/servercallback.cpp 
    src/net/sessiondata.cpp 
    src/net/sessiondatacallback.cpp 
    src/net/sessionmanager.cpp 
    src/net/socket_startup.cpp 
    src/net/clientexception.cpp 
    src/net/netcontext.cpp 
    src/net/netexception.cpp 
    src/net/transferhelper.cpp 
    src/net/uploaderthread.cpp 
    src/net/uploadhelper.cpp 
    src/net/sendbuffer.cpp 
    src/net/asiosendbuffer.cpp 
    src/net/websendbuffer.cpp 
    src/net/receivebuffer.cpp 
    src/net/asioreceivebuffer.cpp 
    src/net/webreceivebuffer.cpp 
    src/net/uploadcallback.cpp
    src/gui/generic/serverguiwrapper.cpp 
    src/gui/qttoolsinterface.cpp)

if(ANDROID)
    list(APPEND POKERTH_LIB_SRC "src/engine/local_engine/tools_android.cpp")
else()
    list(APPEND POKERTH_LIB_SRC "src/engine/local_engine/tools.cpp")
endif()

add_library(pokerth_lib STATIC ${POKERTH_LIB_SRC})

# Füge Include-Pfad für generierte Protobuf-Header hinzu
target_include_directories(pokerth_lib PRIVATE "${CMAKE_SOURCE_DIR}/src/third_party/protobuf")
target_include_directories(pokerth_lib PRIVATE "${Boost_INCLUDE_DIRS}")
target_include_directories(pokerth_lib PUBLIC
    src
    src/engine src/engine/local_engine 
    src/engine/network_engine
    src/gui 
    src/gui/qt 
    src/gui/qt/qttools 
    src/gui/qt/gametable
    src/net
    src/config
    src/core
    src/third_party/websocketpp)

target_link_libraries(pokerth_lib PUBLIC "${Boost_LIBRARIES}")
target_link_libraries(pokerth_lib PUBLIC "${OPENSSL_LIBRARIES}")
target_link_libraries(pokerth_lib PUBLIC CURL::libcurl)
target_link_libraries(pokerth_lib PUBLIC pokerth_protocol)
target_link_libraries(pokerth_lib PRIVATE Qt6::Xml Qt6::Sql)
target_compile_options(pokerth_lib PUBLIC -fexceptions -frtti -Wno-stringop-overflow)
target_compile_definitions(pokerth_lib PUBLIC ENABLE_IPV6 HAVE_OPENSSL)


# POKERTH.dbofficial

file(GLOB POKERTH_DBOFFICIAL_SRC src/dbofficial/*.cpp)

add_library(pokerth_dbofficial "${POKERTH_DBOFFICIAL_SRC}")

# Use Qt6::Sql instead of mysql++ (compat header in src/dbofficial)
target_include_directories(pokerth_dbofficial PRIVATE "${Boost_INCLUDE_DIRS}")
target_include_directories(pokerth_dbofficial PUBLIC src/)
target_link_libraries(pokerth_dbofficial PRIVATE Qt6::Sql)

# POKERTH.db

file(GLOB POKERTH_DB_SRC src/db/common/*.cpp)

add_library(pokerth_db "${POKERTH_DB_SRC}")

target_include_directories(pokerth_db PRIVATE "${Boost_INCLUDE_DIRS}")
target_include_directories(pokerth_db PUBLIC src/)


# POKERTH.protocol

add_library(pokerth_protocol STATIC ${PROTOBUF_GEN_SRC})

message(STATUS "Protobuf include dir: ${Protobuf_INCLUDE_DIR}")

target_include_directories(pokerth_protocol PRIVATE "${Protobuf_INCLUDE_DIR}")
target_include_directories(pokerth_protocol PUBLIC "src/third_party/protobuf")

target_link_libraries(pokerth_protocol PUBLIC "${Protobuf_LIBRARIES}")

if(ANDROID)
    target_compile_definitions(pokerth_protocol PUBLIC PROTOBUF_USE_DLLS)
    # Link abseil and utf8_range libraries (required by protobuf >= 5.27)
    target_link_libraries(pokerth_protocol PUBLIC 
        absl::base
        absl::log_internal_message
        absl::log_internal_check_op
        absl::strings
        absl::cord
        absl::status
        absl::statusor
        absl::hash
        absl::flat_hash_map
        absl::raw_hash_set
        utf8_range::utf8_range
        utf8_range::utf8_validity
    )
elseif(APPLE)
    # macOS: protobuf (from vcpkg/aqt) may require abseil and utf8_range symbols
    find_package(absl CONFIG REQUIRED)
    find_package(utf8_range CONFIG REQUIRED)
    target_link_libraries(pokerth_protocol PUBLIC 
        absl::base
        absl::log_internal_message
        absl::log_internal_check_op
        absl::strings
        absl::cord
        absl::status
        absl::statusor
        absl::hash
        absl::flat_hash_map
        absl::raw_hash_set
        utf8_range::utf8_range
        utf8_range::utf8_validity
    )
elseif(WIN32)
    # Für Windows: Verlinke nur die Abseil-Bibliotheken ohne PROTOBUF_USE_DLLS
    target_link_libraries(pokerth_protocol PUBLIC 
        absl::base
        absl::log_internal_message
        absl::log_internal_check_op
        absl::strings
        absl::cord
        absl::status
        absl::statusor
        absl::hash
        absl::flat_hash_map
        absl::raw_hash_set
        utf8_range::utf8_range
        utf8_range::utf8_validity
    )
endif()

set_property(SOURCE src/third_party/protobuf/chatcleaner.pb.cc PROPERTY SKIP_AUTOGEN ON)
set_property(SOURCE src/third_party/protobuf/chatcleaner.pb.h PROPERTY SKIP_AUTOGEN ON)
set_property(SOURCE src/third_party/protobuf/pokerth.pb.cc PROPERTY SKIP_AUTOGEN ON)
set_property(SOURCE src/third_party/protobuf/pokerth.pb.h PROPERTY SKIP_AUTOGEN ON)

# Test: calcMyOdds() turn-case river card enumeration bias
enable_testing()
add_executable(pokerth_test_calc_odds_turn_bias test_calc_odds_turn_bias.cpp)
target_compile_options(pokerth_test_calc_odds_turn_bias PRIVATE -Wall -Wextra)
add_test(NAME calc_odds_turn_bias COMMAND pokerth_test_calc_odds_turn_bias)

# Test: LocalBoard::distributePot() fallback side-pot level distribution
add_executable(pokerth_test_distribute_pot_fallback test_distribute_pot_fallback.cpp)
target_compile_options(pokerth_test_distribute_pot_fallback PRIVATE -Wall -Wextra)
add_test(NAME distribute_pot_fallback COMMAND pokerth_test_distribute_pot_fallback)

# Test: LocalBoard::distributePot() regression (main/side pots, fallback, carry-over, split)
add_executable(pokerth_test_distribute_regression test_distribute_regression.cpp)
target_compile_options(pokerth_test_distribute_regression PRIVATE -Wall -Wextra)
add_test(NAME distribute_regression COMMAND pokerth_test_distribute_regression)

# Test: LocalPlayer::checkMyAction() raise and all-in call validation
add_executable(pokerth_test_check_my_action test_check_my_action.cpp)
target_compile_options(pokerth_test_check_my_action PRIVATE -Wall -Wextra)
add_test(NAME check_my_action COMMAND pokerth_test_check_my_action)

# Test: checkMyAction() PLAYER_ACTION_BET smallBlind==0 edge case bug fix
add_executable(pokerth_test_checkmyaction_bet_smallblind_zero_bug test_checkmyaction_bet_smallblind_zero_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_bet_smallblind_zero_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_bet_smallblind_zero_bug COMMAND pokerth_test_checkmyaction_bet_smallblind_zero_bug)

# Test: LocalPlayer::checkMyAction() PLAYER_ACTION_CALL missing return bug
add_executable(pokerth_test_check_myaction_call_bug test_check_myaction_call_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_smallblind_fix PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_smallblind_fix COMMAND pokerth_test_checkmyaction_smallblind_fix)

# Test: LocalPlayer::checkMyAction() PLAYER_ACTION_CALL missing return bug
add_executable(pokerth_test_check_myaction_call_bug test_check_myaction_call_bug.cpp)
target_compile_options(pokerth_test_check_myaction_call_bug PRIVATE -Wall -Wextra)
add_test(NAME check_myaction_call_bug COMMAND pokerth_test_check_myaction_call_bug)
add_executable(pokerth_test_checkmyaction_edge_bug test_checkmyaction_edge_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_edge_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_edge_bug COMMAND pokerth_test_checkmyaction_edge_bug)
add_executable(pokerth_test_checkmyaction_cashzero_edgecase_bug test_checkmyaction_cashzero_edgecase_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_cashzero_edgecase_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_cashzero_edgecase_bug COMMAND pokerth_test_checkmyaction_cashzero_edgecase_bug)
add_executable(pokerth_test_allin_action_bug test_allin_action_bug.cpp)
target_compile_options(pokerth_test_allin_action_bug PRIVATE -Wall -Wextra)
add_test(NAME allin_action_bug COMMAND pokerth_test_allin_action_bug)
add_executable(pokerth_test_server_uptime_stat_bug test_server_uptime_stat_bug.cpp)
target_compile_options(pokerth_test_server_uptime_stat_bug PRIVATE -Wall -Wextra)
add_test(NAME server_uptime_stat_bug COMMAND pokerth_test_server_uptime_stat_bug)
add_executable(pokerth_test_stale_dealer_bust_bug test_stale_dealer_bust_bug.cpp)
target_compile_options(pokerth_test_stale_dealer_bust_bug PRIVATE -Wall -Wextra)
add_test(NAME stale_dealer_bust_bug COMMAND pokerth_test_stale_dealer_bust_bug)
add_executable(pokerth_test_crypthelper_short_password_bug test_crypthelper_short_password_bug.cpp)
target_compile_options(pokerth_test_crypthelper_short_password_bug PRIVATE -Wall -Wextra)
add_test(NAME crypthelper_short_password_bug COMMAND pokerth_test_crypthelper_short_password_bug)
add_executable(pokerth_test_mymessage_toint_bug test_mymessage_toint_bug.cpp)
target_compile_options(pokerth_test_mymessage_toint_bug PRIVATE -Wall -Wextra)
add_test(NAME mymessage_toint_bug COMMAND pokerth_test_mymessage_toint_bug)

# Test: CapsFloodCheck false positive caused by removing all spaces before matching caps runs
add_executable(pokerth_test_capsflood_word_boundary test_capsflood_word_boundary.cpp)
target_compile_options(pokerth_test_capsflood_word_boundary PRIVATE -Wall -Wextra)
add_test(NAME capsflood_word_boundary COMMAND pokerth_test_capsflood_word_boundary)

# Test: LocalPlayer::calcMyOdds() flop-case odds calculation bug
add_executable(pokerth_test_flop_odds test_flop_odds.cpp)
target_compile_options(pokerth_test_flop_odds PRIVATE -Wall -Wextra)
add_test(NAME flop_odds COMMAND pokerth_test_flop_odds)

# Test: LocalPlayer::calcMyOdds() flop-case turn/river enumeration double-counting
add_executable(pokerth_test_calc_odds_flop_enum test_calc_odds_flop_enum.cpp)
target_compile_options(pokerth_test_calc_odds_flop_enum PRIVATE -Wall -Wextra)
add_test(NAME calc_odds_flop_enum COMMAND pokerth_test_calc_odds_flop_enum)

# Test: LocalBoard::determinePlayerNeedToShowCards() show-list completeness bug
add_executable(pokerth_test_showcards test_showcards.cpp)
target_compile_options(pokerth_test_showcards PRIVATE -Wall -Wextra)
add_test(NAME showcards COMMAND pokerth_test_showcards)

# Test: LocalPlayer::calcMyOdds() preflop table lookup and player-count clamping
add_executable(pokerth_test_calc_odds_preflop test_calc_odds_preflop.cpp)
target_compile_options(pokerth_test_calc_odds_preflop PRIVATE -Wall -Wextra)
add_test(NAME calc_odds_preflop COMMAND pokerth_test_calc_odds_preflop)

# Test: LocalPlayer::calcMyOdds() river-case odds enumeration
add_executable(pokerth_test_calc_odds_river test_calc_odds_river.cpp)
target_compile_options(pokerth_test_calc_odds_river PRIVATE -Wall -Wextra)
add_test(NAME calc_odds_river COMMAND pokerth_test_calc_odds_river)

# Test: LocalPlayer::calcMyOdds() river-case tie handling (ties as half-wins)
add_executable(pokerth_test_calc_odds_river_tie test_calc_odds_river_tie.cpp)
target_compile_options(pokerth_test_calc_odds_river_tie PRIVATE -Wall -Wextra)
add_test(NAME calc_odds_river_tie COMMAND pokerth_test_calc_odds_river_tie)

# Test: CardsValue::calcCardsChance() flop enumeration exhaustiveness
add_executable(pokerth_test_calc_cards_chance_flop test_calc_cards_chance_flop.cpp)
target_compile_options(pokerth_test_calc_cards_chance_flop PRIVATE -Wall -Wextra)
add_test(NAME calc_cards_chance_flop COMMAND pokerth_test_calc_cards_chance_flop)

# Test: CardsValue::cardsValue() hand classification vs independent evaluator
add_executable(pokerth_test_cards_value_class test_cards_value_class.cpp)
target_compile_options(pokerth_test_cards_value_class PRIVATE -Wall -Wextra)
add_test(NAME cards_value_class COMMAND pokerth_test_cards_value_class)

# Test: LocalPlayer::flopEngine3()/turnEngine3()/riverEngine3() tie handling (ties as half-wins)
add_executable(pokerth_test_flop_engine3_tie test_flop_engine3_tie.cpp)
target_compile_options(pokerth_test_flop_engine3_tie PRIVATE -Wall -Wextra)
add_test(NAME flop_engine3_tie COMMAND pokerth_test_flop_engine3_tie)

# Test: LocalBoard::allInCondition sticky flag never reset between hands
add_executable(pokerth_test_allin_condition_reset test_allin_condition_reset.cpp)
target_compile_options(pokerth_test_allin_condition_reset PRIVATE -Wall -Wextra)
add_test(NAME allin_condition_reset COMMAND pokerth_test_allin_condition_reset)

# Test: LocalPlayer::preflopEngine() mySet/myCash update verification
add_executable(pokerth_test_preflop_engine_set test_preflop_engine_set.cpp)
target_compile_options(pokerth_test_preflop_engine_set PRIVATE -Wall -Wextra)
add_test(NAME preflop_engine_set COMMAND pokerth_test_preflop_engine_set)

# Test: LocalHand::getCurrentBeRo() signed/unsigned comparison bug
add_executable(pokerth_test_signed_unsigned_bug test_signed_unsigned_bug.cpp)
target_compile_options(pokerth_test_signed_unsigned_bug PRIVATE -Wall -Wextra)
add_test(NAME signed_unsigned_bug COMMAND pokerth_test_signed_unsigned_bug)

# Test: NetPacketValidator::ValidateListIntRange() signed/unsigned comparison bug
add_executable(pokerth_test_netpacketvalidator_bug test_netpacketvalidator_bug.cpp)
target_compile_options(pokerth_test_netpacketvalidator_bug PRIVATE -Wall -Wextra)
add_test(NAME netpacketvalidator_bug COMMAND pokerth_test_netpacketvalidator_bug)

# Test: ServerBanManager name checks must use regex_search, not regex_match
add_executable(pokerth_test_badgamename_regex_match_bug test_badgamename_regex_match_bug.cpp)
target_compile_options(pokerth_test_badgamename_regex_match_bug PRIVATE -Wall -Wextra)
add_test(NAME badgamename_regex_match_bug COMMAND pokerth_test_badgamename_regex_match_bug)

# Test: LocalPlayer::action() PLAYER_ACTION_RAISE when mySet >= highestSet
add_executable(pokerth_test_raise_mySet_greater_bug test_raise_mySet_greater_bug.cpp)
target_compile_options(pokerth_test_raise_mySet_greater_bug PRIVATE -Wall -Wextra)
add_test(NAME raise_mySet_greater_bug COMMAND pokerth_test_raise_mySet_greater_bug)

# Test: empty GameNameBadWordList entry must not reject every game name
add_executable(pokerth_test_badgamename_empty_regex_bug test_badgamename_empty_regex_bug.cpp)
target_compile_options(pokerth_test_badgamename_empty_regex_bug PRIVATE -Wall -Wextra)
add_test(NAME badgamename_empty_regex_bug COMMAND pokerth_test_badgamename_empty_regex_bug)

# Test: clientstate.cpp signed/unsigned comparison bug
add_executable(pokerth_test_clientstate_bug test_clientstate_bug.cpp)
target_compile_options(pokerth_test_clientstate_bug PRIVATE -Wall -Wextra)
add_test(NAME clientstate_bug COMMAND pokerth_test_clientstate_bug)

add_executable(pokerth_test_log_button_bug test_log_button_bug.cpp)
target_compile_options(pokerth_test_log_button_bug PRIVATE -Wall -Wextra)
add_test(NAME log_button_bug COMMAND pokerth_test_log_button_bug)

add_executable(pokerth_test_disable_mybuttons_networking_bug test_disable_mybuttons_networking_bug.cpp)
target_compile_options(pokerth_test_disable_mybuttons_networking_bug PRIVATE -Wall -Wextra)
add_test(NAME disable_mybuttons_networking_bug COMMAND pokerth_test_disable_mybuttons_networking_bug)

add_executable(pokerth_test_disable_mybuttons_clientstate_bug test_disable_mybuttons_clientstate_bug.cpp)
target_compile_options(pokerth_test_disable_mybuttons_clientstate_bug PRIVATE -Wall -Wextra)
add_test(NAME disable_mybuttons_clientstate_bug COMMAND pokerth_test_disable_mybuttons_clientstate_bug)

add_executable(pokerth_test_bet_bug test_bet_bug.cpp)
target_compile_options(pokerth_test_bet_bug PRIVATE -Wall -Wextra)
add_test(NAME bet_bug COMMAND pokerth_test_bet_bug)

# Test: PLAYER_ACTION_BET myCash/mySet update bug hunt
add_executable(pokerth_test_bet_hunt_bug test_bet_hunt_bug.cpp)
target_compile_options(pokerth_test_bet_hunt_bug PRIVATE -Wall -Wextra)
add_test(NAME bet_hunt_bug COMMAND pokerth_test_bet_hunt_bug)

add_executable(pokerth_test_edge_case_bet_bug test_edge_case_bet_bug.cpp)
target_compile_options(pokerth_test_edge_case_bet_bug PRIVATE -Wall -Wextra)
add_test(NAME edge_case_bet_bug COMMAND pokerth_test_edge_case_bet_bug)

add_executable(pokerth_test_double_subtraction_bug test_double_subtraction_bug.cpp)
target_compile_options(pokerth_test_double_subtraction_bug PRIVATE -Wall -Wextra)
add_test(NAME double_subtraction_bug COMMAND pokerth_test_double_subtraction_bug)

add_executable(pokerth_test_turn_engine3_call_bug test_turn_engine3_call_double_bug.cpp)
target_compile_options(pokerth_test_turn_engine3_call_bug PRIVATE -Wall -Wextra)
add_test(NAME turn_engine3_call_bug COMMAND pokerth_test_turn_engine3_call_bug)

add_executable(pokerth_test_action_bet_initialization test_action_bet_initialization.cpp)
target_compile_options(pokerth_test_action_bet_initialization PRIVATE -Wall -Wextra)
add_test(NAME action_bet_initialization COMMAND pokerth_test_action_bet_initialization)
target_compile_options(pokerth_test_turn_engine3_call_bug PRIVATE -Wall -Wextra)
add_test(NAME turn_engine3_call_bug COMMAND pokerth_test_turn_engine3_call_bug)

# Test: turnEngine3() non-all-in BET must use the freshly computed bet, not the stale entry value
add_executable(pokerth_test_turn_engine3_dead_bet_assignment_bug test_turn_engine3_dead_bet_assignment_bug.cpp)
target_compile_options(pokerth_test_turn_engine3_dead_bet_assignment_bug PRIVATE -Wall -Wextra)
add_test(NAME turn_engine3_dead_bet_assignment_bug COMMAND pokerth_test_turn_engine3_dead_bet_assignment_bug)

# Test: vote-kick eligible voters must be human-only, not humans + computer players
add_executable(pokerth_test_vote_kick_bot_voter_bug test_vote_kick_bot_voter_bug.cpp)
target_compile_options(pokerth_test_vote_kick_bot_voter_bug PRIVATE -Wall -Wextra)
add_test(NAME vote_kick_bot_voter_bug COMMAND pokerth_test_vote_kick_bot_voter_bug)

# Test: send-packet size guard must reserve room for the network header
add_executable(pokerth_test_asiosendbuffer_header_size_bug test_asiosendbuffer_header_size_bug.cpp)
target_compile_options(pokerth_test_asiosendbuffer_header_size_bug PRIVATE -Wall -Wextra)
add_test(NAME asiosendbuffer_header_size_bug COMMAND pokerth_test_asiosendbuffer_header_size_bug)

# Test: WebSendBuffer's one-shot closeAfterSend flag must be consumed after
# triggering close, mirroring the AsioSendBuffer fix (no repeated/stale closes)
add_executable(pokerth_test_websendbuffer_close_flag_bug test_websendbuffer_close_flag_bug.cpp)
target_compile_options(pokerth_test_websendbuffer_close_flag_bug PRIVATE -Wall -Wextra)
add_test(NAME websendbuffer_close_flag_bug COMMAND pokerth_test_websendbuffer_close_flag_bug)

# Test: irc_notify_player_list() must report every nickname in a RPL_NAMREPLY
# list (the "read-ahead + while(!eof())" loop drops the final nick)
add_executable(pokerth_test_irc_notify_player_list_bug test_irc_notify_player_list_bug.cpp)
target_compile_options(pokerth_test_irc_notify_player_list_bug PRIVATE -Wall -Wextra)
add_test(NAME irc_notify_player_list_bug COMMAND pokerth_test_irc_notify_player_list_bug)

# Test: irc_auto_rename_nick() must honor IRC_MAX_RENAME_TRIES exactly
# ("<= MAX" performs MAX+1 renames because the counter starts at 0)
add_executable(pokerth_test_irc_rename_tries_offbyone_bug test_irc_rename_tries_offbyone_bug.cpp)
target_compile_options(pokerth_test_irc_rename_tries_offbyone_bug PRIVATE -Wall -Wextra)
add_test(NAME irc_rename_tries_offbyone_bug COMMAND pokerth_test_irc_rename_tries_offbyone_bug)

# Test: irc_auto_rename_nick() must keep generating a *different* nick when a
# collision happens at IRC_MAX_NICK_LEN (truncate to make room for the suffix)
add_executable(pokerth_test_irc_rename_maxlen_noop_bug test_irc_rename_maxlen_noop_bug.cpp)
target_compile_options(pokerth_test_irc_rename_maxlen_noop_bug PRIVATE -Wall -Wextra)
add_test(NAME irc_rename_maxlen_noop_bug COMMAND pokerth_test_irc_rename_maxlen_noop_bug)

# Test: ArrayData::getHandChancePreflop(int, int**) must transpose into the
# 2x10 chance[field][class] layout like the vector overload (buggy version
# writes values[i][j] and overruns the 2-row buffer)
add_executable(pokerth_test_arraydata_handchance_transpose_bug test_arraydata_handchance_transpose_bug.cpp)
target_compile_options(pokerth_test_arraydata_handchance_transpose_bug PRIVATE -Wall -Wextra)
add_test(NAME arraydata_handchance_transpose_bug COMMAND pokerth_test_arraydata_handchance_transpose_bug)

# Test: chat-cleaner escalation thresholds must use >= so lowering a
# runtime-reloadable threshold still escalates already-tracked players
add_executable(pokerth_test_flood_threshold_ge_bug test_flood_threshold_ge_bug.cpp)
target_compile_options(pokerth_test_flood_threshold_ge_bug PRIVATE -Wall -Wextra)
add_test(NAME flood_threshold_ge_bug COMMAND pokerth_test_flood_threshold_ge_bug)

# Test: ConfigFile::readConfigInt() must accept valid integers with trailing
# whitespace (XML attribute values are not trimmed) while rejecting garbage
add_executable(pokerth_test_configfile_int_whitespace_bug test_configfile_int_whitespace_bug.cpp)
target_compile_options(pokerth_test_configfile_int_whitespace_bug PRIVATE -Wall -Wextra)
add_test(NAME configfile_int_whitespace_bug COMMAND pokerth_test_configfile_int_whitespace_bug)

# Test: CleanerConfig::readConfigInt() must reject trailing garbage, not just
# parse a numeric prefix (sibling of the ConfigFile::readConfigInt() fix)
add_executable(pokerth_test_cleanerconfig_int_garbage_bug test_cleanerconfig_int_garbage_bug.cpp)
target_compile_options(pokerth_test_cleanerconfig_int_garbage_bug PRIVATE -Wall -Wextra)
add_test(NAME cleanerconfig_int_garbage_bug COMMAND pokerth_test_cleanerconfig_int_garbage_bug)

# Test: ConfigFile/CleanerConfig::readConfigIntList() must reject list entries
# with trailing garbage ("200junk"), mirroring the scalar readConfigInt() fix
add_executable(pokerth_test_configfile_intlist_garbage_bug test_configfile_intlist_garbage_bug.cpp)
target_compile_options(pokerth_test_configfile_intlist_garbage_bug PRIVATE -Wall -Wextra)
add_test(NAME configfile_intlist_garbage_bug COMMAND pokerth_test_configfile_intlist_garbage_bug)

# Test: UrlCheck must not flag whitelisted URLs followed by sentence punctuation
add_executable(pokerth_test_urlcheck_trailing_punctuation_bug test_urlcheck_trailing_punctuation_bug.cpp)
target_compile_options(pokerth_test_urlcheck_trailing_punctuation_bug PRIVATE -Wall -Wextra)
add_test(NAME urlcheck_trailing_punctuation_bug COMMAND pokerth_test_urlcheck_trailing_punctuation_bug)

# Test: UrlCheck must not flag whitelisted URLs wrapped in opening punctuation
add_executable(pokerth_test_urlcheck_leading_punctuation_bug test_urlcheck_leading_punctuation_bug.cpp)
target_compile_options(pokerth_test_urlcheck_leading_punctuation_bug PRIVATE -Wall -Wextra)
add_test(NAME urlcheck_leading_punctuation_bug COMMAND pokerth_test_urlcheck_leading_punctuation_bug)

add_executable(pokerth_test_river_engine3_call_bug test_river_engine3_call_double_bug.cpp)
target_compile_options(pokerth_test_river_engine3_call_bug PRIVATE -Wall -Wextra)
add_test(NAME river_engine3_call_bug COMMAND pokerth_test_river_engine3_call_bug)

# Test: evaluation() PLAYER_ACTION_BET must not double-debit cash (setMySet already debits it)
add_executable(pokerth_test_eval_bet_double_debit_bug test_eval_bet_double_debit_bug.cpp)
target_compile_options(pokerth_test_eval_bet_double_debit_bug PRIVATE -Wall -Wextra)
add_test(NAME eval_bet_double_debit_bug COMMAND pokerth_test_eval_bet_double_debit_bug)

# Test: LetterRepeatingCheck must only flag repeated letters, not punctuation/digits
add_executable(pokerth_test_letter_repeating_nonletter_bug test_letter_repeating_nonletter_bug.cpp)
target_compile_options(pokerth_test_letter_repeating_nonletter_bug PRIVATE -Wall -Wextra)
add_test(NAME letter_repeating_nonletter_bug COMMAND pokerth_test_letter_repeating_nonletter_bug)

# Test: AvatarManager::RemoveOldAvatarCacheEntries() must keep cached avatars
# when CacheDir has a trailing separator (the shipped default), while still
# rejecting paths outside the cache dir
add_executable(pokerth_test_avatar_cache_trailing_slash_bug test_avatar_cache_trailing_slash_bug.cpp)
target_compile_options(pokerth_test_avatar_cache_trailing_slash_bug PRIVATE -Wall -Wextra)
add_test(NAME avatar_cache_trailing_slash_bug COMMAND pokerth_test_avatar_cache_trailing_slash_bug)

# Test: a malformed optional duration in the IRC admin "banip" command must
# keep the 12-hour default instead of parsing to 0 (which means a permanent ban)
add_executable(pokerth_test_banip_invalid_duration_bug test_banip_invalid_duration_bug.cpp)
target_compile_options(pokerth_test_banip_invalid_duration_bug PRIVATE -Wall -Wextra)
add_test(NAME banip_invalid_duration_bug COMMAND pokerth_test_banip_invalid_duration_bug)

# Test: negative "notify-restart" parameters must be rejected, otherwise the
# notify loop emits a false "The server will be restarted NOW." broadcast
add_executable(pokerth_test_notify_restart_negative_params_bug test_notify_restart_negative_params_bug.cpp)
target_compile_options(pokerth_test_notify_restart_negative_params_bug PRIVATE -Wall -Wextra)
add_test(NAME notify_restart_negative_params_bug COMMAND pokerth_test_notify_restart_negative_params_bug)

# Test: GetBanList() under-reports remaining ban hours by one because
# duration_cast<hours> truncates N hours minus a small delta to N-1
add_executable(pokerth_test_ban_duration_display_offbyone test_ban_duration_display_offbyone.cpp)
target_compile_options(pokerth_test_ban_duration_display_offbyone PRIVATE -Wall -Wextra)
add_test(NAME ban_duration_display_offbyone COMMAND pokerth_test_ban_duration_display_offbyone)

# Test: flopEngine3/turnEngine3/riverEngine3 discard the AI-computed bet and
# always wager 2*smallBlind, so hand-strength-based bet sizing is lost
add_executable(pokerth_test_engine3_bet_amount_discarded_bug test_engine3_bet_amount_discarded_bug.cpp)
target_compile_options(pokerth_test_engine3_bet_amount_discarded_bug PRIVATE -Wall -Wextra)
add_test(NAME engine3_bet_amount_discarded_bug COMMAND pokerth_test_engine3_bet_amount_discarded_bug)

# Test: InternalListen() must reject ports above 65535; otherwise the value
# silently wraps to 16 bits and the server binds an unintended port
add_executable(pokerth_test_server_port_upper_bound_bug test_server_port_upper_bound_bug.cpp)
target_compile_options(pokerth_test_server_port_upper_bound_bug PRIVATE -Wall -Wextra)
add_test(NAME server_port_upper_bound_bug COMMAND pokerth_test_server_port_upper_bound_bug)

add_subdirectory(src)
add_subdirectory(src/chatcleaner)
add_subdirectory(src/dbofficial)
add_subdirectory(src/gui/qt)
