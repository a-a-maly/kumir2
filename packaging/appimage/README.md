# AppImage packaging

`scripts/appimage/build-appimage.sh` builds a self-contained AppImage from a
Release build of Kumir 2 with the Qt 6 / KF6 KTextEditor backend.

## Tools

Download the three helper AppImages into `build/appimage-tools` (ignored by
Git) or point `TOOLS_DIR` at a directory that contains them:

```sh
mkdir -p build/appimage-tools
curl -L -o build/appimage-tools/linuxdeploy-x86_64.AppImage \
  https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
curl -L -o build/appimage-tools/linuxdeploy-plugin-qt-x86_64.AppImage \
  https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage
curl -L -o build/appimage-tools/appimagetool-x86_64.AppImage \
  https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
chmod +x build/appimage-tools/*.AppImage
```

## Build

```sh
scripts/appimage/build-appimage.sh
```

The script configures `build-release` on first run, installs into an AppDir,
bundles Qt 6, KF6, platform/style plugins, then produces
`Kumir2-x86_64.AppImage` in the repository root.
