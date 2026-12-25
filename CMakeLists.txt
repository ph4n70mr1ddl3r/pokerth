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
target_compile_options(pokerth_lib PUBLIC -Wall -Wextra -fexceptions -frtti -Wno-stringop-overflow)
target_compile_definitions(pokerth_lib PUBLIC ENABLE_IPV6 HAVE_OPENSSL)


# POKERTH.dbofficial

file(GLOB POKERTH_DBOFFICIAL_SRC src/dbofficial/*.cpp)

add_library(pokerth_dbofficial "${POKERTH_DBOFFICIAL_SRC}")

# Use Qt6::Sql instead of mysql++ (compat header in src/dbofficial)
target_include_directories(pokerth_dbofficial PRIVATE "${Boost_INCLUDE_DIRS}")
target_include_directories(pokerth_dbofficial PUBLIC src/)
target_link_libraries(pokerth_dbofficial PRIVATE Qt6::Sql)

target_compile_options(pokerth_dbofficial PRIVATE -Wall -Wextra)

# POKERTH.db

file(GLOB POKERTH_DB_SRC src/db/common/*.cpp)

add_library(pokerth_db "${POKERTH_DB_SRC}")

target_include_directories(pokerth_db PRIVATE "${Boost_INCLUDE_DIRS}")
target_include_directories(pokerth_db PUBLIC src/)

target_compile_options(pokerth_db PRIVATE -Wall -Wextra)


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

# Test: LocalPlayer::checkMyAction() smallBlind fix regression
add_executable(pokerth_test_checkmyaction_smallblind_fix test_checkmyaction_smallblind_fix.cpp)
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


# Test: action_bet_myCash_mySet_bug
add_executable(pokerth_test_action_bet_myCash_mySet_bug test_action_bet_myCash_mySet_bug.cpp)
target_compile_options(pokerth_test_action_bet_myCash_mySet_bug PRIVATE -Wall -Wextra)
add_test(NAME action_bet_myCash_mySet_bug COMMAND pokerth_test_action_bet_myCash_mySet_bug)

# Test: action_rejected_message_dropped
add_executable(pokerth_test_action_rejected_message_dropped test_action_rejected_message_dropped.cpp)
target_compile_options(pokerth_test_action_rejected_message_dropped PRIVATE -Wall -Wextra)
add_test(NAME action_rejected_message_dropped COMMAND pokerth_test_action_rejected_message_dropped)

# Test: adminbot_missing_argument_bug
add_executable(pokerth_test_adminbot_missing_argument_bug test_adminbot_missing_argument_bug.cpp)
target_compile_options(pokerth_test_adminbot_missing_argument_bug PRIVATE -Wall -Wextra)
add_test(NAME adminbot_missing_argument_bug COMMAND pokerth_test_adminbot_missing_argument_bug)

# Test: allin_bug_when_no_cash
add_executable(pokerth_test_allin_bug_when_no_cash test_allin_bug_when_no_cash.cpp)
target_compile_options(pokerth_test_allin_bug_when_no_cash PRIVATE -Wall -Wextra)
add_test(NAME allin_bug_when_no_cash COMMAND pokerth_test_allin_bug_when_no_cash)

# Test: allin_condition_multi_hand
add_executable(pokerth_test_allin_condition_multi_hand test_allin_condition_multi_hand.cpp)
target_compile_options(pokerth_test_allin_condition_multi_hand PRIVATE -Wall -Wextra)
add_test(NAME allin_condition_multi_hand COMMAND pokerth_test_allin_condition_multi_hand)

# Test: allin_condition_multi_hand_fix
add_executable(pokerth_test_allin_condition_multi_hand_fix test_allin_condition_multi_hand_fix.cpp)
target_compile_options(pokerth_test_allin_condition_multi_hand_fix PRIVATE -Wall -Wextra)
add_test(NAME allin_condition_multi_hand_fix COMMAND pokerth_test_allin_condition_multi_hand_fix)

# Test: allin_condition_new_hand
add_executable(pokerth_test_allin_condition_new_hand test_allin_condition_new_hand.cpp)
target_compile_options(pokerth_test_allin_condition_new_hand PRIVATE -Wall -Wextra)
add_test(NAME allin_condition_new_hand COMMAND pokerth_test_allin_condition_new_hand)

# Test: allin_condition_verify
add_executable(pokerth_test_allin_condition_verify test_allin_condition_verify.cpp)
target_compile_options(pokerth_test_allin_condition_verify PRIVATE -Wall -Wextra)
add_test(NAME allin_condition_verify COMMAND pokerth_test_allin_condition_verify)

# Test: avatar_size_narrowing_bug
add_executable(pokerth_test_avatar_size_narrowing_bug test_avatar_size_narrowing_bug.cpp)
target_compile_options(pokerth_test_avatar_size_narrowing_bug PRIVATE -Wall -Wextra)
add_test(NAME avatar_size_narrowing_bug COMMAND pokerth_test_avatar_size_narrowing_bug)

# Test: badword_boundary_false_negative
add_executable(pokerth_test_badword_boundary_false_negative test_badword_boundary_false_negative.cpp)
target_compile_options(pokerth_test_badword_boundary_false_negative PRIVATE -Wall -Wextra)
add_test(NAME badword_boundary_false_negative COMMAND pokerth_test_badword_boundary_false_negative)

# Test: badword_whitelist_bypass
add_executable(pokerth_test_badword_whitelist_bypass test_badword_whitelist_bypass.cpp)
target_compile_options(pokerth_test_badword_whitelist_bypass PRIVATE -Wall -Wextra)
add_test(NAME badword_whitelist_bypass COMMAND pokerth_test_badword_whitelist_bypass)

# Test: bbcbot_creator_db_bug
add_executable(pokerth_test_bbcbot_creator_db_bug test_bbcbot_creator_db_bug.cpp)
target_compile_options(pokerth_test_bbcbot_creator_db_bug PRIVATE -Wall -Wextra)
add_test(NAME bbcbot_creator_db_bug COMMAND pokerth_test_bbcbot_creator_db_bug)

# Test: bet_first_switch_bug
add_executable(pokerth_test_bet_first_switch_bug test_bet_first_switch_bug.cpp)
target_compile_options(pokerth_test_bet_first_switch_bug PRIVATE -Wall -Wextra)
add_test(NAME bet_first_switch_bug COMMAND pokerth_test_bet_first_switch_bug)

# Test: bet_initialization_bug
add_executable(pokerth_test_bet_initialization_bug test_bet_initialization_bug.cpp)
target_compile_options(pokerth_test_bet_initialization_bug PRIVATE -Wall -Wextra)
add_test(NAME bet_initialization_bug COMMAND pokerth_test_bet_initialization_bug)

# Test: bet_myCash_bug
add_executable(pokerth_test_bet_myCash_bug test_bet_myCash_bug.cpp)
target_compile_options(pokerth_test_bet_myCash_bug PRIVATE -Wall -Wextra)
add_test(NAME bet_myCash_bug COMMAND pokerth_test_bet_myCash_bug)

# Test: bet_myCash_mySet_bug
add_executable(pokerth_test_bet_myCash_mySet_bug test_bet_myCash_mySet_bug.cpp)
target_compile_options(pokerth_test_bet_myCash_mySet_bug PRIVATE -Wall -Wextra)
add_test(NAME bet_myCash_mySet_bug COMMAND pokerth_test_bet_myCash_mySet_bug)

# Test: bet_mySet_bug
add_executable(pokerth_test_bet_mySet_bug test_bet_mySet_bug.cpp)
target_compile_options(pokerth_test_bet_mySet_bug PRIVATE -Wall -Wextra)
add_test(NAME bet_mySet_bug COMMAND pokerth_test_bet_mySet_bug)

# Test: bet_mySet_fix
add_executable(pokerth_test_bet_mySet_fix test_bet_mySet_fix.cpp)
target_compile_options(pokerth_test_bet_mySet_fix PRIVATE -Wall -Wextra)
add_test(NAME bet_mySet_fix COMMAND pokerth_test_bet_mySet_fix)

# Test: bet_mySet_highestSet_bug
add_executable(pokerth_test_bet_mySet_highestSet_bug test_bet_mySet_highestSet_bug.cpp)
target_compile_options(pokerth_test_bet_mySet_highestSet_bug PRIVATE -Wall -Wextra)
add_test(NAME bet_mySet_highestSet_bug COMMAND pokerth_test_bet_mySet_highestSet_bug)

# Test: bet_smallblind_edge
add_executable(pokerth_test_bet_smallblind_edge test_bet_smallblind_edge.cpp)
target_compile_options(pokerth_test_bet_smallblind_edge PRIVATE -Wall -Wextra)
add_test(NAME bet_smallblind_edge COMMAND pokerth_test_bet_smallblind_edge)

# Test: bet_validation_mySet_bug
add_executable(pokerth_test_bet_validation_mySet_bug test_bet_validation_mySet_bug.cpp)
target_compile_options(pokerth_test_bet_validation_mySet_bug PRIVATE -Wall -Wextra)
add_test(NAME bet_validation_mySet_bug COMMAND pokerth_test_bet_validation_mySet_bug)

# Test: bet_zero
add_executable(pokerth_test_bet_zero test_bet_zero.cpp)
target_compile_options(pokerth_test_bet_zero PRIVATE -Wall -Wextra)
add_test(NAME bet_zero COMMAND pokerth_test_bet_zero)

# Test: call_allin_exceeds_highest
add_executable(pokerth_test_call_allin_exceeds_highest test_call_allin_exceeds_highest.cpp)
target_compile_options(pokerth_test_call_allin_exceeds_highest PRIVATE -Wall -Wextra)
add_test(NAME call_allin_exceeds_highest COMMAND pokerth_test_call_allin_exceeds_highest)

# Test: call_bug
add_executable(pokerth_test_call_bug test_call_bug.cpp)
target_compile_options(pokerth_test_call_bug PRIVATE -Wall -Wextra)
add_test(NAME call_bug COMMAND pokerth_test_call_bug)

# Test: call_bug_when_no_cash
add_executable(pokerth_test_call_bug_when_no_cash test_call_bug_when_no_cash.cpp)
target_compile_options(pokerth_test_call_bug_when_no_cash PRIVATE -Wall -Wextra)
add_test(NAME call_bug_when_no_cash COMMAND pokerth_test_call_bug_when_no_cash)

# Test: call_button_equal_set_bug
add_executable(pokerth_test_call_button_equal_set_bug test_call_button_equal_set_bug.cpp)
target_compile_options(pokerth_test_call_button_equal_set_bug PRIVATE -Wall -Wextra)
add_test(NAME call_button_equal_set_bug COMMAND pokerth_test_call_button_equal_set_bug)

# Test: call_cash_check
add_executable(pokerth_test_call_cash_check test_call_cash_check.cpp)
target_compile_options(pokerth_test_call_cash_check PRIVATE -Wall -Wextra)
add_test(NAME call_cash_check COMMAND pokerth_test_call_cash_check)

# Test: call_cash_guard
add_executable(pokerth_test_call_cash_guard test_call_cash_guard.cpp)
target_compile_options(pokerth_test_call_cash_guard PRIVATE -Wall -Wextra)
add_test(NAME call_cash_guard COMMAND pokerth_test_call_cash_guard)

# Test: call_cash_guard_bug
add_executable(pokerth_test_call_cash_guard_bug test_call_cash_guard_bug.cpp)
target_compile_options(pokerth_test_call_cash_guard_bug PRIVATE -Wall -Wextra)
add_test(NAME call_cash_guard_bug COMMAND pokerth_test_call_cash_guard_bug)

# Test: call_mySet_greater
add_executable(pokerth_test_call_mySet_greater test_call_mySet_greater.cpp)
target_compile_options(pokerth_test_call_mySet_greater PRIVATE -Wall -Wextra)
add_test(NAME call_mySet_greater COMMAND pokerth_test_call_mySet_greater)

# Test: call_mySet_greater_cash_bug
add_executable(pokerth_test_call_mySet_greater_cash_bug test_call_mySet_greater_cash_bug.cpp)
target_compile_options(pokerth_test_call_mySet_greater_cash_bug PRIVATE -Wall -Wextra)
add_test(NAME call_mySet_greater_cash_bug COMMAND pokerth_test_call_mySet_greater_cash_bug)

# Test: call_mySet_greater_cash_edge
add_executable(pokerth_test_call_mySet_greater_cash_edge test_call_mySet_greater_cash_edge.cpp)
target_compile_options(pokerth_test_call_mySet_greater_cash_edge PRIVATE -Wall -Wextra)
add_test(NAME call_mySet_greater_cash_edge COMMAND pokerth_test_call_mySet_greater_cash_edge)

# Test: call_mySet_greater_cash_edge_new
add_executable(pokerth_test_call_mySet_greater_cash_edge_new test_call_mySet_greater_cash_edge_new.cpp)
target_compile_options(pokerth_test_call_mySet_greater_cash_edge_new PRIVATE -Wall -Wextra)
add_test(NAME call_mySet_greater_cash_edge_new COMMAND pokerth_test_call_mySet_greater_cash_edge_new)

# Test: call_mySet_greater_cash_zero_bug
add_executable(pokerth_test_call_mySet_greater_cash_zero_bug test_call_mySet_greater_cash_zero_bug.cpp)
target_compile_options(pokerth_test_call_mySet_greater_cash_zero_bug PRIVATE -Wall -Wextra)
add_test(NAME call_mySet_greater_cash_zero_bug COMMAND pokerth_test_call_mySet_greater_cash_zero_bug)

# Test: call_mySet_greater_edge
add_executable(pokerth_test_call_mySet_greater_edge test_call_mySet_greater_edge.cpp)
target_compile_options(pokerth_test_call_mySet_greater_edge PRIVATE -Wall -Wextra)
add_test(NAME call_mySet_greater_edge COMMAND pokerth_test_call_mySet_greater_edge)

# Test: call_mySet_zero_cash_bug
add_executable(pokerth_test_call_mySet_zero_cash_bug test_call_mySet_zero_cash_bug.cpp)
target_compile_options(pokerth_test_call_mySet_zero_cash_bug PRIVATE -Wall -Wextra)
add_test(NAME call_mySet_zero_cash_bug COMMAND pokerth_test_call_mySet_zero_cash_bug)

# Test: call_mySet_zero_highest_zero
add_executable(pokerth_test_call_mySet_zero_highest_zero test_call_mySet_zero_highest_zero.cpp)
target_compile_options(pokerth_test_call_mySet_zero_highest_zero PRIVATE -Wall -Wextra)
add_test(NAME call_mySet_zero_highest_zero COMMAND pokerth_test_call_mySet_zero_highest_zero)

# Test: capsflood_signed_unsigned_bug
add_executable(pokerth_test_capsflood_signed_unsigned_bug test_capsflood_signed_unsigned_bug.cpp)
target_compile_options(pokerth_test_capsflood_signed_unsigned_bug PRIVATE -Wall -Wextra)
add_test(NAME capsflood_signed_unsigned_bug COMMAND pokerth_test_capsflood_signed_unsigned_bug)

# Test: cardsvalue_presence_bug
add_executable(pokerth_test_cardsvalue_presence_bug test_cardsvalue_presence_bug.cpp)
target_compile_options(pokerth_test_cardsvalue_presence_bug PRIVATE -Wall -Wextra)
add_test(NAME cardsvalue_presence_bug COMMAND pokerth_test_cardsvalue_presence_bug)

# Test: cash_guard_documentation
add_executable(pokerth_test_cash_guard_documentation test_cash_guard_documentation.cpp)
target_compile_options(pokerth_test_cash_guard_documentation PRIVATE -Wall -Wextra)
add_test(NAME cash_guard_documentation COMMAND pokerth_test_cash_guard_documentation)

# Test: chat_length_boundary_bug
add_executable(pokerth_test_chat_length_boundary_bug test_chat_length_boundary_bug.cpp)
target_compile_options(pokerth_test_chat_length_boundary_bug PRIVATE -Wall -Wextra)
add_test(NAME chat_length_boundary_bug COMMAND pokerth_test_chat_length_boundary_bug)

# Test: check_myaction_allin_bug
add_executable(pokerth_test_check_myaction_allin_bug test_check_myaction_allin_bug.cpp)
target_compile_options(pokerth_test_check_myaction_allin_bug PRIVATE -Wall -Wextra)
add_test(NAME check_myaction_allin_bug COMMAND pokerth_test_check_myaction_allin_bug)

# Test: check_myaction_cash_guard_bug
add_executable(pokerth_test_check_myaction_cash_guard_bug test_check_myaction_cash_guard_bug.cpp)
target_compile_options(pokerth_test_check_myaction_cash_guard_bug PRIVATE -Wall -Wextra)
add_test(NAME check_myaction_cash_guard_bug COMMAND pokerth_test_check_myaction_cash_guard_bug)

# Test: check_myaction_check_bug
add_executable(pokerth_test_check_myaction_check_bug test_check_myaction_check_bug.cpp)
target_compile_options(pokerth_test_check_myaction_check_bug PRIVATE -Wall -Wextra)
add_test(NAME check_myaction_check_bug COMMAND pokerth_test_check_myaction_check_bug)

# Test: checkmyaction_bet_bug
add_executable(pokerth_test_checkmyaction_bet_bug test_checkmyaction_bet_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_bet_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_bet_bug COMMAND pokerth_test_checkmyaction_bet_bug)

# Test: checkmyaction_bet_comprehensive
add_executable(pokerth_test_checkmyaction_bet_comprehensive test_checkmyaction_bet_comprehensive.cpp)
target_compile_options(pokerth_test_checkmyaction_bet_comprehensive PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_bet_comprehensive COMMAND pokerth_test_checkmyaction_bet_comprehensive)

# Test: checkmyaction_bet_smallblind
add_executable(pokerth_test_checkmyaction_bet_smallblind test_checkmyaction_bet_smallblind.cpp)
target_compile_options(pokerth_test_checkmyaction_bet_smallblind PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_bet_smallblind COMMAND pokerth_test_checkmyaction_bet_smallblind)

# Test: checkmyaction_bet_smallblind_actual
add_executable(pokerth_test_checkmyaction_bet_smallblind_actual test_checkmyaction_bet_smallblind_actual.cpp)
target_compile_options(pokerth_test_checkmyaction_bet_smallblind_actual PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_bet_smallblind_actual COMMAND pokerth_test_checkmyaction_bet_smallblind_actual)

# Test: checkmyaction_bet_smallblind_bug
add_executable(pokerth_test_checkmyaction_bet_smallblind_bug test_checkmyaction_bet_smallblind_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_bet_smallblind_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_bet_smallblind_bug COMMAND pokerth_test_checkmyaction_bet_smallblind_bug)

# Test: checkmyaction_bet_smallblind_edge
add_executable(pokerth_test_checkmyaction_bet_smallblind_edge test_checkmyaction_bet_smallblind_edge.cpp)
target_compile_options(pokerth_test_checkmyaction_bet_smallblind_edge PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_bet_smallblind_edge COMMAND pokerth_test_checkmyaction_bet_smallblind_edge)

# Test: checkmyaction_bet_smallblind_fixed
add_executable(pokerth_test_checkmyaction_bet_smallblind_fixed test_checkmyaction_bet_smallblind_fixed.cpp)
target_compile_options(pokerth_test_checkmyaction_bet_smallblind_fixed PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_bet_smallblind_fixed COMMAND pokerth_test_checkmyaction_bet_smallblind_fixed)

# Test: checkmyaction_bet_smallblind_guard
add_executable(pokerth_test_checkmyaction_bet_smallblind_guard test_checkmyaction_bet_smallblind_guard.cpp)
target_compile_options(pokerth_test_checkmyaction_bet_smallblind_guard PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_bet_smallblind_guard COMMAND pokerth_test_checkmyaction_bet_smallblind_guard)

# Test: checkmyaction_blind_post_bug
add_executable(pokerth_test_checkmyaction_blind_post_bug test_checkmyaction_blind_post_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_blind_post_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_blind_post_bug COMMAND pokerth_test_checkmyaction_blind_post_bug)

# Test: checkmyaction_call_bug
add_executable(pokerth_test_checkmyaction_call_bug test_checkmyaction_call_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_call_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_call_bug COMMAND pokerth_test_checkmyaction_call_bug)

# Test: checkmyaction_call_cashzero_bug
add_executable(pokerth_test_checkmyaction_call_cashzero_bug test_checkmyaction_call_cashzero_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_call_cashzero_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_call_cashzero_bug COMMAND pokerth_test_checkmyaction_call_cashzero_bug)

# Test: checkmyaction_call_edge_bug
add_executable(pokerth_test_checkmyaction_call_edge_bug test_checkmyaction_call_edge_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_call_edge_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_call_edge_bug COMMAND pokerth_test_checkmyaction_call_edge_bug)

# Test: checkmyaction_call_highestset_bug
add_executable(pokerth_test_checkmyaction_call_highestset_bug test_checkmyaction_call_highestset_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_call_highestset_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_call_highestset_bug COMMAND pokerth_test_checkmyaction_call_highestset_bug)

# Test: checkmyaction_cash_guard_bug
add_executable(pokerth_test_checkmyaction_cash_guard_bug test_checkmyaction_cash_guard_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_cash_guard_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_cash_guard_bug COMMAND pokerth_test_checkmyaction_cash_guard_bug)

# Test: checkmyaction_cashfix_bug
add_executable(pokerth_test_checkmyaction_cashfix_bug test_checkmyaction_cashfix_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_cashfix_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_cashfix_bug COMMAND pokerth_test_checkmyaction_cashfix_bug)

# Test: checkmyaction_cashguard_bug
add_executable(pokerth_test_checkmyaction_cashguard_bug test_checkmyaction_cashguard_bug.cpp)
target_compile_options(pokerth_test_checkmyaction_cashguard_bug PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_cashguard_bug COMMAND pokerth_test_checkmyaction_cashguard_bug)

# Test: checkmyaction_edge_case
add_executable(pokerth_test_checkmyaction_edge_case test_checkmyaction_edge_case.cpp)
target_compile_options(pokerth_test_checkmyaction_edge_case PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_edge_case COMMAND pokerth_test_checkmyaction_edge_case)

# Test: checkmyaction_mySet_zero_cash
add_executable(pokerth_test_checkmyaction_mySet_zero_cash test_checkmyaction_mySet_zero_cash.cpp)
target_compile_options(pokerth_test_checkmyaction_mySet_zero_cash PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_mySet_zero_cash COMMAND pokerth_test_checkmyaction_mySet_zero_cash)

# Test: checkmyaction_smallblind_fixed
add_executable(pokerth_test_checkmyaction_smallblind_fixed test_checkmyaction_smallblind_fixed.cpp)
target_compile_options(pokerth_test_checkmyaction_smallblind_fixed PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_smallblind_fixed COMMAND pokerth_test_checkmyaction_smallblind_fixed)

# Test: checkmyaction_smallblind_zero
add_executable(pokerth_test_checkmyaction_smallblind_zero test_checkmyaction_smallblind_zero.cpp)
target_compile_options(pokerth_test_checkmyaction_smallblind_zero PRIVATE -Wall -Wextra)
add_test(NAME checkmyaction_smallblind_zero COMMAND pokerth_test_checkmyaction_smallblind_zero)

# Test: cleanerconfig_list_read_bug
add_executable(pokerth_test_cleanerconfig_list_read_bug test_cleanerconfig_list_read_bug.cpp)
target_compile_options(pokerth_test_cleanerconfig_list_read_bug PRIVATE -Wall -Wextra)
add_test(NAME cleanerconfig_list_read_bug COMMAND pokerth_test_cleanerconfig_list_read_bug)

# Test: client_avg_sets_bug
add_executable(pokerth_test_client_avg_sets_bug test_client_avg_sets_bug.cpp)
target_compile_options(pokerth_test_client_avg_sets_bug PRIVATE -Wall -Wextra)
add_test(NAME client_avg_sets_bug COMMAND pokerth_test_client_avg_sets_bug)

# Test: client_port_upper_bound_bug
add_executable(pokerth_test_client_port_upper_bound_bug test_client_port_upper_bound_bug.cpp)
target_compile_options(pokerth_test_client_port_upper_bound_bug PRIVATE -Wall -Wextra)
add_test(NAME client_port_upper_bound_bug COMMAND pokerth_test_client_port_upper_bound_bug)

# Test: clientplayer_setmyset_bug
add_executable(pokerth_test_clientplayer_setmyset_bug test_clientplayer_setmyset_bug.cpp)
target_compile_options(pokerth_test_clientplayer_setmyset_bug PRIVATE -Wall -Wextra)
add_test(NAME clientplayer_setmyset_bug COMMAND pokerth_test_clientplayer_setmyset_bug)

# Test: clientstate_bug2
add_executable(pokerth_test_clientstate_bug2 test_clientstate_bug2.cpp)
target_compile_options(pokerth_test_clientstate_bug2 PRIVATE -Wall -Wextra)
add_test(NAME clientstate_bug2 COMMAND pokerth_test_clientstate_bug2)

# Test: configfile_list_read_bug
add_executable(pokerth_test_configfile_list_read_bug test_configfile_list_read_bug.cpp)
target_compile_options(pokerth_test_configfile_list_read_bug PRIVATE -Wall -Wextra)
add_test(NAME configfile_list_read_bug COMMAND pokerth_test_configfile_list_read_bug)

# Test: configfile_rename_overwrite_bug
add_executable(pokerth_test_configfile_rename_overwrite_bug test_configfile_rename_overwrite_bug.cpp)
target_compile_options(pokerth_test_configfile_rename_overwrite_bug PRIVATE -Wall -Wextra)
add_test(NAME configfile_rename_overwrite_bug COMMAND pokerth_test_configfile_rename_overwrite_bug)

# Test: disable_mybuttons_bug
add_executable(pokerth_test_disable_mybuttons_bug test_disable_mybuttons_bug.cpp)
target_compile_options(pokerth_test_disable_mybuttons_bug PRIVATE -Wall -Wextra)
add_test(NAME disable_mybuttons_bug COMMAND pokerth_test_disable_mybuttons_bug)

# Test: distribute_pot_fallback_verify
add_executable(pokerth_test_distribute_pot_fallback_verify test_distribute_pot_fallback_verify.cpp)
target_compile_options(pokerth_test_distribute_pot_fallback_verify PRIVATE -Wall -Wextra)
add_test(NAME distribute_pot_fallback_verify COMMAND pokerth_test_distribute_pot_fallback_verify)

# Test: eval_bet_action_bug
add_executable(pokerth_test_eval_bet_action_bug test_eval_bet_action_bug.cpp)
target_compile_options(pokerth_test_eval_bet_action_bug PRIVATE -Wall -Wextra)
add_test(NAME eval_bet_action_bug COMMAND pokerth_test_eval_bet_action_bug)

# Test: eval_bet_allin_bug
add_executable(pokerth_test_eval_bet_allin_bug test_eval_bet_allin_bug.cpp)
target_compile_options(pokerth_test_eval_bet_allin_bug PRIVATE -Wall -Wextra)
add_test(NAME eval_bet_allin_bug COMMAND pokerth_test_eval_bet_allin_bug)

# Test: eval_call_allin_bug
add_executable(pokerth_test_eval_call_allin_bug test_eval_call_allin_bug.cpp)
target_compile_options(pokerth_test_eval_call_allin_bug PRIVATE -Wall -Wextra)
add_test(NAME eval_call_allin_bug COMMAND pokerth_test_eval_call_allin_bug)

# Test: flop_bet_no_cash_subtract_bug
add_executable(pokerth_test_flop_bet_no_cash_subtract_bug test_flop_bet_no_cash_subtract_bug.cpp)
target_compile_options(pokerth_test_flop_bet_no_cash_subtract_bug PRIVATE -Wall -Wextra)
add_test(NAME flop_bet_no_cash_subtract_bug COMMAND pokerth_test_flop_bet_no_cash_subtract_bug)

# Test: flop_engine3_allin_bet_highestset
add_executable(pokerth_test_flop_engine3_allin_bet_highestset test_flop_engine3_allin_bet_highestset.cpp)
target_compile_options(pokerth_test_flop_engine3_allin_bet_highestset PRIVATE -Wall -Wextra)
add_test(NAME flop_engine3_allin_bet_highestset COMMAND pokerth_test_flop_engine3_allin_bet_highestset)

# Test: flop_engine3_bet_bug
add_executable(pokerth_test_flop_engine3_bet_bug test_flop_engine3_bet_bug.cpp)
target_compile_options(pokerth_test_flop_engine3_bet_bug PRIVATE -Wall -Wextra)
add_test(NAME flop_engine3_bet_bug COMMAND pokerth_test_flop_engine3_bet_bug)

# Test: flop_engine3_bet_double_bug
add_executable(pokerth_test_flop_engine3_bet_double_bug test_flop_engine3_bet_double_bug.cpp)
target_compile_options(pokerth_test_flop_engine3_bet_double_bug PRIVATE -Wall -Wextra)
add_test(NAME flop_engine3_bet_double_bug COMMAND pokerth_test_flop_engine3_bet_double_bug)

# Test: flop_engine3_bet_set_bug
add_executable(pokerth_test_flop_engine3_bet_set_bug test_flop_engine3_bet_set_bug.cpp)
target_compile_options(pokerth_test_flop_engine3_bet_set_bug PRIVATE -Wall -Wextra)
add_test(NAME flop_engine3_bet_set_bug COMMAND pokerth_test_flop_engine3_bet_set_bug)

# Test: flop_engine3_broken_tail
add_executable(pokerth_test_flop_engine3_broken_tail test_flop_engine3_broken_tail.cpp)
target_compile_options(pokerth_test_flop_engine3_broken_tail PRIVATE -Wall -Wextra)
add_test(NAME flop_engine3_broken_tail COMMAND pokerth_test_flop_engine3_broken_tail)

# Test: flop_engine3_call_double_bug
add_executable(pokerth_test_flop_engine3_call_double_bug test_flop_engine3_call_double_bug.cpp)
target_compile_options(pokerth_test_flop_engine3_call_double_bug PRIVATE -Wall -Wextra)
add_test(NAME flop_engine3_call_double_bug COMMAND pokerth_test_flop_engine3_call_double_bug)

# Test: flop_engine_bet_bug
add_executable(pokerth_test_flop_engine_bet_bug test_flop_engine_bet_bug.cpp)
target_compile_options(pokerth_test_flop_engine_bet_bug PRIVATE -Wall -Wextra)
add_test(NAME flop_engine_bet_bug COMMAND pokerth_test_flop_engine_bet_bug)

# Test: flop_engine_bet_double_bug
add_executable(pokerth_test_flop_engine_bet_double_bug test_flop_engine_bet_double_bug.cpp)
target_compile_options(pokerth_test_flop_engine_bet_double_bug PRIVATE -Wall -Wextra)
add_test(NAME flop_engine_bet_double_bug COMMAND pokerth_test_flop_engine_bet_double_bug)

# Test: fullbetrule_ai_allin
add_executable(pokerth_test_fullbetrule_ai_allin test_fullbetrule_ai_allin.cpp)
target_compile_options(pokerth_test_fullbetrule_ai_allin PRIVATE -Wall -Wextra)
add_test(NAME fullbetrule_ai_allin COMMAND pokerth_test_fullbetrule_ai_allin)

# Test: gui_bet_cash_bug
add_executable(pokerth_test_gui_bet_cash_bug test_gui_bet_cash_bug.cpp)
target_compile_options(pokerth_test_gui_bet_cash_bug PRIVATE -Wall -Wextra)
add_test(NAME gui_bet_cash_bug COMMAND pokerth_test_gui_bet_cash_bug)

# Test: gui_bet_myCash_mySet
add_executable(pokerth_test_gui_bet_myCash_mySet test_gui_bet_myCash_mySet.cpp)
target_compile_options(pokerth_test_gui_bet_myCash_mySet PRIVATE -Wall -Wextra)
add_test(NAME gui_bet_myCash_mySet COMMAND pokerth_test_gui_bet_myCash_mySet)

# Test: holecards_fold_bug
add_executable(pokerth_test_holecards_fold_bug test_holecards_fold_bug.cpp)
target_compile_options(pokerth_test_holecards_fold_bug PRIVATE -Wall -Wextra)
add_test(NAME holecards_fold_bug COMMAND pokerth_test_holecards_fold_bug)

# Test: irc_port_upper_bound_bug
add_executable(pokerth_test_irc_port_upper_bound_bug test_irc_port_upper_bound_bug.cpp)
target_compile_options(pokerth_test_irc_port_upper_bound_bug PRIVATE -Wall -Wextra)
add_test(NAME irc_port_upper_bound_bug COMMAND pokerth_test_irc_port_upper_bound_bug)

# Test: irc_rename_marker_loss_bug
add_executable(pokerth_test_irc_rename_marker_loss_bug test_irc_rename_marker_loss_bug.cpp)
target_compile_options(pokerth_test_irc_rename_marker_loss_bug PRIVATE -Wall -Wextra)
add_test(NAME irc_rename_marker_loss_bug COMMAND pokerth_test_irc_rename_marker_loss_bug)

# Test: isvalidplayer_bot_bug
add_executable(pokerth_test_isvalidplayer_bot_bug test_isvalidplayer_bot_bug.cpp)
target_compile_options(pokerth_test_isvalidplayer_bot_bug PRIVATE -Wall -Wextra)
add_test(NAME isvalidplayer_bot_bug COMMAND pokerth_test_isvalidplayer_bot_bug)

# Test: localhand_signed_unsigned_bug
add_executable(pokerth_test_localhand_signed_unsigned_bug test_localhand_signed_unsigned_bug.cpp)
target_compile_options(pokerth_test_localhand_signed_unsigned_bug PRIVATE -Wall -Wextra)
add_test(NAME localhand_signed_unsigned_bug COMMAND pokerth_test_localhand_signed_unsigned_bug)

# Test: localplayer_avg_sets_bug
add_executable(pokerth_test_localplayer_avg_sets_bug test_localplayer_avg_sets_bug.cpp)
target_compile_options(pokerth_test_localplayer_avg_sets_bug PRIVATE -Wall -Wextra)
add_test(NAME localplayer_avg_sets_bug COMMAND pokerth_test_localplayer_avg_sets_bug)

# Test: localplayer_bet_bug
add_executable(pokerth_test_localplayer_bet_bug test_localplayer_bet_bug.cpp)
target_compile_options(pokerth_test_localplayer_bet_bug PRIVATE -Wall -Wextra)
add_test(NAME localplayer_bet_bug COMMAND pokerth_test_localplayer_bet_bug)

# Test: md5sum_absolute_path_bug
add_executable(pokerth_test_md5sum_absolute_path_bug test_md5sum_absolute_path_bug.cpp)
target_compile_options(pokerth_test_md5sum_absolute_path_bug PRIVATE -Wall -Wextra)
add_test(NAME md5sum_absolute_path_bug COMMAND pokerth_test_md5sum_absolute_path_bug)

# Test: myCash_minus_mySet_bug
add_executable(pokerth_test_myCash_minus_mySet_bug test_myCash_minus_mySet_bug.cpp)
target_compile_options(pokerth_test_myCash_minus_mySet_bug PRIVATE -Wall -Wextra)
add_test(NAME myCash_minus_mySet_bug COMMAND pokerth_test_myCash_minus_mySet_bug)

# Test: myCash_minus_mySet_flopEngine3
add_executable(pokerth_test_myCash_minus_mySet_flopEngine3 test_myCash_minus_mySet_flopEngine3.cpp)
target_compile_options(pokerth_test_myCash_minus_mySet_flopEngine3 PRIVATE -Wall -Wextra)
add_test(NAME myCash_minus_mySet_flopEngine3 COMMAND pokerth_test_myCash_minus_mySet_flopEngine3)

# Test: myCash_mySet_fix
add_executable(pokerth_test_myCash_mySet_fix test_myCash_mySet_fix.cpp)
target_compile_options(pokerth_test_myCash_mySet_fix PRIVATE -Wall -Wextra)
add_test(NAME myCash_mySet_fix COMMAND pokerth_test_myCash_mySet_fix)

# Test: myLastRelativeSet_bug
add_executable(pokerth_test_myLastRelativeSet_bug test_myLastRelativeSet_bug.cpp)
target_compile_options(pokerth_test_myLastRelativeSet_bug PRIVATE -Wall -Wextra)
add_test(NAME myLastRelativeSet_bug COMMAND pokerth_test_myLastRelativeSet_bug)

# Test: mySet_allin_bug
add_executable(pokerth_test_mySet_allin_bug test_mySet_allin_bug.cpp)
target_compile_options(pokerth_test_mySet_allin_bug PRIVATE -Wall -Wextra)
add_test(NAME mySet_allin_bug COMMAND pokerth_test_mySet_allin_bug)

# Test: mySet_bet_bug
add_executable(pokerth_test_mySet_bet_bug test_mySet_bet_bug.cpp)
target_compile_options(pokerth_test_mySet_bet_bug PRIVATE -Wall -Wextra)
add_test(NAME mySet_bet_bug COMMAND pokerth_test_mySet_bet_bug)

# Test: mySet_greater_call_bug
add_executable(pokerth_test_mySet_greater_call_bug test_mySet_greater_call_bug.cpp)
target_compile_options(pokerth_test_mySet_greater_call_bug PRIVATE -Wall -Wextra)
add_test(NAME mySet_greater_call_bug COMMAND pokerth_test_mySet_greater_call_bug)

# Test: mySet_greatest_cash_zero
add_executable(pokerth_test_mySet_greatest_cash_zero test_mySet_greatest_cash_zero.cpp)
target_compile_options(pokerth_test_mySet_greatest_cash_zero PRIVATE -Wall -Wextra)
add_test(NAME mySet_greatest_cash_zero COMMAND pokerth_test_mySet_greatest_cash_zero)

# Test: myavatarlabel_rating_oob_bug
add_executable(pokerth_test_myavatarlabel_rating_oob_bug test_myavatarlabel_rating_oob_bug.cpp)
target_compile_options(pokerth_test_myavatarlabel_rating_oob_bug PRIVATE -Wall -Wextra)
add_test(NAME myavatarlabel_rating_oob_bug COMMAND pokerth_test_myavatarlabel_rating_oob_bug)

# Test: mymessage_show_bug
add_executable(pokerth_test_mymessage_show_bug test_mymessage_show_bug.cpp)
target_compile_options(pokerth_test_mymessage_show_bug PRIVATE -Wall -Wextra)
add_test(NAME mymessage_show_bug COMMAND pokerth_test_mymessage_show_bug)

# Test: mysqlpp_stoi_bug
add_executable(pokerth_test_mysqlpp_stoi_bug test_mysqlpp_stoi_bug.cpp)
target_compile_options(pokerth_test_mysqlpp_stoi_bug PRIVATE -Wall -Wextra)
add_test(NAME mysqlpp_stoi_bug COMMAND pokerth_test_mysqlpp_stoi_bug)

# Test: mysqlpp_uint_narrowing_bug
add_executable(pokerth_test_mysqlpp_uint_narrowing_bug test_mysqlpp_uint_narrowing_bug.cpp)
target_compile_options(pokerth_test_mysqlpp_uint_narrowing_bug PRIVATE -Wall -Wextra)
add_test(NAME mysqlpp_uint_narrowing_bug COMMAND pokerth_test_mysqlpp_uint_narrowing_bug)

# Test: netpacketvalidator_signed_unsigned
add_executable(pokerth_test_netpacketvalidator_signed_unsigned test_netpacketvalidator_signed_unsigned.cpp)
target_compile_options(pokerth_test_netpacketvalidator_signed_unsigned PRIVATE -Wall -Wextra)
add_test(NAME netpacketvalidator_signed_unsigned COMMAND pokerth_test_netpacketvalidator_signed_unsigned)

# Test: netpacketvalidator_signedunsigned_bug
add_executable(pokerth_test_netpacketvalidator_signedunsigned_bug test_netpacketvalidator_signedunsigned_bug.cpp)
target_compile_options(pokerth_test_netpacketvalidator_signedunsigned_bug PRIVATE -Wall -Wextra)
add_test(NAME netpacketvalidator_signedunsigned_bug COMMAND pokerth_test_netpacketvalidator_signedunsigned_bug)

# Test: netpacketvalidator_upper_bound_bug
add_executable(pokerth_test_netpacketvalidator_upper_bound_bug test_netpacketvalidator_upper_bound_bug.cpp)
target_compile_options(pokerth_test_netpacketvalidator_upper_bound_bug PRIVATE -Wall -Wextra)
add_test(NAME netpacketvalidator_upper_bound_bug COMMAND pokerth_test_netpacketvalidator_upper_bound_bug)

# Test: new_bet_hunt_bug
add_executable(pokerth_test_new_bet_hunt_bug test_new_bet_hunt_bug.cpp)
target_compile_options(pokerth_test_new_bet_hunt_bug PRIVATE -Wall -Wextra)
add_test(NAME new_bet_hunt_bug COMMAND pokerth_test_new_bet_hunt_bug)

# Test: new_bet_mySet_bug
add_executable(pokerth_test_new_bet_mySet_bug test_new_bet_mySet_bug.cpp)
target_compile_options(pokerth_test_new_bet_mySet_bug PRIVATE -Wall -Wextra)
add_test(NAME new_bet_mySet_bug COMMAND pokerth_test_new_bet_mySet_bug)

# Test: new_edge_case
add_executable(pokerth_test_new_edge_case test_new_edge_case.cpp)
target_compile_options(pokerth_test_new_edge_case PRIVATE -Wall -Wextra)
add_test(NAME new_edge_case COMMAND pokerth_test_new_edge_case)

# Test: nick_autocomplete_stale_match_oob
add_executable(pokerth_test_nick_autocomplete_stale_match_oob test_nick_autocomplete_stale_match_oob.cpp)
target_compile_options(pokerth_test_nick_autocomplete_stale_match_oob PRIVATE -Wall -Wextra)
add_test(NAME nick_autocomplete_stale_match_oob COMMAND pokerth_test_nick_autocomplete_stale_match_oob)

# Test: notify_restart_deadline_bug
add_executable(pokerth_test_notify_restart_deadline_bug test_notify_restart_deadline_bug.cpp)
target_compile_options(pokerth_test_notify_restart_deadline_bug PRIVATE -Wall -Wextra)
add_test(NAME notify_restart_deadline_bug COMMAND pokerth_test_notify_restart_deadline_bug)

# Test: playerdata_timestamp_narrowing_bug
add_executable(pokerth_test_playerdata_timestamp_narrowing_bug test_playerdata_timestamp_narrowing_bug.cpp)
target_compile_options(pokerth_test_playerdata_timestamp_narrowing_bug PRIVATE -Wall -Wextra)
add_test(NAME playerdata_timestamp_narrowing_bug COMMAND pokerth_test_playerdata_timestamp_narrowing_bug)

# Test: players_turn_unique_id_bug
add_executable(pokerth_test_players_turn_unique_id_bug test_players_turn_unique_id_bug.cpp)
target_compile_options(pokerth_test_players_turn_unique_id_bug PRIVATE -Wall -Wextra)
add_test(NAME players_turn_unique_id_bug COMMAND pokerth_test_players_turn_unique_id_bug)

# Test: preflop_bet_bug
add_executable(pokerth_test_preflop_bet_bug test_preflop_bet_bug.cpp)
target_compile_options(pokerth_test_preflop_bet_bug PRIVATE -Wall -Wextra)
add_test(NAME preflop_bet_bug COMMAND pokerth_test_preflop_bet_bug)

# Test: preflop_double_deduction_eval_bug
add_executable(pokerth_test_preflop_double_deduction_eval_bug test_preflop_double_deduction_eval_bug.cpp)
target_compile_options(pokerth_test_preflop_double_deduction_eval_bug PRIVATE -Wall -Wextra)
add_test(NAME preflop_double_deduction_eval_bug COMMAND pokerth_test_preflop_double_deduction_eval_bug)

# Test: preflop_engine_double_apply_bug
add_executable(pokerth_test_preflop_engine_double_apply_bug test_preflop_engine_double_apply_bug.cpp)
target_compile_options(pokerth_test_preflop_engine_double_apply_bug PRIVATE -Wall -Wextra)
add_test(NAME preflop_engine_double_apply_bug COMMAND pokerth_test_preflop_engine_double_apply_bug)

# Test: preflop_engine_double_bug
add_executable(pokerth_test_preflop_engine_double_bug test_preflop_engine_double_bug.cpp)
target_compile_options(pokerth_test_preflop_engine_double_bug PRIVATE -Wall -Wextra)
add_test(NAME preflop_engine_double_bug COMMAND pokerth_test_preflop_engine_double_bug)

# Test: preflop_engine_set_bug
add_executable(pokerth_test_preflop_engine_set_bug test_preflop_engine_set_bug.cpp)
target_compile_options(pokerth_test_preflop_engine_set_bug PRIVATE -Wall -Wextra)
add_test(NAME preflop_engine_set_bug COMMAND pokerth_test_preflop_engine_set_bug)

# Test: preflop_switchrounds_order_bug
add_executable(pokerth_test_preflop_switchrounds_order_bug test_preflop_switchrounds_order_bug.cpp)
target_compile_options(pokerth_test_preflop_switchrounds_order_bug PRIVATE -Wall -Wextra)
add_test(NAME preflop_switchrounds_order_bug COMMAND pokerth_test_preflop_switchrounds_order_bug)

# Test: rank_limit_invalid_config_bug
add_executable(pokerth_test_rank_limit_invalid_config_bug test_rank_limit_invalid_config_bug.cpp)
target_compile_options(pokerth_test_rank_limit_invalid_config_bug PRIVATE -Wall -Wextra)
add_test(NAME rank_limit_invalid_config_bug COMMAND pokerth_test_rank_limit_invalid_config_bug)

# Test: rejoin_start_dropped_bug
add_executable(pokerth_test_rejoin_start_dropped_bug test_rejoin_start_dropped_bug.cpp)
target_compile_options(pokerth_test_rejoin_start_dropped_bug PRIVATE -Wall -Wextra)
add_test(NAME rejoin_start_dropped_bug COMMAND pokerth_test_rejoin_start_dropped_bug)

# Test: river_engine3_call_double_bug
add_executable(pokerth_test_river_engine3_call_double_bug test_river_engine3_call_double_bug.cpp)
target_compile_options(pokerth_test_river_engine3_call_double_bug PRIVATE -Wall -Wextra)
add_test(NAME river_engine3_call_double_bug COMMAND pokerth_test_river_engine3_call_double_bug)

# Test: safe_get_player_index_bug
add_executable(pokerth_test_safe_get_player_index_bug test_safe_get_player_index_bug.cpp)
target_compile_options(pokerth_test_safe_get_player_index_bug PRIVATE -Wall -Wextra)
add_test(NAME safe_get_player_index_bug COMMAND pokerth_test_safe_get_player_index_bug)

# Test: sbluff_bug
add_executable(pokerth_test_sbluff_bug test_sbluff_bug.cpp)
target_compile_options(pokerth_test_sbluff_bug PRIVATE -Wall -Wextra)
add_test(NAME sbluff_bug COMMAND pokerth_test_sbluff_bug)

# Test: setmyset_bug
add_executable(pokerth_test_setmyset_bug test_setmyset_bug.cpp)
target_compile_options(pokerth_test_setmyset_bug PRIVATE -Wall -Wextra)
add_test(NAME setmyset_bug COMMAND pokerth_test_setmyset_bug)

# Test: setmyset_delta_accumulation_bug
add_executable(pokerth_test_setmyset_delta_accumulation_bug test_setmyset_delta_accumulation_bug.cpp)
target_compile_options(pokerth_test_setmyset_delta_accumulation_bug PRIVATE -Wall -Wextra)
add_test(NAME setmyset_delta_accumulation_bug COMMAND pokerth_test_setmyset_delta_accumulation_bug)

# Test: stale_hand_action
add_executable(pokerth_test_stale_hand_action test_stale_hand_action.cpp)
target_compile_options(pokerth_test_stale_hand_action PRIVATE -Wall -Wextra)
add_test(NAME stale_hand_action COMMAND pokerth_test_stale_hand_action)

# Test: statdata_zero_presence_bug
add_executable(pokerth_test_statdata_zero_presence_bug test_statdata_zero_presence_bug.cpp)
target_compile_options(pokerth_test_statdata_zero_presence_bug PRIVATE -Wall -Wextra)
add_test(NAME statdata_zero_presence_bug COMMAND pokerth_test_statdata_zero_presence_bug)

# Test: test_bet_allin_mySet_bug
add_executable(pokerth_test_test_bet_allin_mySet_bug test_test_bet_allin_mySet_bug.cpp)
target_compile_options(pokerth_test_test_bet_allin_mySet_bug PRIVATE -Wall -Wextra)
add_test(NAME test_bet_allin_mySet_bug COMMAND pokerth_test_test_bet_allin_mySet_bug)

# Test: test_call_allin_mySet_bug
add_executable(pokerth_test_test_call_allin_mySet_bug test_test_call_allin_mySet_bug.cpp)
target_compile_options(pokerth_test_test_call_allin_mySet_bug PRIVATE -Wall -Wextra)
add_test(NAME test_call_allin_mySet_bug COMMAND pokerth_test_test_call_allin_mySet_bug)

# Test: test_raise_allin_mySet_bug
add_executable(pokerth_test_test_raise_allin_mySet_bug test_test_raise_allin_mySet_bug.cpp)
target_compile_options(pokerth_test_test_raise_allin_mySet_bug PRIVATE -Wall -Wextra)
add_test(NAME test_raise_allin_mySet_bug COMMAND pokerth_test_test_raise_allin_mySet_bug)

# Test: timer_timeout_bug
add_executable(pokerth_test_timer_timeout_bug test_timer_timeout_bug.cpp)
target_compile_options(pokerth_test_timer_timeout_bug PRIVATE -Wall -Wextra)
add_test(NAME timer_timeout_bug COMMAND pokerth_test_timer_timeout_bug)

# Test: tls_cipher_list_bug
add_executable(pokerth_test_tls_cipher_list_bug test_tls_cipher_list_bug.cpp)
target_compile_options(pokerth_test_tls_cipher_list_bug PRIVATE -Wall -Wextra)
add_test(NAME tls_cipher_list_bug COMMAND pokerth_test_tls_cipher_list_bug)

# Test: turn_engine3_bet_bug
add_executable(pokerth_test_turn_engine3_bet_bug test_turn_engine3_bet_bug.cpp)
target_compile_options(pokerth_test_turn_engine3_bet_bug PRIVATE -Wall -Wextra)
add_test(NAME turn_engine3_bet_bug COMMAND pokerth_test_turn_engine3_bet_bug)

# Test: turn_engine3_bet_stale_bug
add_executable(pokerth_test_turn_engine3_bet_stale_bug test_turn_engine3_bet_stale_bug.cpp)
target_compile_options(pokerth_test_turn_engine3_bet_stale_bug PRIVATE -Wall -Wextra)
add_test(NAME turn_engine3_bet_stale_bug COMMAND pokerth_test_turn_engine3_bet_stale_bug)

# Test: turn_engine3_call_double_bug
add_executable(pokerth_test_turn_engine3_call_double_bug test_turn_engine3_call_double_bug.cpp)
target_compile_options(pokerth_test_turn_engine3_call_double_bug PRIVATE -Wall -Wextra)
add_test(NAME turn_engine3_call_double_bug COMMAND pokerth_test_turn_engine3_call_double_bug)

# Test: turn_engine3_cash_bug
add_executable(pokerth_test_turn_engine3_cash_bug test_turn_engine3_cash_bug.cpp)
target_compile_options(pokerth_test_turn_engine3_cash_bug PRIVATE -Wall -Wextra)
add_test(NAME turn_engine3_cash_bug COMMAND pokerth_test_turn_engine3_cash_bug)

# Test: turn_river_bet_missing_cash_deduction
add_executable(pokerth_test_turn_river_bet_missing_cash_deduction test_turn_river_bet_missing_cash_deduction.cpp)
target_compile_options(pokerth_test_turn_river_bet_missing_cash_deduction PRIVATE -Wall -Wextra)
add_test(NAME turn_river_bet_missing_cash_deduction COMMAND pokerth_test_turn_river_bet_missing_cash_deduction)

# Test: turn_river_call_missing_cash_debit
add_executable(pokerth_test_turn_river_call_missing_cash_debit test_turn_river_call_missing_cash_debit.cpp)
target_compile_options(pokerth_test_turn_river_call_missing_cash_debit PRIVATE -Wall -Wextra)
add_test(NAME turn_river_call_missing_cash_debit COMMAND pokerth_test_turn_river_call_missing_cash_debit)

# Test: turn_river_engine3_bet_double_bug
add_executable(pokerth_test_turn_river_engine3_bet_double_bug test_turn_river_engine3_bet_double_bug.cpp)
target_compile_options(pokerth_test_turn_river_engine3_bet_double_bug PRIVATE -Wall -Wextra)
add_test(NAME turn_river_engine3_bet_double_bug COMMAND pokerth_test_turn_river_engine3_bet_double_bug)

# Test: urlcheck_esl_path_false_positive
add_executable(pokerth_test_urlcheck_esl_path_false_positive test_urlcheck_esl_path_false_positive.cpp)
target_compile_options(pokerth_test_urlcheck_esl_path_false_positive PRIVATE -Wall -Wextra)
add_test(NAME urlcheck_esl_path_false_positive COMMAND pokerth_test_urlcheck_esl_path_false_positive)

# Test: urlcheck_exception_bypass
add_executable(pokerth_test_urlcheck_exception_bypass test_urlcheck_exception_bypass.cpp)
target_compile_options(pokerth_test_urlcheck_exception_bypass PRIVATE -Wall -Wextra)
add_test(NAME urlcheck_exception_bypass COMMAND pokerth_test_urlcheck_exception_bypass)

# Test: urlcheck_signed_unsigned
add_executable(pokerth_test_urlcheck_signed_unsigned test_urlcheck_signed_unsigned.cpp)
target_compile_options(pokerth_test_urlcheck_signed_unsigned PRIVATE -Wall -Wextra)
add_test(NAME urlcheck_signed_unsigned COMMAND pokerth_test_urlcheck_signed_unsigned)

# Test: urlcheck_singlelabel_bypass
add_executable(pokerth_test_urlcheck_singlelabel_bypass test_urlcheck_singlelabel_bypass.cpp)
target_compile_options(pokerth_test_urlcheck_singlelabel_bypass PRIVATE -Wall -Wextra)
add_test(NAME urlcheck_singlelabel_bypass COMMAND pokerth_test_urlcheck_singlelabel_bypass)

# Test: urlcheck_substring_bypass
add_executable(pokerth_test_urlcheck_substring_bypass test_urlcheck_substring_bypass.cpp)
target_compile_options(pokerth_test_urlcheck_substring_bypass PRIVATE -Wall -Wextra)
add_test(NAME urlcheck_substring_bypass COMMAND pokerth_test_urlcheck_substring_bypass)

# Test: validate_listintrange_bug
add_executable(pokerth_test_validate_listintrange_bug test_validate_listintrange_bug.cpp)
target_compile_options(pokerth_test_validate_listintrange_bug PRIVATE -Wall -Wextra)
add_test(NAME validate_listintrange_bug COMMAND pokerth_test_validate_listintrange_bug)

# Test: websocket_port_upper_bound_bug
add_executable(pokerth_test_websocket_port_upper_bound_bug test_websocket_port_upper_bound_bug.cpp)
target_compile_options(pokerth_test_websocket_port_upper_bound_bug PRIVATE -Wall -Wextra)
add_test(NAME websocket_port_upper_bound_bug COMMAND pokerth_test_websocket_port_upper_bound_bug)
add_subdirectory(src)
add_subdirectory(src/chatcleaner)
add_subdirectory(src/dbofficial)
add_subdirectory(src/gui/qt)
