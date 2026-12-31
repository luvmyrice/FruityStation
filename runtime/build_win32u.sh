#!/bin/bash
# Builds win32u.prx (and ntdll as its link stub) from the patched Wine source.
set -euo pipefail
W=/home/claude/app/w32u; root=/home/claude/app/pw147; F=/home/claude/app/foundation; sdk=$F/.deps/native/ps5-payload-sdk
hostt=$W/hosttools; pf=$W/prxf; tool=$W/ps5-native-tool
tree=$W/source; build=$W/build
if [ ! -d $tree ]; then
  git clone -q --shared --no-checkout /tmp/wh/source $tree
  git -C $tree checkout -q 490f6d5dcbb2a5047345b8af88d114bbcaad69a8
  for p in $(ls $root/wine/patches | LC_ALL=C sort); do git -C $tree apply --index $root/wine/patches/$p; done
  cp $root/wine/ps5/time/pw_qpc_clock.h $root/wine/ps5/menu/pw_title_menu.h $root/wine/ps5/menu/pw_title_notify.h $tree/dlls/ntdll/
  cp $root/wine/ps5/input/pw_key_shared.h $tree/dlls/win32u/
  cp $root/wine/ps5/input/pw_usb_hid.h $root/native/pw_rumble.h $tree/dlls/winebus.sys/
fi
if [ ! -f $W/ftlib/libfreetype.a ]; then
  mkdir -p $W/ftlib; echo 'int FT_Init_FreeType(void){return 1;}' > $W/ftlib/a.c
  $sdk/bin/prospero-clang -fPIC -c $W/ftlib/a.c -o $W/ftlib/a.o; $sdk/bin/llvm-ar rcs $W/ftlib/libfreetype.a $W/ftlib/a.o
fi
cflags="-g -O2 -ffile-prefix-map=$W=/build/prospero-wine -fmacro-prefix-map=$W=/build/prospero-wine"
if [ ! -f $build/Makefile ]; then
  mkdir -p $build; cd $build
  $tree/configure --host=x86_64-unknown-freebsd11 --build=x86_64-pc-linux-gnu --enable-archs=i386,x86_64 --disable-tests --without-x \
   --without-fontconfig --without-alsa --without-pulse --without-dbus --without-gstreamer --without-sdl --without-udev --without-usb \
   --without-v4l2 --without-wayland --without-opengl --without-oss --without-pcap --without-pcsclite --without-sane --without-krb5 --without-gphoto \
   --without-netapi --without-inotify --without-capi --without-cups --without-gssapi --without-ffmpeg --without-gnutls \
   CC=$sdk/bin/prospero-clang CFLAGS="$cflags" FREETYPE_CFLAGS="-I$W/ft/include" FREETYPE_LIBS="$W/ftlib/libfreetype.a" \
   ac_cv_lib_soname_freetype=libfreetype.so ac_cv_lib_soname_vulkan=libvulkan.so --with-wine-tools=$hostt > $W/configure.log 2>&1
fi
mkdir -p $W/ps5lib; for l in libm libpthread; do [ -f $W/ps5lib/$l.a ] || $sdk/bin/llvm-ar rcs $W/ps5lib/$l.a; done
base="-L$W/ps5lib -lunwind -Wl,--warn-unresolved-symbols"
prx=$W/prx; mkdir -p $prx/obj $prx/sce_module
cc() { $sdk/bin/prospero-clang -std=gnu11 -O2 -Wall -Wextra -Werror -fPIC -I$root/wine/ps5 -c "$1" -o "$2"; }
heap=""; for u in pw_wine_heap pw_wine_heap_libc pw_wine_dmem pw_wine_sections pw_wine_dmem_ps5; do cc $root/wine/ps5/$u.c $prx/obj/$u.o; heap="$heap $prx/obj/$u.o"; done
cd $build
if [ ! -f $prx/ntdll.shared.elf ]; then
  rm -f dlls/ntdll/ntdll.so; make -k -j2 LDFLAGS="$heap $base" dlls/ntdll/ntdll.so > $W/make-ntdll.log 2>&1
fi
rm -f dlls/win32u/win32u.so; make -k -j2 LDFLAGS="$base" dlls/win32u/win32u.so > $W/make-win32u.log 2>&1
objs() { python3 - "$1" "$2" <<'PY'
import shlex, sys
t=open(sys.argv[1],errors="replace").read().replace("\\\n"," ")
l=[x for x in t.splitlines() if f"-o {sys.argv[2]} " in x]
print(" ".join(a for a in shlex.split(l[-1]) if a.endswith(".o") and not a.startswith("/")))
PY
}
lld() { $sdk/bin/prospero-lld --shared -Bsymbolic -T $pf/tooling/native/ps5-pie.ld -T $root/wine/ps5/prx_eh_frame.ld --eh-frame-hdr -soname $1.prx -z defs \
  --warn-unresolved-symbols -L$W/ps5lib -o $prx/$1.shared.elf ${@:2} $sdk/target/lib/libunwind.a --as-needed $sdk/target/lib/*.so; }
if [ ! -f $prx/ntdll.shared.elf ]; then
  sh=""; for u in pw_wine_prx pw_wine_dl pw_wine_dl_libc pw_wine_compat pw_wine_compat_libc pw_wine_sink pw_wine_cwd pw_wine_cwd_libc; do cc $root/wine/ps5/$u.c $prx/obj/$u.o; sh="$sh $prx/obj/$u.o"; done
  wr=""; for n in $(grep -o '__wrap_[a-z_]*' $root/wine/ps5/pw_wine_cwd_libc.c | sed 's/^__wrap_//' | sort -u); do wr="$wr --wrap=$n"; done
  ob=$(objs $W/make-ntdll.log dlls/ntdll/ntdll.so)
  lld ntdll $ob $heap $sh $wr > $prx/ntdll.link.log 2>&1
fi
python3 $root/tools/gen_prx_descriptor.py $prx/obj/win32u_desc.c __wine_unix_lib_init; cc $prx/obj/win32u_desc.c $prx/obj/win32u_desc.o
lld win32u $(objs $W/make-win32u.log dlls/win32u/win32u.so) $prx/obj/win32u_desc.o $prx/ntdll.shared.elf > $prx/win32u.link.log 2>&1
$tool link --module --in $prx/win32u.shared.elf --out $prx/win32u.elf --stub-dir $sdk/target/lib --stub $prx/ntdll.shared.elf \
  --module-sdk 0x02000009 --companion-sdk 0x08050001 --file-name win32u.prx >> $prx/win32u.link.log 2>&1
$tool self --sign --in $prx/win32u.elf --out $prx/sce_module/win32u.prx >> $prx/win32u.link.log 2>&1
ls -la $prx/sce_module; sha256sum $prx/sce_module/win32u.prx
