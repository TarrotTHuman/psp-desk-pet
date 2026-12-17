TARGET = deskpet
OBJS = main.o
BUILD_PRX = 1
PSP_FW_VERSION = 660

CFLAGS = -O2 -G0 -Wall $(shell psp-pkg-config --cflags SDL2_image sdl2)
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)
LIBS = $(shell psp-pkg-config --libs SDL2_image sdl2) -lpspgu

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSP Desk Pet

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
PSPSDK_LIBS += -lpspnet_inet -lpsputility
