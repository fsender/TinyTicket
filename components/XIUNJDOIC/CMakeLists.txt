# Esp-idf component requires this file.
# Even Arduino IDE will ignore it.
file(GLOB XIUNJDOIC_SRCS
  src/*.c
)
set(XIUNJDOIC_DIRS
    src
)
idf_component_register(SRCS ${XIUNJDOIC_SRCS}
                      INCLUDE_DIRS "." ${XIUNJDOIC_DIRS}
                      REQUIRES led_strip
                      )
#spi flash for read chip