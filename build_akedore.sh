#!/bin/bash
# build_akedore.sh [ksu|nosu] - build Akedore-NEO 5.4 for POCO F1 (beryllium).
# Needs clang/lld (tested: clang 23) and aarch64/arm GNU binutils.
# Output: out-<variant>/arch/arm64/boot/Image.gz-dtb (flash with AnyKernel3).
set -e
cd "$(dirname "$0")"
V=${1:-ksu}; O=out-$V
case $V in
ksu)  export KBUILD_BUILD_USER=build KBUILD_BUILD_HOST=localhost KBUILD_BUILD_TIMESTAMP="Thu Nov 19 10:02:07 CST 2026"
      CFG="--set-str LOCALVERSION -perf+ -e KSU -e KSU_SUSFS -e KSU_SUSFS_HIDE_KSU_SUSFS_SYMBOLS -d KSU_MANUAL_HOOK -d KSU_TRACEPOINT_HOOK
           -d KSU_KPROBES_KSUD -d KSU_SUSFS_PRIORITY_UID_FILTER -d KSU_HACK_ARM64_BRANCH_LINK -d KSU_TAMPER_SYSCALL_TABLE -d AKEDORE_KSU_NEXT" ;;
nosu) export KBUILD_BUILD_USER=umrsrn KBUILD_BUILD_HOST=akedore
      CFG="-d KSU -d AKEDORE_KSU_NEXT -d NOMOUNT" ;;
*)    echo "usage: $0 [ksu|nosu]"; exit 1 ;;
esac
# drivers/Kconfig reads KernelSU for both variants
[ -f KernelSU/kernel/Kconfig ] || git submodule update --init
# empty LOCALVERSION + no AUTO: keep the git hash and "+" out of uname
M="make -j${J:-$(nproc)} O=$O LOCALVERSION= ARCH=arm64 LLVM=1 LLVM_IAS=1 CC=clang LD=ld.lld AR=llvm-ar NM=llvm-nm
   OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump STRIP=llvm-strip HOSTCC=gcc HOSTCXX=g++
   CROSS_COMPILE=aarch64-linux-gnu- CROSS_COMPILE_ARM32=arm-linux-gnueabi- KCFLAGS=-Wno-error"
$M beryllium_defconfig
scripts/config --file $O/.config -d LOCALVERSION_AUTO $CFG
$M olddefconfig
$M Image.gz-dtb
ls -la $O/arch/arm64/boot/Image.gz-dtb
