#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
"""Run the launcher model and native ROM lookup with JDK 17, without Android."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jdk", type=Path, help="JDK directory, if java/javac are not on PATH")
    parser.add_argument("--json-classpath", help="Also run library tests with Android org.json classes")
    options = parser.parse_args()
    jdk = options.jdk or (Path(os.environ["JAVA_HOME"]) if os.environ.get("JAVA_HOME") else None)
    suffix = ".exe" if os.name == "nt" else ""
    java = str(jdk / "bin" / ("java" + suffix)) if jdk else shutil.which("java")
    javac = str(jdk / "bin" / ("javac" + suffix)) if jdk else shutil.which("javac")
    if not java or not javac:
        parser.error("JDK 17 is required; use --jdk, JAVA_HOME, or add java/javac to PATH")
    root = Path(__file__).resolve().parents[2]
    with tempfile.TemporaryDirectory(prefix="hypseus-launcher-test-") as directory:
        work = Path(directory)
        compiled = work / "classes"
        compiled.mkdir()
        headers = Path(javac).resolve().parent.parent / "include"
        platform = "darwin" if sys.platform == "darwin" else "linux"
        library = "libmain.dylib" if platform == "darwin" else "libmain.so"
        (work / "config.h").write_text("#define LINUX 1\n")
        sources = [
            "android/app/jni/rom_inventory.cpp", "src/game/rom_catalog.cpp",
            "src/io/rom_reader.cpp", "src/io/mpo_fileio.cpp", "src/io/unzip.cpp",
        ]
        subprocess.run([
            "c++", "-std=c++11", "-shared", "-fPIC", "-I", str(work),
            "-I", str(headers), "-I", str(headers / platform),
            *[str(root / source) for source in sources], "-lz", "-o", str(work / library),
        ], check=True, timeout=60)
        subprocess.run([
            javac, "--release", "17", "-encoding", "UTF-8", "-Xlint:all", "-Werror", "-d", str(compiled),
            str(root / "android/app/src/main/java/org/hypseus/android/LaunchConfig.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/RomCatalog.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/RomInventory.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/MoveMode.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/MovePolicyCatalog.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/GameDifficulty.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/GuidanceSupport.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/GameScanner.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/GameProfiles.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/GameCommands.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/ControlMap.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/VideoOptions.java"),
            str(root / "android/app/src/main/java/org/hypseus/android/ArcadeDisplay.java"),
            str(root / "android/tests/stubs/android/util/Base64.java"),
            str(root / "android/tests/stubs/android/content/SharedPreferences.java"),
            str(root / "android/tests/ArcadeSetupTest.java"),
            str(root / "android/tests/LauncherLogicTest.java"),
            str(root / "android/tests/GameProfilesTest.java"),
        ], check=True, timeout=60)
        tests = ["LauncherLogicTest", "ArcadeSetupTest"]
        classpath = str(compiled)
        if options.json_classpath:
            classpath += os.pathsep + options.json_classpath
            subprocess.run([javac, "--release", "17", "-encoding", "UTF-8", "-cp", classpath, "-d", str(compiled),
                            str(root / "android/app/src/main/java/org/hypseus/android/ExternalLibrary.java"),
                            str(root / "android/tests/ExternalLibraryTest.java")], check=True, timeout=30)
            tests.append("ExternalLibraryTest")
        for test in tests:
            subprocess.run([
                java, "--enable-native-access=ALL-UNNAMED", f"-Djava.library.path={work}", "-cp", classpath,
                f"org.hypseus.android.{test}", directory,
            ], check=True, timeout=30)


if __name__ == "__main__":
    main()
