include ../common.mak

SC_ARCH=armng
ifeq ($(RTCONFIG_LANTIQ),y)
SC_ARCH=mips
else ifeq ($(or $(RTCONFIG_RALINK_MT7621),$(RTCONFIG_RALINK_EN7561)),y)
SC_ARCH=mipsle
else ifeq ($(or $(RTCONFIG_SOC_IPQ50XX),$(RTCONFIG_SOC_IPQ53XX),$(RTCONFIG_MT798X),$(AARCH64),$(MUSL64)),y)
SC_ARCH=arm64
else ifeq ($(BRCM_CHIP),$(or 4908,4912,4916,6813,6765,6766))
SC_ARCH=arm64
else ifeq ($(BUILD_NAME), $(filter $(BUILD_NAME), RT-AC68U RT-AC88U RT-AC3100 RT-AC3200 RT-AC5300))
SC_ARCH=arm
else ifeq ($(or $(RTCONFIG_BCM_7114),$(RTCONFIG_BCM7),$(RTCONFIG_BCM4708)),y)
SC_ARCH=arm
endif

CFLAGS += -I$(TOP)/shared -I$(SRCBASE)/include
ifeq ($(RTCONFIG_BCMARM),y)
CFLAGS += -I$(SRCBASE)/shared/bcmwifi/include
endif
CFLAGS += -I$(TOP)/openssl/include
LDFLAGS = -L$(TOP_PLATFORM)/nvram${BCMEX}${EX7} -lnvram -L$(TOP)/shared -lshared -lcrypt -ldl
LDFLAGS += -L$(TOP)/openssl -lcrypto -lssl $(if $(or $(RTCONFIG_OPENSSL11),$(RTCONFIG_OPENSSL3)),-lpthread,) $(if $(RTCONFIG_OPENSSL3),-latomic,)
LDFLAGS += $(EXTRA_LDFLAGS)
ifeq ($(HND_ROUTER),y)
LDFLAGS += -L$(TOP_PLATFORM)/wlcsm -lwlcsm
endif

#export SC_BUILD=y
all: versioncmp base64_encode resolveip sc_auth

versioncmp:
	$(CC) versioncmp.c -o versioncmp
	$(STRIP) versioncmp

base64_encode:
	$(CC) base64.c -o base64_encode
	$(STRIP) base64_encode

resolveip:
	$(CC) resolveip.c -o resolveip
	$(STRIP) resolveip

sc_auth:
	@$(CC) $(LDFLAGS) $(CFLAGS) sc_auth.c -o sc_auth
	$(STRIP) sc_auth

install:
	install -d $(INSTALLDIR)/usr/sbin
	install -d $(INSTALLDIR)/lib
	install -d $(INSTALLDIR)/usr/bin
	install -d $(INSTALLDIR)/usr/share
	install -d $(INSTALLDIR)/usr/lib
ifeq ($(SWRT_NAME), $(filter $(SWRT_NAME), K3))
	install -d $(INSTALLDIR)/mcu
endif
	install -d $(INSTALLDIR)/rom/etc
ifeq ($(HND_ROUTER), y)
	install -d $(INSTALLDIR)/www/www
	install -d $(INSTALLDIR)/www/www/js
	install -d $(INSTALLDIR)/www/www/res
else
	install -d $(INSTALLDIR)/www
	install -d $(INSTALLDIR)/www/js
	install -d $(INSTALLDIR)/www/res
endif
	install -d $(INSTALLDIR)/rom/etc/softcenter
	install -d $(INSTALLDIR)/rom/etc/softcenter/bin
	install -d $(INSTALLDIR)/rom/etc/softcenter/res
	install -d $(INSTALLDIR)/rom/etc/softcenter/res/layer
	install -d $(INSTALLDIR)/rom/etc/softcenter/res/layer/mobile
	install -d $(INSTALLDIR)/rom/etc/softcenter/res/layer/mobile/need
	install -d $(INSTALLDIR)/rom/etc/softcenter/res/layer/theme
	install -d $(INSTALLDIR)/rom/etc/softcenter/res/layer/theme/default
	install -d $(INSTALLDIR)/rom/etc/softcenter/webs
	install -d $(INSTALLDIR)/rom/etc/softcenter/perp
	install -d $(INSTALLDIR)/rom/etc/softcenter/scripts
	install -d $(INSTALLDIR)/rom/etc/softcenter/ROG/res
# softcenter
	install -m 0755 versioncmp $(INSTALLDIR)/usr/sbin
	install -m 0755 base64_encode $(INSTALLDIR)/usr/sbin
	install -m 0755 resolveip $(INSTALLDIR)/usr/sbin
	install -m 0755 sc_auth $(INSTALLDIR)/usr/sbin
	install -m 0755 softcenter/automount.sh $(INSTALLDIR)/rom/etc/softcenter
