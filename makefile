EE_BIN = POCKETCIV.ELF
EE_OBJS = main.o
EE_LIBS = -lkernel -lpad -ldma -lgraph -lpacket -lmc

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS) PocketCiv-PS2.iso
	rm -rf iso_root

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
