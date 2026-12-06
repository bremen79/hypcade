/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
// SPDX-License-Identifier: GPL-3.0-or-later

#include <jni.h>
#include <cstdlib>
#include <memory>
#include <string>
#include <sys/stat.h>
#include <vector>
#include "../../../src/game/rom_catalog.h"
#include "../../../src/io/rom_reader.h"

namespace {
std::string java_string(JNIEnv *env, jstring value)
{
    if (!value) return {};
    const char *chars = env->GetStringUTFChars(value, nullptr);
    if (!chars) return {};
    std::string text(chars);
    env->ReleaseStringUTFChars(value, chars);
    return text;
}

bool is_installed(RomReader &reader, const RomSet &roms)
{
    for (const auto &group : roms.groups) {
        for (const auto &chip : group.chips) {
            const auto result = reader.inspect(chip.archive ? chip.archive : roms.id, chip.filename, chip.size);
            if (!result.loaded || result.size != chip.size || !result.matches_checksum(chip.crc)) return false;
        }
    }
    return true;
}
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_org_hypseus_android_RomInventory_nativeValidate(JNIEnv *env, jclass, jstring directory,
                                                     jobjectArray ids, jintArray versions)
{
    const std::string root = java_string(env, directory);
    if (root.empty() || env->ExceptionCheck() || !ids || !versions) return nullptr;
    const std::string prefix = root + "/";
    struct stat info;
    const bool have_roms = stat(root.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
    const jsize count = env->GetArrayLength(ids);
    if (env->GetArrayLength(versions) != count) return nullptr;
    std::vector<jint> revisions(count);
    env->GetIntArrayRegion(versions, 0, count, revisions.data());
    if (env->ExceptionCheck()) return nullptr;

    jclass string_class = env->FindClass("java/lang/String");
    if (!string_class) return nullptr;
    jobjectArray result = env->NewObjectArray(count, string_class, nullptr);
    if (!result) return nullptr;
    jclass thread_class = env->FindClass("java/lang/Thread");
    if (!thread_class) return nullptr;
    jmethodID current_thread = env->GetStaticMethodID(thread_class, "currentThread", "()Ljava/lang/Thread;");
    if (!current_thread) return nullptr;
    jmethodID is_interrupted = env->GetMethodID(thread_class, "isInterrupted", "()Z");
    if (!is_interrupted) return nullptr;
    jobject thread = env->CallStaticObjectMethod(thread_class, current_thread);
    if (!thread || env->ExceptionCheck()) return nullptr;

    RomReader reader([&prefix](const std::string &relative) {
        std::unique_ptr<char, decltype(&std::free)> path(realpath((prefix + relative).c_str(), nullptr), std::free);
        if (!path) return std::string();
        std::string canonical(path.get());
        struct stat file;
        if (canonical.compare(0, prefix.size(), prefix) != 0 ||
            stat(canonical.c_str(), &file) != 0 || !S_ISREG(file.st_mode)) return std::string();
        return canonical;
    });
    for (jsize i = 0; i < count; ++i) {
        if (env->CallBooleanMethod(thread, is_interrupted) || env->ExceptionCheck()) return nullptr;
        auto value = static_cast<jstring>(env->GetObjectArrayElement(ids, i));
        if (env->ExceptionCheck()) return nullptr;
        const auto id = java_string(env, value);
        env->DeleteLocalRef(value);
        if (env->ExceptionCheck()) return nullptr;
        const char *match = "";
        if (id == "singe") match = "singe";
        else if (have_roms && !id.empty()) {
            const RomSet *roms = find_rom_set(id.c_str(), revisions[i]);
            if (roms && is_installed(reader, *roms)) match = roms->id;
        }
        jstring entry = env->NewStringUTF(match);
        if (!entry) return nullptr;
        env->SetObjectArrayElement(result, i, entry);
        env->DeleteLocalRef(entry);
        if (env->ExceptionCheck()) return nullptr;
    }
    return result;
}


extern "C" JNIEXPORT jstring JNICALL
Java_org_hypseus_android_RomInventory_nativeResolve(JNIEnv *env, jclass, jstring game, jint version)
{
    const auto id = java_string(env, game);
    if (env->ExceptionCheck()) return nullptr;
    if (id == "singe") return env->NewStringUTF("singe");
    const RomSet *roms = find_rom_set(id.c_str(), version, true);
    return env->NewStringUTF(roms ? roms->id : "");
}
