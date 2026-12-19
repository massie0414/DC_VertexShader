TARGET = vertex_shader.elf
OBJS = main.o vertex_shader.o hud.o
CFLAGS += -Wall -Wextra -O2

.PHONY: all clean run cdi
.DELETE_ON_ERROR:
all: $(TARGET)

include $(KOS_BASE)/Makefile.rules

$(TARGET): $(OBJS)
	kos-cc -o $@ $^

$(OBJS): vertex_shader.h
main.o hud.o: hud.h

run: $(TARGET)
	$(KOS_LOADER) $<

# DreamSDK の同梱ツールで MIL-CD (audio/data) を作る。
DISC_TOOLS = /opt/dreamsdk/tools/bdreams/tools
cdi: vertex_shader.cdi

build/disc/1ST_READ.BIN: $(TARGET)
	mkdir -p build/disc
	kos-objcopy -O binary $< build/vertex_shader.bin
	$(KOS_BASE)/utils/scramble/scramble build/vertex_shader.bin $@

build/IP.BIN: Makefile
	mkdir -p build
	$(KOS_BASE)/utils/makeip/makeip -f -g "DC VERTEX SHADER" -b 1ST_READ.BIN $@

vertex_shader.cdi: build/disc/1ST_READ.BIN build/IP.BIN
	$(DISC_TOOLS)/mkisofs -C 0,11702 -V DC_VERTEX_SHADER -G build/IP.BIN -o build/disc.iso build/disc
	$(DISC_TOOLS)/cdi4dc build/disc.iso $@

clean:
	$(RM) $(OBJS) $(TARGET) vertex_shader.cdi build/disc.iso build/IP.BIN \
	    build/vertex_shader.bin build/disc/1ST_READ.BIN
