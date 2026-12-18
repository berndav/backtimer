#!/bin/zsh
# Regenerates icons/*.icns from the SVG masters (macOS; needs Qt with Qt Svg).
#   icons/make_icns.sh [Qt prefix]      default ~/Qt/6.10.2/macos
# The .icns files are committed, so a normal build never needs this.
set -e
here=${0:A:h}
qt=${1:-$HOME/Qt/6.10.2/macos}
cmake=${CMAKE:-$(command -v cmake || echo $HOME/Qt/Tools/CMake/CMake.app/Contents/bin/cmake)}
build=$here/../build-icons
$cmake -S $here/tool -B $build -DCMAKE_PREFIX_PATH=$qt -DCMAKE_BUILD_TYPE=Release >/dev/null
$cmake --build $build >/dev/null
for name in Backtimer Rundown; do
  set=$build/$name.iconset
  rm -rf $set && mkdir -p $set
  for s in 16 32 128 256 512; do
    $build/svgrender $here/$name.svg $set/icon_${s}x${s}.png $s
    $build/svgrender $here/$name.svg $set/icon_${s}x${s}@2x.png $((s * 2))
  done
  iconutil -c icns $set -o $here/$name.icns
  echo "$here/$name.icns"
done
