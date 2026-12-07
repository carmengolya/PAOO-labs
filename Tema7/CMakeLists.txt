# =============================================================================
#  Tema 7 (Lucrare 8) - fire de execuție, semafoare, RAII, smart pointers
#  Structura: include/ (headere) + src/ (surse)
# =============================================================================
cmake_minimum_required(VERSION 3.10)

project(Tema7 VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Opțiune: încearcă să copieze un std::unique_ptr -> eroare de compilare
option(DEMO_COPIERE_UNIQUE_PTR "Copiaza un unique_ptr (eroare)" OFF)

# Biblioteca de fire a sistemului (pthread pe Linux)
find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# 1) Biblioteca STATICĂ: semafor, jurnal, LED, planificator
# ---------------------------------------------------------------------------
add_library(planificator STATIC
    src/semafor.cpp
    src/jurnal.cpp
    src/led.cpp
    src/planificator.cpp)

target_include_directories(planificator PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# PUBLIC: și executabilul primește automat Threads::Threads la link
target_link_libraries(planificator PUBLIC Threads::Threads)

# ---------------------------------------------------------------------------
# 2) Executabilul demonstrativ
# ---------------------------------------------------------------------------
add_executable(tema7 src/main.cpp)
target_link_libraries(tema7 PRIVATE planificator)

if(DEMO_COPIERE_UNIQUE_PTR)
    target_compile_definitions(tema7 PRIVATE DEMO_COPIERE_UNIQUE_PTR)
endif()

foreach(t planificator tema7)
    if(MSVC)
        target_compile_options(${t} PRIVATE /W4)
    else()
        target_compile_options(${t} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()
