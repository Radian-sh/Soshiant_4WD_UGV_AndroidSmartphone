#!/usr/bin/env python3
"""
Bootstraps the Android platform directory using the runner's exact Flutter SDK,
then applies the UGV CPS native CMake/NDK config, AndroidManifest, USB filter,
and Java JNI bridge classes. Safe to run repeatedly in GitHub Actions or locally.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys


def run(cmd):
    print(f"[bootstrap] Running: {' '.join(cmd)}")
    subprocess.check_call(cmd)


def patch_gradle_kts(gradle_path: str, ndk_version: str):
    with open(gradle_path, "r", encoding="utf-8") as f:
        text = f.read()

    # Ensure minSdk >= 26 (required for Android NDK Camera2 + AImageReader)
    text = re.sub(r"minSdk\s*=\s*flutter\.minSdkVersion", "minSdk = 26", text)
    text = re.sub(r"minSdkVersion\s+flutter\.minSdkVersion", "minSdkVersion 26", text)

    # Set ndkVersion explicitly
    if re.search(r"ndkVersion\s*=", text):
        text = re.sub(r'ndkVersion\s*=\s*[^\n]+', f'ndkVersion = "{ndk_version}"', text)
    else:
        text = text.replace("android {", f'android {{\n    ndkVersion = "{ndk_version}"', 1)

    # Inject externalNativeBuild for CMake (libugv_core.so)
    if "externalNativeBuild" not in text:
        cmake_block = (
            "\n    externalNativeBuild {\n"
            "        cmake {\n"
            '            path = file("../../../native/CMakeLists.txt")\n'
            '            version = "3.22.1"\n'
            "        }\n"
            "    }\n"
        )
        text = text.replace("buildTypes {", cmake_block + "\n    buildTypes {", 1)

    if "ANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES" not in text:
        abi_block = (
            "\n        ndk {\n"
            '            abiFilters += listOf("arm64-v8a", "armeabi-v7a")\n'
            "        }\n"
            "        externalNativeBuild {\n"
            "            cmake {\n"
            '                arguments += listOf("-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON")\n'
            "            }\n"
            "        }\n"
        )
        text = text.replace("defaultConfig {", "defaultConfig {" + abi_block, 1)

    with open(gradle_path, "w", encoding="utf-8") as f:
        f.write(text)
    print(f"[bootstrap] Patched {gradle_path}")


def patch_gradle_groovy(gradle_path: str, ndk_version: str):
    with open(gradle_path, "r", encoding="utf-8") as f:
        text = f.read()

    text = re.sub(r"minSdk\s*=\s*flutter\.minSdkVersion", "minSdk = 26", text)
    text = re.sub(r"minSdkVersion\s+flutter\.minSdkVersion", "minSdkVersion 26", text)

    if "ndkVersion" in text:
        text = re.sub(r'ndkVersion\s+[^\n]+', f'ndkVersion "{ndk_version}"', text)
    else:
        text = text.replace("android {", f'android {{\n    ndkVersion "{ndk_version}"', 1)

    if "externalNativeBuild" not in text:
        cmake_block = (
            "\n    externalNativeBuild {\n"
            "        cmake {\n"
            '            path file("../../../native/CMakeLists.txt")\n'
            '            version "3.22.1"\n'
            "        }\n"
            "    }\n"
        )
        text = text.replace("buildTypes {", cmake_block + "\n    buildTypes {", 1)

    if "ANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES" not in text:
        abi_block = (
            "\n        ndk {\n"
            '            abiFilters "arm64-v8a", "armeabi-v7a"\n'
            "        }\n"
            "        externalNativeBuild {\n"
            "            cmake {\n"
            '                arguments "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON"\n'
            "            }\n"
            "        }\n"
        )
        text = text.replace("defaultConfig {", "defaultConfig {" + abi_block, 1)

    with open(gradle_path, "w", encoding="utf-8") as f:
        f.write(text)
    print(f"[bootstrap] Patched {gradle_path}")


def copy_overlay():
    src_main = os.path.join("android", "app", "src", "main")
    overlay = "android_overlay"

    # Remove default Kotlin MainActivity if created by flutter create
    kt_dir = os.path.join(src_main, "kotlin")
    if os.path.exists(kt_dir):
        shutil.rmtree(kt_dir)
        print("[bootstrap] Removed default kotlin/ directory to avoid duplicate MainActivity.")

    # Copy AndroidManifest.xml
    shutil.copy2(
        os.path.join(overlay, "AndroidManifest.xml"),
        os.path.join(src_main, "AndroidManifest.xml"),
    )

    # Copy res/xml/device_filter.xml
    res_xml_dst = os.path.join(src_main, "res", "xml")
    os.makedirs(res_xml_dst, exist_ok=True)
    shutil.copy2(
        os.path.join(overlay, "res", "xml", "device_filter.xml"),
        os.path.join(res_xml_dst, "device_filter.xml"),
    )

    # Copy Java JNI bridge & ForegroundService classes
    java_src = os.path.join(overlay, "java", "com", "ugvcps", "ugv_cps_app")
    java_dst = os.path.join(src_main, "java", "com", "ugvcps", "ugv_cps_app")
    os.makedirs(java_dst, exist_ok=True)
    for fname in os.listdir(java_src):
        if fname.endswith(".java"):
            shutil.copy2(os.path.join(java_src, fname), os.path.join(java_dst, fname))
            print(f"[bootstrap] Installed {fname}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ndk-version", default="27.0.12077973")
    args = parser.parse_args()

    if not os.path.exists(os.path.join("android", "gradlew")):
        run([
            "flutter", "create",
            "--platforms=android",
            "--org", "com.ugvcps",
            "--project-name", "ugv_cps_app",
            "--android-language", "java",
            ".",
        ])

    copy_overlay()

    kts_path = os.path.join("android", "app", "build.gradle.kts")
    groovy_path = os.path.join("android", "app", "build.gradle")

    if os.path.exists(kts_path):
        patch_gradle_kts(kts_path, args.ndk_version)
    elif os.path.exists(groovy_path):
        patch_gradle_groovy(groovy_path, args.ndk_version)
    else:
        print("[bootstrap] ERROR: Neither build.gradle.kts nor build.gradle found!", file=sys.stderr)
        sys.exit(1)

    print("[bootstrap] Android native project is ready.")


if __name__ == "__main__":
    main()
