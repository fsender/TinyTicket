file(GLOB TTWWZZ_MAIN_SRCS
    *.cpp
    *.c
    ./gfx/*.c
    ./gfx/*.cpp
    ./lcszp/*.c
    ./server/*.cpp
    ./timelib/*.cpp
)
set(TTWWZZ_MAIN_DIRS
    ./gfx
    ./lcszp
    ./server
    ./timelib
)
idf_component_register(
    SRCS ${TTWWZZ_MAIN_SRCS}
    INCLUDE_DIRS "" ${TTWWZZ_MAIN_DIRS}
)
