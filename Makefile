CC = arm-linux-gnueabihf-gcc
App/Breakdeck/breakdeck_libretro.so: core.c kit.h
	$(CC) -std=c99 -O2 -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fPIC -shared -o $@ core.c
kit.h: kit.py
	python3 kit.py
