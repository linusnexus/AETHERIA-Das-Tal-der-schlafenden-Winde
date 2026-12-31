cmake_minimum_required(VERSION 3.20)
project(AetheriaTests CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CORE ${CMAKE_CURRENT_SOURCE_DIR}/../Source/AetheriaCore)
file(GLOB_RECURSE CORE_SRC CONFIGURE_DEPENDS ${CORE}/Private/*.cpp)
list(FILTER CORE_SRC EXCLUDE REGEX "AetheriaCoreModule")
add_library(aethercore STATIC ${CORE_SRC})
target_include_directories(aethercore PUBLIC ${CORE}/Public)
if(MSVC)
  target_compile_options(aethercore PRIVATE /W4 /wd4100 /wd4244 /wd4267 /utf-8)
else()
  # gleiche Randbedingungen wie in Unreal: keine Exceptions, kein RTTI, keine Verschattung
  target_compile_options(aethercore PRIVATE -Wall -Wextra -Wshadow -Werror -Wno-misleading-indentation -fno-exceptions -fno-rtti)
endif()
find_package(Threads REQUIRED)
target_link_libraries(aethercore PUBLIC Threads::Threads)
add_executable(aether_dump tools/dump.cpp)
target_link_libraries(aether_dump aethercore)
# Reihenfolge der alten Tests bleibt; neue Dateien *_tests.cpp (auch in wardens/, regions/, arms/) kommen von selbst dazu
set(TEST_SRC
  world_tests.cpp
  move_tests.cpp
  game_tests.cpp
  sound_tests.cpp
  show_tests.cpp
  ui_tests.cpp
  net_tests.cpp
  band_tests.cpp
  gondel_tests.cpp
  craft_tests.cpp
  power_tests.cpp
  adit_tests.cpp
  parcel_tests.cpp
  weave_tests.cpp
  realm_tests.cpp
  boss_tests.cpp
  aurelion_tests.cpp
  story_tests.cpp
  grove_tests.cpp
  fauna_tests.cpp
  body_tests.cpp
  pelt_tests.cpp
  fight_tests.cpp
  clay_tests.cpp
  bath_tests.cpp
  save_tests.cpp
  folk_tests.cpp
  errand_tests.cpp
  tale_tests.cpp)
file(GLOB NEW_TESTS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS *_tests.cpp wardens/*_tests.cpp regions/*_tests.cpp arms/*_tests.cpp)
list(REMOVE_ITEM NEW_TESTS ${TEST_SRC})
add_executable(aether_tests main.cpp paths.cpp ${TEST_SRC} ${NEW_TESTS})
target_include_directories(aether_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(aether_tests aethercore)
if(EMSCRIPTEN)
  # Nur der Node-Testleser braucht Zugriff auf Quelldateien und alte Spielstaende.
  target_link_options(aether_tests PRIVATE -sENVIRONMENT=node -sNODERAWFS=1
    -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4GB -sSTACK_SIZE=8388608 -sEXIT_RUNTIME=1)
endif()
# Pfade nur dort, wo sie gebraucht werden: sonst uebersetzt jede Arbeitskopie alle Tests neu
set_source_files_properties(paths.cpp ladezeit_tests.cpp save_tests.cpp sound_tests.cpp story_tests.cpp world_tests.cpp PROPERTIES COMPILE_DEFINITIONS
  "AETHER_SRC=\"${CORE}/Private\";AETHER_DOCS=\"${CMAKE_CURRENT_SOURCE_DIR}/../Docs\";AETHER_SAVES=\"${CMAKE_CURRENT_SOURCE_DIR}/saves\"")
enable_testing()
add_test(NAME kern COMMAND aether_tests)
add_executable(aether_atlas tools/atlas.cpp)
target_link_libraries(aether_atlas aethercore)
add_executable(aether_poses tools/poses.cpp)
target_link_libraries(aether_poses aethercore)
add_executable(aether_scene tools/scene.cpp)
target_link_libraries(aether_scene aethercore)
add_executable(aether_scene_ui tools/scene_ui.cpp)
target_link_libraries(aether_scene_ui aethercore)
add_executable(aether_licht tools/licht.cpp)
target_link_libraries(aether_licht aethercore)
add_executable(aether_sound tools/sound.cpp)
target_link_libraries(aether_sound aethercore)
add_executable(aether_ui tools/ui.cpp)
target_link_libraries(aether_ui aethercore)
add_executable(aether_flora tools/flora.cpp)
target_link_libraries(aether_flora aethercore)
add_executable(aether_landkarte tools/landkarte.cpp)
target_link_libraries(aether_landkarte aethercore)
add_executable(aether_koerper tools/koerper.cpp)
target_link_libraries(aether_koerper aethercore)
add_executable(aether_leben EXCLUDE_FROM_ALL tools/leben.cpp) # Plaetze fuer die Dinge in den Stuben und Hoefen der Doerfer
target_include_directories(aether_leben PRIVATE ${CORE}/Private)
target_link_libraries(aether_leben aethercore)
add_executable(aether_haare tools/haare.cpp)
target_link_libraries(aether_haare aethercore)
add_executable(aether_kleid tools/kleid.cpp)
target_link_libraries(aether_kleid aethercore)

# Unreal-Schicht gegen den Nachbau in unreal/shim (nur Clang/GCC): streng uebersetzen und ausfuehren
find_package(Python3 COMPONENTS Interpreter)
if(NOT MSVC AND Python3_FOUND)
  set(UE ${CMAKE_CURRENT_SOURCE_DIR}/../Source/Aetheria)
  set(SHIM ${CMAKE_CURRENT_BINARY_DIR}/shim)
  file(GLOB UE_SRC CONFIGURE_DEPENDS ${UE}/Private/*.cpp)
  list(FILTER UE_SRC EXCLUDE REGEX "AetheriaModule")
  file(GLOB UE_HDR CONFIGURE_DEPENDS ${UE}/Public/*.h ${UE}/Private/*.h)
  execute_process(COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/unreal/uht.py ${SHIM} RESULT_VARIABLE UHT_OK)
  if(NOT UHT_OK EQUAL 0)
    message(FATAL_ERROR "uht.py meldet Fehler in Source/Aetheria")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${UE_SRC} ${UE_HDR} unreal/uht.py)
  file(GLOB UE_GEN ${SHIM}/*.gen.cpp)
  add_library(aetherue STATIC ${UE_SRC} ${UE_GEN} unreal/shim/Shim.cpp)
  target_include_directories(aetherue PUBLIC ${UE}/Public ${UE}/Private)
  target_include_directories(aetherue SYSTEM PUBLIC unreal/shim ${SHIM})
  target_link_libraries(aetherue PUBLIC aethercore)
  target_compile_options(aetherue PRIVATE -Wall -Wextra -Wshadow -Werror -Wno-unused-parameter -Wno-misleading-indentation -fno-exceptions)
  add_executable(aether_unreal_tests main.cpp unreal/layer_tests.cpp)
  target_link_libraries(aether_unreal_tests aetherue)
  target_compile_definitions(aether_unreal_tests PRIVATE AETHER_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/..")
  add_test(NAME unreal_schicht COMMAND aether_unreal_tests)
endif()
# Ladezeit je Abschnitt und Pruefsumme der Welt, uebersetzt dieselbe Web/spiel.cpp wie der Browser
if(NOT EMSCRIPTEN AND NOT MSVC)
  add_executable(aether_ladezeit tools/ladezeit.cpp)
  target_include_directories(aether_ladezeit PRIVATE tools/browserersatz)
  target_link_libraries(aether_ladezeit aethercore)
endif()
