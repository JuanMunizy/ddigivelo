cmake_minimum_required(VERSION 3.20)

project(digimon_battle_speed LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Reprodução opcional com MSVC. O build usado no pacote drop-in é feito com
# o MinGW portátil incluído (tools/build_plugin.ps1), sem exigir Visual Studio.
add_library(BattleSpeedPlugin SHARED src/BattleSpeedPlugin.c)

target_compile_options(BattleSpeedPlugin PRIVATE
    $<$<C_COMPILER_ID:MSVC>:/W4 /utf-8>
)

target_compile_definitions(BattleSpeedPlugin PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    UNICODE
    _UNICODE
    _CRT_SECURE_NO_WARNINGS
)

set_target_properties(BattleSpeedPlugin PROPERTIES
    OUTPUT_NAME "BattleSpeedPlugin"
    PREFIX ""
)
