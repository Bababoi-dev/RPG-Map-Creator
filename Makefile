.PHONY: all clean client server

QT_PREFIX ?= /usr

all:
	$(MAKE) -C build -f Makefile all

clean:
	$(MAKE) -C build -f Makefile clean

client:
	cmake -S src/client -B build_qt -DCMAKE_PREFIX_PATH=$(QT_PREFIX)
	cmake --build build_qt

server:
	$(MAKE) -C build -f Makefile server
