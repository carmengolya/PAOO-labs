# =============================================================================
#  Tema 6 (Lucrare 7) - operatori, moștenire, namespaces
#  Structura: include/ (headere) + src/ (surse)
# =============================================================================
cmake_minimum_required(VERSION 3.10)

project(Tema6 VERSION 1.0 LANGUAGES CXX)

# C++17 (pentru namespace-urile imbricate scrise "geometrie::util")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Opțiune: încearcă să instanțieze clasa abstractă Forma -> eroare de compilare
option(DEMO_CLASA_ABSTRACTA "Instantiaza clasa abstracta Forma (eroare)" OFF)

# ---------------------------------------------------------------------------
# 1) Biblioteca STATICĂ cu clasele (tot în afară de main.cpp)
# ---------------------------------------------------------------------------
add_library(geometrie STATIC
    src/punct.cpp
    src/forma.cpp
    src/cerc.cpp
    src/dreptunghi.cpp
    src/poligon.cpp)

# PUBLIC: și biblioteca, și cine o folosește văd folderul include/
target_include_directories(geometrie PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# ---------------------------------------------------------------------------
# 2) Executabilul demonstrativ
# ---------------------------------------------------------------------------
add_executable(tema6 src/main.cpp)

# Link cu biblioteca; include/ vine automat (e PUBLIC în bibliotecă)
target_link_libraries(tema6 PRIVATE geometrie)

if(DEMO_CLASA_ABSTRACTA)
    target_compile_definitions(tema6 PRIVATE DEMO_CLASA_ABSTRACTA)
endif()

# Avertismente pentru ambele target-uri
foreach(t geometrie tema6)
    if(MSVC)
        target_compile_options(${t} PRIVATE /W4)
    else()
        target_compile_options(${t} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()
