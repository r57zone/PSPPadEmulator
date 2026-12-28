TARGET = psppad
OBJS = main.o ui.o ../common/mapping.o ../common/reports.o ../common/control.o PadUsb.o

CFLAGS = -O2 -G0 -Wall
ASFLAGS = $(CFLAGS)

LIBS = -lpsppower -lpspsdk

EXTRA_TARGETS = EBOOT.PBP
EXTRA_CLEAN = PadUsb.S
PSP_EBOOT_TITLE = PSP Pad Emulator
PSP_EBOOT_ICON = ../../assets/ICON0.PNG

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

PadUsb.S: ../prx/exports.exp
	psp-build-exports -s $<
	rm -f syslib.S
