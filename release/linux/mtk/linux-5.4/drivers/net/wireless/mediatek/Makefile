# SPDX-License-Identifier: GPL-2.0-only
obj-$(CONFIG_MT7601U)	+= mt7601u/
#obj-$(CONFIG_MT76_CORE)	+= mt76/
#ifneq ($(CONFIG_MODEL_RTAX53U),)
#obj-$(CONFIG_MODEL_RTAX53U) += mt_wifi_7915_v7400/mt_wifi_ap/
#endif
ifneq ($(CONFIG_MODEL_RTAX54),)
obj-$(CONFIG_MODEL_RTAX54) += mt_wifi_7915_v7400/mt_wifi_ap/
endif
ifneq ($(CONFIG_MODEL_RT4GAX56),)
obj-$(CONFIG_MODEL_RT4GAX56) += mt_wifi_7915_v7400/mt_wifi_ap/
endif
obj-$(CONFIG_CHIP_MT7615E) += mt7615/5.1.0.0/mt_wifi_ap/
obj-$(CONFIG_FIRST_IF_MT7603E) += mt7603/4.1.2.1/mt7603_wifi_ap/
ifneq ($(wildcard drivers/net/wireless/mediatek/mt7915/7.4.0.1/mt_wifi/chips/mt7915.c),)
obj-$(CONFIG_CHIP_MT7915) += mt7915/7.4.0.1/mt_wifi_ap/
else ifneq ($(wildcard drivers/net/wireless/mediatek/mt7915_prebuild/mt_wifi_mt7915.o),)
obj-$(CONFIG_CHIP_MT7915) += mt7915_prebuild/
else
obj-$(CONFIG_CHIP_MT7915) += mt7915/7.4.0.0/mt_wifi_ap/
endif
ifneq ($(wildcard drivers/net/wireless/mediatek/mt798x/7.6.7.0/mt_wifi/chips/mt7986.c),)
obj-$(CONFIG_CHIP_MT7986) += mt798x/7.6.7.3/mt_wifi_ap/
obj-$(CONFIG_CHIP_MT7986) += mt798x/7.6.7.3/warp_driver/warp/
obj-$(CONFIG_CHIP_MT7981) += mt798x/7.6.7.3/mt_wifi_ap/
obj-$(CONFIG_CHIP_MT7981) += mt798x/7.6.7.3/warp_driver/warp/
else ifneq ($(wildcard drivers/net/wireless/mediatek/mt7986_prebuild/mt_wifi_mt7986.o),)
obj-$(CONFIG_CHIP_MT7986) += mt7986_prebuild/
obj-$(CONFIG_CHIP_MT7981) += mt7981_prebuild/
else
obj-$(CONFIG_CHIP_MT7986) += mt7986/mt_wifi_ap/
obj-$(CONFIG_CHIP_MT7986) += mt7986/warp_driver/warp/
obj-$(CONFIG_CHIP_MT7981) += mt7986/mt_wifi_ap/
obj-$(CONFIG_CHIP_MT7981) += mt7986/warp_driver/warp/
endif
ifneq ($(wildcard drivers/net/wireless/mediatek/conninfra/7.6.7.2/Makefile),)
obj-$(CONFIG_CHIP_MT7986) += conninfra/7.6.7.2/
obj-$(CONFIG_CHIP_MT7981) += conninfra/7.6.7.2/
else
obj-$(CONFIG_CHIP_MT7986) += mt7986_prebuild/
obj-$(CONFIG_CHIP_MT7981) += mt7981_prebuild/
endif