#	install -m 0755 softcenter/bin_arch/$(SC_ARCH)/jq $(INSTALLDIR)/rom/etc/softcenter/bin
#	install -m 0755 softcenter/bin_arch/$(SC_ARCH)/sc_auth $(INSTALLDIR)/rom/etc/softcenter/bin
	install -m 0755 softcenter/bin/softcenter.sh $(INSTALLDIR)/rom/etc/softcenter/bin
	install -m 0755 softcenter/bin/softcenter-mount.sh $(INSTALLDIR)/rom/etc/softcenter/bin
	install -m 0755 softcenter/bin/softcenter-net.sh $(INSTALLDIR)/rom/etc/softcenter/bin
	install -m 0755 softcenter/bin/softcenter-wan.sh $(INSTALLDIR)/rom/etc/softcenter/bin
	install -m 0755 softcenter/bin/softcenter-services.sh $(INSTALLDIR)/rom/etc/softcenter/bin
	install -m 0755 softcenter/bin/softcenter-unmount.sh $(INSTALLDIR)/rom/etc/softcenter/bin
	install -m 0755 softcenter/res/sc1CN.json $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/sc1EN.json $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/sc1TW.json $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/icon-default.png $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/swrt.png $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/eva.png $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/upgrade.png $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/softcenter.js $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/softcenter_asus.css $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/softcenter_rog.css $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/softcenter_ts.css $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/softcenter_tuf.css $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/softcenter_swrt.css $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/proceding.gif $(INSTALLDIR)/rom/etc/softcenter/res
	install -m 0755 softcenter/res/layer/layer.js $(INSTALLDIR)/rom/etc/softcenter/res/layer
	install -m 0755 softcenter/res/layer/mobile/layer.js $(INSTALLDIR)/rom/etc/softcenter/res/layer/mobile
	install -m 0755 softcenter/res/layer/mobile/need/layer.css $(INSTALLDIR)/rom/etc/softcenter/res/layer/mobile/need
	install -m 0755 softcenter/res/layer/theme/default/icon.png $(INSTALLDIR)/rom/etc/softcenter/res/layer/theme/default
	install -m 0755 softcenter/res/layer/theme/default/icon-ext.png $(INSTALLDIR)/rom/etc/softcenter/res/layer/theme/default
	install -m 0755 softcenter/res/layer/theme/default/layer.css $(INSTALLDIR)/rom/etc/softcenter/res/layer/theme/default
	install -m 0755 softcenter/res/layer/theme/default/loading-0.gif $(INSTALLDIR)/rom/etc/softcenter/res/layer/theme/default
	install -m 0755 softcenter/res/layer/theme/default/loading-1.gif $(INSTALLDIR)/rom/etc/softcenter/res/layer/theme/default
	install -m 0755 softcenter/res/layer/theme/default/loading-2.gif $(INSTALLDIR)/rom/etc/softcenter/res/layer/theme/default
	install -m 0755 softcenter/webs/Main_Soft_center.asp $(INSTALLDIR)/rom/etc/softcenter/webs
	install -m 0755 softcenter/webs/Main_Soft_setting.asp $(INSTALLDIR)/rom/etc/softcenter/webs
	install -m 0755 softcenter/scripts/base.sh $(INSTALLDIR)/rom/etc/softcenter/scripts
	install -m 0755 softcenter/scripts/dummy_script.sh $(INSTALLDIR)/rom/etc/softcenter/scripts
	install -m 0755 softcenter/scripts/ks_app_install.sh $(INSTALLDIR)/rom/etc/softcenter/scripts
	install -m 0755 softcenter/scripts/ks_tar_install.sh $(INSTALLDIR)/rom/etc/softcenter/scripts
	install -m 0755 jffsinit.sh $(INSTALLDIR)/usr/sbin
ifeq ($(SWRT_NAME), $(filter $(SWRT_NAME), K3))
	install -m 0755 mcu/uhmiMsg $(INSTALLDIR)/usr/sbin
	install -m 0644 mcu/app.2.2.120.bin $(INSTALLDIR)/mcu
	install -m 0644 mcu/app.1.2.116.hex $(INSTALLDIR)/mcu
	install -m 0644 mcu/app.1.1.116.hex $(INSTALLDIR)/mcu
	install -m 0755 mcu/phi_speed $(INSTALLDIR)/usr/sbin
	install -m 0755 mcu/libwlcr.so $(INSTALLDIR)/usr/share
	install -m 0755 mcu/uhmi $(INSTALLDIR)/usr/sbin
	install -m 0755 mcu/weather $(INSTALLDIR)/usr/sbin
	install -m 0755 mcu/wl_cr $(INSTALLDIR)/usr/sbin
endif
	install -m 0755 plugin.sh $(INSTALLDIR)/usr/sbin
	install -m 0755 helper.sh $(INSTALLDIR)/usr/sbin
ifeq ($(HND_ROUTER), y)
	install -m 0755 i18n.js $(INSTALLDIR)/www/www/js
	install -m 0755 scCN.json $(INSTALLDIR)/www/www/res
	install -m 0755 scEN.json $(INSTALLDIR)/www/www/res
	install -m 0755 scTW.json $(INSTALLDIR)/www/www/res
	install -m 0755 Softcenter.asp $(INSTALLDIR)/www/www
else
	install -m 0755 i18n.js $(INSTALLDIR)/www/js
	install -m 0755 scCN.json $(INSTALLDIR)/www/res
	install -m 0755 scEN.json $(INSTALLDIR)/www/res
	install -m 0755 scTW.json $(INSTALLDIR)/www/res
	install -m 0755 Softcenter.asp $(INSTALLDIR)/www
endif
ifeq ($(SWRT_NAME), $(filter $(SWRT_NAME), SBRAC1900P SBRAC3200P K3 R8500 XWR3100 TY6201_RTK TY6201_BCM TY6202 SWRT360V6 TYAX5400 JDCAX1800 RGMA2820A RGMA2820B RAC2V1S TY6201PRO RGMA3062 H3CTX1801 JDCBE6500))
ifeq ($(HND_ROUTER), y)
	install -m 0755 key.asp $(INSTALLDIR)/www/www
else
	install -m 0755 key.asp $(INSTALLDIR)/www
endif
endif
ifeq ($(SWRT_NAME), $(filter $(SWRT_NAME), RAX120))
	install -m 0755 fw_printenv $(INSTALLDIR)/usr/sbin
	cd $(INSTALLDIR)/usr/sbin && ln -s fw_printenv fw_setenv
endif

clean:

