TARGET = garda
OBJS = main.o
CFLAGS = -O2 -G0 -Wall
LIBS = -lpspctrl
BUILD_PRX = 1
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Garda Arena
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
