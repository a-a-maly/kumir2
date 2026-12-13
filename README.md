Kumir 2.x programming system
============================

***NOTE*** Maintainers from AltLinux please read this: [MAINTAINERS_ru.md](MAINTAINERS_ru.md) (in Russian).

Branches and tags
-----------------

Branch `master` contains Russian Algorithmic language implementation and all 
system modules, even not included in release.

Branch `python` contains Python-3 language implementation.

Releases are maked by tags and lists of excluded modules.
Run `remove-unstable-modules-v.X.X.X.sh` before bundling source package.

Build requirements (Linux)
--------------------------

1. CMake version at least 3.10
2. Python interpreter version at least 3.6
3. Qt 6 SDK with the Core, Gui, Widgets, Network, PrintSupport, Svg, Xml,
   DBus, Concurrent and Core5Compat modules
4. KDE Frameworks 6 development files: KTextEditor, KSyntaxHighlighting,
   KF6 CoreAddons and KF6 XmlGui
5. ZLib development files
6. Boost 1.54.0 development files. Required Boost files are bundled into
this repository, but you can use your distribution provided package by 
deleting `src/3rdparty/boost-1.54.0`
7. LLVM development files version at least 3.4 are optional to build native code
generation feauture
8. Python development files at least 3.2 in case of building branch `python`

Qt 6 is the default and supported configuration. Qt 5 support is kept in the
build scripts but is not tested.

The KTextEditor-based editor needs KDE Frameworks 6 and is enabled by default
on Linux. Elsewhere it is off by default; pass `-DKUMIR2_WITH_KTEXTEDITOR=ON`
to build it, or `-DKUMIR2_WITH_KTEXTEDITOR=OFF` to use the legacy editor only.

Build requirements (Windows)
----------------------------

1. CMake version 2.8.11. There is known regression in version 2.8.12, so do
not use it
2. Python interpreter version at least 2.7.0
3. Microsoft Visual Studio Express 2010 or 2012
4. Qt4 SDK version at least 4.8.0. Qt5 not well-tested on this platform
5. Boost and ZLib development files which bundled in this repository
6. Python development files at least 3.2 in case of building branch `python`

In order to build native code generation feature on Windows you must use
MSVC2012 and provide several requirements:

1. Boost version at least 1.57.0 due to incompatibility of version 1.54 with
MSVC2012
2. LLVM development files version *exact* 3.4.0 prebuilt using *MSVC2012 
toolchain*
3. CLang compiler version *exact* 3.4.0 prebuilt using *MinGW 4.8 toolchain* 
4. MinGW version *exact* 4.6.1 files

Build and source-install instructions (Linux)
---------------------------------------------

Meet all requirements (see above).

Configure and build out of tree with Ninja:
```
cmake -S . -B build -G Ninja \
    -DUSE_QT=6 \
    -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

The IDE binary is `build/bin/kumir2-ide`.

To install into `/usr/local` run:
```
cmake --install build
```

Pass `-DCMAKE_INSTALL_PREFIX=` to cmake for a custom prefix.

The default editor uses KTextEditor. The legacy editor backend can be
selected in the settings; the `Application/UseNewEditor` key in the
`CoreGUI.conf` settings file switches between them.

AppImage (Linux)
----------------

A portable AppImage can be built after a release build with:
```
APPIMAGE_EXTRACT_AND_RUN=1 scripts/appimage/build-appimage.sh
```

See `packaging/appimage/README.md` for tool requirements and details.

Build instructions (Windows)
----------------------------

Meet all requirements and ensure that `qmake.exe`, `cmake.exe` and `python.exe`
are present in system `PATH` environment variable. Also ensure `QTDIR` and
`QMAKESPEC` environment variables are set to match your Qt and compiler
toolchain installation.

Start Microsoft Visual Stido Tools console.

Within the console create subdirectory `build` of project root, walk there and
run:
```
cmake -DCMAKE_BUILD_TYPE=Release -G "NMake Makefiles" ..
nmake
```

This will build entire project into `build/Release` directory.

To build native code generation feature there are additional options required
to be passed to cmake:

1. `-DCLANG_EXECUTABLE=` - path to `clang.exe`, which built using MinGW 
toolchain. This CLang compiler is used to generate LLVM bytecode for standard 
and runtime libraries
2. `-DLLVM_ROOT=`, `-DLlvm_INCLUDE_DIR=` and `-DLlvm_CONFIG_EXECUTABLE=` - 
paths to prebuild LLVM root directory, `include` subdirectory and 
`llvm-config.exe` executable
3. `-DBOOST_ROOT=` - path to Boost root version at least 1.57.0. Remove 
bundled boost first

Deployment 3-rd party libraries (Windows)
-----------------------------------------

The following files must be copied into `bin` build subdirectory:
```
phonon4.dll
QtCore4.dll
QtSql4.dll
QtDeclarative4.dll
QtGui4.dll
QtNetwork4.dll
QtOpenGL4.dll
QtScript4.dll
QtSvg4.dll
QtWebKit4.dll
QtXml4.dll
QtXmlPatterns4.dll
```

In order to use native code generation feature the following files from MinGW 
*version 4.6.1* must be copied into `llvm-mingw` build subdirectory:
```
as.exe
crt2.o
crtbegin.o
crtend.o
ld.exe
libadvapi32.a
libgcc.a
libgcc_s_dw2-1.dll
libkernel32.a
libmingw32.a
libmingwex.a
libmoldname.a
libmsvcrt.a
libpthread.a
libshell32.a
libstdc++-6.dll
libstdc++.a
libuser32.a
llc.exe
```
