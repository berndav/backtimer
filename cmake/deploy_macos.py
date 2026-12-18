#!/usr/bin/env python3
"""Make a self-contained, trimmed Backtimer.app for distribution (macOS).

    cmake --build <build dir> --target deploy

runs this as:  deploy_macos.py <built .app> <output dir> <source dir> <Qt prefix>

1. Copies the built app to <output dir> and runs macdeployqt on it.
2. macdeployqt copies whole Qt module trees (every Controls style, Qt 3D, PDF,
   FFmpeg...). This keeps only what Backtimer can load:
   - QML modules found by qmlimportscanner in the app's QML (plus the Fusion
     style, which main.cpp sets), without the other Controls styles;
   - the plugins it uses: the Cocoa platform, the macOS media back end (no
     FFmpeg: main.cpp selects "darwin"), and permissions (microphone);
   - the frameworks and dylibs those link against (followed with otool -L).
3. Signs the result ad hoc (replace with a Developer ID signature to ship).
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

# Controls styles Backtimer never offers (Preferences > General > Style offers
# Basic, Fusion, Imagine, Material and Universal: see src/appstyle.cpp).
UNUSED_STYLES = ("FluentWinUI3", "Windows", "iOS", "macOS")
OFFERED_STYLES = ("Basic", "Fusion", "Imagine", "Material", "Universal")
# Plugins to keep: directory -> file names (None = all in the directory).
KEEP_PLUGINS = {
    "platforms": ["libqcocoa.dylib"],
    "multimedia": ["libdarwinmediaplugin.dylib"],
    "permissions": None,
}


def run(*args, **kw):
    return subprocess.run(args, check=True, text=True, capture_output=True, **kw).stdout


def app_qml_dir(source_dir, scan):
    """The app's own QML (not tests or build folders), plus the styles the user
    can choose, in a scratch folder for macdeployqt and qmlimportscanner."""
    for name in os.listdir(source_dir):
        if name.endswith(".qml"):
            shutil.copy(os.path.join(source_dir, name), scan)
    with open(os.path.join(scan, "_Style.qml"), "w") as f:
        f.write("import QtQuick\n" + "".join("import QtQuick.Controls.%s\n" % s for s in OFFERED_STYLES) + "Item {}\n")
    return scan


def needed_qml_modules(scan, qt_prefix):
    out = run(os.path.join(qt_prefix, "libexec", "qmlimportscanner"),
              "-rootPath", scan, "-importPath", os.path.join(qt_prefix, "qml"))
    names = {m["name"] for m in json.loads(out) if m.get("type") == "module"}
    unused = re.compile(r"^QtQuick\.Controls\.(%s)(\.|$)|^QtQuick\.NativeStyle" % "|".join(UNUSED_STYLES))
    return {n for n in names if not unused.match(n)}


def prune_qml(qml_root, keep):
    """Delete module directories not in keep (a kept module's parent keeps only
    its subdirectories)."""
    for dirpath, dirnames, filenames in sorted(os.walk(qml_root), key=lambda w: -w[0].count(os.sep)):
        if dirpath == qml_root or not os.path.isdir(dirpath):
            continue
        rel = os.path.relpath(dirpath, qml_root).replace(os.sep, ".")
        if "qmldir" not in filenames or rel in keep:
            continue
        has_kept_child = any(k.startswith(rel + ".") for k in keep)
        if has_kept_child:
            for name in os.listdir(dirpath):
                path = os.path.join(dirpath, name)
                if os.path.isfile(path):
                    os.remove(path)
        else:
            shutil.rmtree(dirpath)
    # Drop directories left empty.
    for dirpath, dirnames, filenames in sorted(os.walk(qml_root), key=lambda w: -w[0].count(os.sep)):
        if dirpath != qml_root and not os.listdir(dirpath):
            os.rmdir(dirpath)


def prune_plugins(plugins_dir, qml_root):
    # QML plugins live in PlugIns/quick, linked from Resources/qml: keep the
    # ones the remaining QML modules link to.
    linked = set()
    for dirpath, dirnames, filenames in os.walk(qml_root):
        for name in filenames:
            path = os.path.join(dirpath, name)
            if os.path.islink(path):
                linked.add(os.path.realpath(path))
    for group in os.listdir(plugins_dir):
        path = os.path.join(plugins_dir, group)
        if group == "quick":
            for name in os.listdir(path):
                if os.path.realpath(os.path.join(path, name)) not in linked:
                    os.remove(os.path.join(path, name))
            continue
        if group not in KEEP_PLUGINS:
            shutil.rmtree(path)
            continue
        wanted = KEEP_PLUGINS[group]
        if wanted is not None:
            for name in os.listdir(path):
                if name not in wanted:
                    os.remove(os.path.join(path, name))


def macho_files(root):
    for dirpath, dirnames, filenames in os.walk(root):
        for name in filenames:
            path = os.path.join(dirpath, name)
            if os.path.islink(path):
                continue  # its target is walked where it lives
            if name.endswith(".dylib") or os.access(path, os.X_OK):
                yield path


def prune_frameworks(app):
    """Keep only frameworks/dylibs reachable (otool -L) from the executable,
    the kept plugins and the kept QML plugins."""
    contents = os.path.join(app, "Contents")
    frameworks = os.path.join(contents, "Frameworks")
    roots = [os.path.join(contents, "MacOS")]
    roots += [os.path.join(contents, d) for d in ("PlugIns", "Resources/qml")]
    todo = [p for r in roots if os.path.isdir(r) for p in macho_files(r)]
    needed, seen = set(), set()
    ref = re.compile(r"@(?:rpath|executable_path/\.\./Frameworks|loader_path/\.\./\.\./\.\./Frameworks)/([^/\s]+)")
    while todo:
        path = todo.pop()
        if path in seen:
            continue
        seen.add(path)
        try:
            out = run("otool", "-L", path)
        except subprocess.CalledProcessError:
            continue
        for name in ref.findall(out):
            if name not in needed:
                needed.add(name)
                target = os.path.join(frameworks, name)
                if name.endswith(".framework"):
                    base = name[:-len(".framework")]
                    target = os.path.join(target, "Versions", "A", base)
                if os.path.exists(target):
                    todo.append(target)
    for name in os.listdir(frameworks):
        if name not in needed:
            path = os.path.join(frameworks, name)
            shutil.rmtree(path) if os.path.isdir(path) and not os.path.islink(path) else os.remove(path)


def size_mb(path):
    total = 0
    for dirpath, dirnames, filenames in os.walk(path):
        for name in filenames:
            p = os.path.join(dirpath, name)
            if not os.path.islink(p):
                total += os.path.getsize(p)
    return total / 1e6


def main():
    built_app, out_dir, source_dir, qt_prefix = sys.argv[1:5]
    os.makedirs(out_dir, exist_ok=True)
    app = os.path.join(out_dir, os.path.basename(built_app))
    if os.path.exists(app):
        shutil.rmtree(app)
    shutil.copytree(built_app, app, symlinks=True)
    contents = os.path.join(app, "Contents")
    with tempfile.TemporaryDirectory() as scratch:
        scan = app_qml_dir(source_dir, scratch)
        run(os.path.join(qt_prefix, "bin", "macdeployqt"), app, "-qmldir=" + scan)
        before = size_mb(app)
        keep = needed_qml_modules(scan, qt_prefix)
    prune_qml(os.path.join(contents, "Resources", "qml"), keep)
    prune_plugins(os.path.join(contents, "PlugIns"), os.path.join(contents, "Resources", "qml"))
    prune_frameworks(app)
    run("strip", "-x", os.path.join(contents, "MacOS", "Backtimer"))
    # Extended attributes (iCloud Drive and Finder add them) make codesign fail.
    run("xattr", "-cr", app)
    run("codesign", "--force", "--deep", "--sign", "-", app)
    print("Deployed %s: %.0f MB (macdeployqt alone: %.0f MB)" % (app, size_mb(app), before))


if __name__ == "__main__":
    main()
