TARGET = padusb
OBJS = main.o usbdesc.o reports_k.o exports.o

INCDIR =
CFLAGS = -O2 -G0 -Wall -fno-builtin-printf
ASFLAGS = $(CFLAGS)

BUILD_PRX = 1
PRX_EXPORTS = exports.exp
USE_KERNEL_LIBC = 1
USE_KERNEL_LIBS = 1

LIBDIR =
LDFLAGS = -nostartfiles
LIBS = -lpspusbbus_driver -lpspusb_driver -lpspctrl_driver -lpspdisplay_driver

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
