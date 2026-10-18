# Android NDK r15c (15.2.4203891), ships "Android clang version 5.0.300080",
# the exact NDK libGTASA.so was built with (its DWARF references C:/NVPACK/android-ndk-r15c).
{ stdenv, lib, fetchzip, autoPatchelfHook, ncurses5, zlib, libxml2 }:

stdenv.mkDerivation {
  pname = "android-ndk";
  version = "r15c";

  src = fetchzip {
    url = "https://dl.google.com/android/repository/android-ndk-r15c-linux-x86_64.zip";
    sha256 = "0phydh9ddy3c8j7k49iwpjg5n3mfh1qpm0qh6ciah0hikwasfx2j";
  };

  nativeBuildInputs = [ autoPatchelfHook ];
  buildInputs = [ stdenv.cc.cc.lib ncurses5 zlib libxml2 ];

  # bundled tools we don't use (python 2 helpers, renderscript, simpleperf...) may want libs we don't provide
  autoPatchelfIgnoreMissingDeps = true;

  dontBuild = true;
  dontStrip = true;

  installPhase = ''
    mkdir -p $out/share
    cp -r . $out/share/android-ndk
  '';

  meta = {
    description = "Android NDK r15c";
    homepage = "https://developer.android.com/ndk/downloads/older_releases";
    license = lib.licenses.asl20;
    platforms = [ "x86_64-linux" ];
  };
}
