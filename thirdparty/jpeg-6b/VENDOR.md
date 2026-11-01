# IJG libjpeg 6b (vendored, with the game's configuration)

Built into the original as `jpeg/` (compiled as C++). Not decompiled or counted: `tools/verify-thirdparty.sh` builds
these files with the original flags and diffs them (186/189 functions match); the game's `Code/jpeg/jpeg.cpp`
includes `jpeglib.h` from here (`tools/configure.py`'s `FLAGS`). See `docs/third-party.md#libjpeg-6b-configuration`.

- **Upstream:** <https://www.ijg.org/files/jpegsrc.v6b.tar.gz>,
  sha256 `75c3ec241e9996504fe02a9ed4d12f16b74ade713972f3db9e65ce95cd27e35d`.
- **Our changes,** applied to the files here:
  - `jconfig.h` is ours (6b ships none; its `configure` makes one): the configuration recovered from the original,
    with a 1-byte `boolean`.
  - `jmorecfg.h`: `INT32` is `int`, `MAX_COMPONENTS` 4, `RGB_PIXELSIZE` 4, and the integer DCTs, multi-scan,
    progressive, smoothing, marker saving, IDCT scaling, merged upsampling and quantisation are switched off;
    the diff is `../patches/jpeg-6b/jmorecfg.h.patch`.
- **Taken:** the 37 library sources the original's DWARF has, the headers they include, and `README` (the licence:
  its "LEGAL ISSUES" section).
- **Left out:** the library sources the original doesn't have (`jcphuff.c`, `jdphuff.c`, `jdmerge.c`, `jquant1.c`,
  `jquant2.c`, `jfdctint.c`, `jfdctfst.c`, `jidctint.c`, `jidctfst.c`, `jidctred.c`, the other memory managers),
  the applications (`cjpeg`, `djpeg`, `jpegtran`, `rdjpgcom`, `wrjpgcom`, `rd*`/`wr*`, `cdjpeg*`), the build scripts
  and makefiles (`configure`, `makefile.*`, `jconfig.*`, `ckconfig.c`, `ltconfig`, ...), the test images
  (`testimg*`, `testorig.jpg`, `testprog.jpg`) and the other documentation (`*.doc`, `*.1`, `change.log`).
- **Licence:** the IJG licence (`README`, "LEGAL ISSUES").

`tools/vendor-thirdparty.sh` re-creates this directory from the tarball, `jconfig.h` and the patch, and diffs it.
