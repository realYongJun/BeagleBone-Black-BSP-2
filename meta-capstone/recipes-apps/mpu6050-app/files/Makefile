CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic -std=c11
LDFLAGS ?=
PREFIX ?= /usr

.PHONY: all clean install
all: mpu6050-app

mpu6050-app: main.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $< $(LDFLAGS)

install: mpu6050-app
	install -Dm755 mpu6050-app $(DESTDIR)$(PREFIX)/bin/mpu6050-app

clean:
	rm -f mpu6050-app
