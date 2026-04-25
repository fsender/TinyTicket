# Esp-idf component requires this file.
# Even Arduino IDE will ignore it.
file(GLOB GUY_BUTTON_SRCS
  src/*.cpp
)
set(GUY_BUTTON_DIRS
    src
)
idf_component_register(SRCS ${GUY_BUTTON_SRCS}
                      INCLUDE_DIRS "." ${GUY_BUTTON_DIRS}
                      REQUIRES arduino-esp32
                      )
#spi flash for read chip