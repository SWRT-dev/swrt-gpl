# conf.mk
# project build/install configs
# wcm, 2009.09.14 - 2013.01.08
# ===

## build configuration, standard gcc + libc:
CC ?= gcc
CFLAGS ?= -Wall -Wextra -Wshadow -DNDEBUG -O2
#CFLAGS = -Wall -Wextra -Wshadow -O2

LDFLAGS ?= -Wl,--gc-sections

ifeq ($(SWRT_SDK),y)
CFLAGS += -fPIC
else
CFLAGS += -static
LDFLAGS += -static
endif

## build configuration, dietlibc:
#CC = diet -Os gcc
#CFLAGS = -Wall -Wextra -Wshadow -DNDEBUG

## strip configuration
STRIP ?= strip
#STRIP = /some/other/stripper

AR ?= ar
RANLIB ?= ranlib

## install configuration:
BINDIR = /usr/bin
SBINDIR = /usr/sbin
MANDIR  = /usr/share/man

### EOF (conf.mk)
