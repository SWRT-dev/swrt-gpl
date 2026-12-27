
[ENGLISH](README_en.md) [中文](README.md)

## 编译测试

|CPU|型号|状态|
|:-:|:-:|:-:|
|mt7621|rt-ac85p|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|mt7621|r6800|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|mt7621|rm-ac2100|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|mt7621|jcg-q10pro|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|mt7621|jcg-q20|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|mt7621|h3c-tx1801|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|mt7621|xm-cr660x|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|mt7621|rt-ax53u|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|mt7986|rm-ax6000|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|mt7981|360t7|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|ipq40xx|rt-ac82u|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|ipq40xx|rt-ac95u|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|ipq807x|xm-ax3600|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|bcm470x|sbrac3200p|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|bcm470x|r7000p|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|
|grx500|rax40|[![Build testing](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml/badge.svg)](https://github.com/SWRT-dev/swrt-gpl/actions/workflows/github-actions.yml)|

=======

注意：
======

1. **不**要用 **root** 用户 git 和编译！！！

2. 国内用户编译前最好准备好梯子

## 编译

1. 首先装好 Ubuntu 64bit，推荐  Ubuntu 22 LTS x64 / Mint 21

2. 命令行输入`sudo ln -sf /bin/bash /bin/sh`

3. 命令行输入 `sudo apt-get update` ，然后输入
   `sudo apt-get -y install build-essential asciidoc binutils bison bzip2 gawk gettext git libncurses5-dev libz-dev patch python3 python2 unzip zlib1g-dev lib32gcc-s1 libc6-dev-i386 subversion flex uglifyjs git-core gcc-multilib p7zip p7zip-full msmtp libssl-dev texinfo libglib2.0-dev xmlto qemu-utils upx libelf-dev autoconf automake libtool autopoint device-tree-compiler g++-multilib antlr3 gperf wget libncurses5 libelf1 lib32z1 lib32stdc++6 gtk-doc-tools intltool binutils-dev cmake lzma liblzma-dev lzma-dev uuid-dev liblzo2-dev xsltproc dos2unix libstdc++5 docbook-xsl-* sharutils autogen shtool gengetopt libltdl-dev libtool-bin pkg-config libsysfs-dev`

4. 使用 `git clone https://github.com/SWRT-dev/swrt-gpl` 命令下载好源代码
   
#### MTK7621

5. 使用 `git clone https://github.com/SWRT-dev/mtk-toolchains` 命令下载toolchains

6. 分别执行 `cd mtk-toolchains`
   `sudo ln -sf $(pwd)/toolchain-mipsel_1004kc_gcc-8.5.0_musl-1.1.24 /opt/`

7. 然后 `cd ../swrt-gpl/release/src-mtk-mips` 进入目录

8. 输入 `make rt-ax53u` 即可开始编译你要的固件了。
   
   rt-ac85p : `make rt-ac85p`
   
   r6800 : `make swrt-r6800`
   
   rm-ac2100 : `make swrt-rm-ac2100`
   
   jcg-q10pro : `make swrt-jcg-q10pro`
   
   h3c-tx1801 : `make swrt-h3c-tx1801`

   xm-cr660x : `make swrt-xm-cr660x`

   jcg-q20 : `make swrt-jcg-q20`

9. 编译完成后输出固件路径：swrt-gpl/release/src-mtk-mips/image

#### MTK7986

5. 使用 `git clone https://github.com/SWRT-dev/mtk-toolchains` 命令下载toolchains

6. 分别执行 `cd mtk-toolchains`
   `sudo ln -sf $(pwd)/toolchain-aarch64_cortex-a53_gcc-8.4.0_musl /opt/`

7. 然后 `cd ../swrt-gpl/release/src-mtk-arm` 进入目录

8. 输入 `make swrt-rm-ax6000` 即可开始编译你要的固件了。

   360t7 : `make swrt-swrt360t7`

9. 编译完成后输出固件路径：swrt-gpl/release/src-mtk-arm/image

#### QCA

5. 使用 `git clone https://github.com/SWRT-dev/qca-toolchains` 命令下载toolchains

6. 分别执行 `cd qca-toolchains`
	`sudo ln -sf $(pwd)/toolchain-arm_cortex-a7_gcc-8.5.0_musl-1.1.24_eabi /opt/`

7. 然后 `cd ../swrt-gpl/release/src-qca-ipq40xx` 进入目录

8. 输入 `make rt-ac82u` 即可开始编译你要的固件了。

	rt-ac95u : `make rt-ac95u`

9. 编译完成后输出固件路径：swrt-gpl/release/src-qca-ipq40xx/image


#### BCM470X

5. 然后 `cd ../swrt-gpl/release/src-bcm-470x` 进入目录

6. 输入 `make swrt-sbrac3200p` 即可开始编译你要的固件了。

	r7000p : `make swrt-r7000p`

	rt-ac68u : `make rt-ac68u`

7. 编译完成后输出固件路径：swrt-gpl/release/src-bcm-470x/image

## Donate

如果你觉得此项目对你有帮助，请捐助我们，以使项目能持续发展，更加完善。

### PayPal

[![Support via PayPal](https://cdn.rawgit.com/twolfson/paypal-github-button/1.0.0/dist/button.svg)](https://paypal.me/paldier9/)

### Alipay 支付宝

![alipay](doc/alipay_donate.jpg)

### Wechat 微信

![wechat](doc/wechat_donate.jpg)


