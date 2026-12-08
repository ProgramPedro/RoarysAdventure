#!/usr/bin/env python3
"""
clean_package_test.py - does the submitted package actually build on its own?

Copies ONLY the files that would go in the submission ZIP into an empty
folder, configures and builds there from scratch, and runs the result. This
catches the classic submission failure: the game builds on your machine
because of something in out/ or a file you forgot to commit, and does not
build for anyone else.

    python3 tools/clean_package_test.py

The first run may take several minutes while vcpkg restores GLFW, GLM and
GLAD into the fresh folder. That wait is the point - it is what a marker
opening the ZIP will experience.
"""

import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Exactly what the ZIP should contain: source, build configuration, assets,
# the verification tools, the README, and the report and test records in
# docs/. Nothing generated.
SHIP_FILES = ["CMakeLists.txt", "CMakePresets.json", "vcpkg.json", ".gitignore", "README.md"]
SHIP_DIRS = ["src", "assets", "tools", "docs"]

# Things that must NOT travel with it.
MUST_NOT_SHIP = ["out", "build", ".vs", "vcpkg_installed", "x64", ".git"]


def main():
    staging = tempfile.mkdtemp(prefix="roary_package_")
    package = os.path.join(staging, "Gamedev-Project")
    os.makedirs(package)

    print("Clean package test")
    print("=" * 70)
    print("staging folder: %s\n" % package)

    # --- copy only what ships ---------------------------------------------
    copied = 0
    for name in SHIP_FILES:
        source = os.path.join(ROOT, name)
        if os.path.exists(source):
            shutil.copy2(source, os.path.join(package, name))
            copied += 1
        else:
            print("  WARNING: %s is missing from the project" % name)

    for name in SHIP_DIRS:
        source = os.path.join(ROOT, name)
        if not os.path.isdir(source):
            print("  WARNING: %s/ is missing from the project" % name)
            continue
        shutil.copytree(source, os.path.join(package, name))
        copied += sum(len(files) for _, _, files in os.walk(source))

    print("  copied %d files\n" % copied)

    # --- prove nothing generated came along --------------------------------
    print("Excluded from the package")
    print("-" * 70)
    clean = True
    for name in MUST_NOT_SHIP:
        present = os.path.exists(os.path.join(package, name))
        print("  %-18s %s" % (name, "STILL PRESENT - BAD" if present else "absent"))
        clean = clean and not present

    size = sum(os.path.getsize(os.path.join(base, f))
               for base, _, files in os.walk(package) for f in files)
    print("  package size       %.1f KB" % (size / 1024.0))

    # --- configure and build from scratch -----------------------------------
    print("\nBuilding from the package alone")
    print("-" * 70)
    print("  configuring (vcpkg may take several minutes the first time)...")

    configure = subprocess.run(["cmake", "--preset", "mac"], cwd=package,
                               capture_output=True, text=True, timeout=1800)
    if configure.returncode != 0:
        print("  CONFIGURE FAILED\n")
        print(configure.stdout[-3000:])
        print(configure.stderr[-3000:])
        return 1
    print("  configure ok")

    build = subprocess.run(["cmake", "--build", "--preset", "mac"], cwd=package,
                           capture_output=True, text=True, timeout=1800)
    if build.returncode != 0:
        print("  BUILD FAILED\n")
        print(build.stdout[-3000:])
        print(build.stderr[-3000:])
        return 1

    warnings = (build.stdout + build.stderr).count("warning:")
    print("  build ok (%d warnings)" % warnings)

    # --- run it --------------------------------------------------------------
    binary = os.path.join(package, "out", "build", "mac", "roary")
    if not os.path.exists(binary):
        print("  NO BINARY PRODUCED")
        return 1

    shot = os.path.join(staging, "shot.ppm")
    run = subprocess.run([binary, "--unlock-all", "--screenshot", shot, "--frames", "90"],
                         capture_output=True, text=True, timeout=180)
    launched = run.returncode == 0 and "LevelSelectScene" in (run.stdout + run.stderr)
    print("  runs from the package %s" % ("ok" if launched else "FAILED"))

    print("\n" + "=" * 70)
    ok = clean and launched
    print("PASSED - the package builds and runs on its own." if ok
          else "FAILED - see above.")
    print("\nStaging folder left in place so you can inspect it:\n  %s" % package)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
