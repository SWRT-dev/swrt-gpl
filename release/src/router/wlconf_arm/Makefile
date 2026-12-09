include $(TOP)/.config
CFLAGS	+= -s -DBCMWPA2 -fpic -ffunction-sections -fdata-sections -Wl,--gc-sections -DBCMDBG
LDFLAGS	+= -L$(TOP)/nvram$(BCMEX) -lnvram -L$(TOP)/shared -lshared -ffunction-sections -fdata-sections -Wl,--gc-sections
ifeq ($(RTCONFIG_DHDAP),y)
CFLAGS += -D__CONFIG_DHDAP__
endif
CFLAGS += -D$(BUILD_NAME)
ifeq ($(RTCONFIG_HND_ROUTER),y)
OBJS := wlconf_hnd.c
else
OBJS := wlconf.c
endif
CFLAGS	+= -I. -I$(TOP)/shared -Wall -I$(SRCBASE)/include -I$(SRCBASE)/shared/bcmwifi/include -I$(SRCBASE)/common/include
#CFLAGS +=  -I$(LINUXDIR)/brcm/$(ARCH)/include -I$(LINUXDIR)/brcm/$(ARCH)/common/include  -I$(LINUXDIR)/brcm/$(ARCH)/shared/bcmwifi/include

all:
	$(CC) -o wlconf $(OBJS) $(CFLAGS) $(LDFLAGS)

clean:
	rm -f wlconf

install: all
	install -d $(INSTALLDIR)/usr/sbin
	install wlconf $(INSTALLDIR)/usr/sbin
	$(STRIP) $(INSTALLDIR)/usr/sbin/wlconf
