/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import android.content.SharedPreferences;

import java.util.LinkedHashMap;
import java.util.Map;
import java.util.function.BiFunction;

/** Folder-specific launcher preferences. Game settings live in the library. */
final class GameProfiles {
    private final SharedPreferences preferences;
    final String directory;

    GameProfiles(SharedPreferences preferences, String directory) {
        this.preferences = preferences;
        this.directory = directory;
    }

    // Existing installations have one global profile set. Bind it once to the
    // folder selected at startup, before the user can switch libraries.
    void adoptPreviousProfiles() {
        if (directory.isEmpty()) return;
        SharedPreferences.Editor edit = preferences.edit();
        for (String name : new String[]{"profiles", "draft"}) {
            String previous = preferences.getString(name, null);
            if (previous == null) continue;
            if (!preferences.contains(key(name))) edit.putString(key(name), previous);
            edit.remove(name);
        }
        edit.apply();
    }

    String read(String name, String fallback) {
        return directory.isEmpty() ? fallback : preferences.getString(key(name), fallback);
    }

    void save(String name, String value) {
        if (!directory.isEmpty()) preferences.edit().putString(key(name), value).apply();
    }

    void imported() {
        if (preferences.contains(key("profiles")) || preferences.contains(key("draft")))
            preferences.edit().remove(key("profiles")).remove(key("draft")).apply();
    }

    static Map<String, Object> fields(LaunchConfig game) {
        Map<String, Object> values = new LinkedHashMap<>();
        values.put("title", game.name);
        values.put("game", game.game);
        values.put("framefile", game.framefile);
        values.put("script", game.script);
        values.put("extra", game.extraArguments);
        values.put("moves", game.moveMode);
        values.put("cue", game.timingCue);
        values.put("scoreLayout", game.scoreLayout);
        values.put("difficulty", game.difficulty);
        values.put("lives", game.lives);
        values.put("skill", game.skill);
        values.put("skillLayout", game.skillLayout);
        values.put("defaultGame", game.defaultGame);
        values.put("defaultVersion", game.defaultVersion);
        return values;
    }

    static LaunchConfig decode(String id, BiFunction<String, String, String> get) {
        return new LaunchConfig(id, get.apply("title", get.apply("name", "")), get.apply("game", "lair"),
                get.apply("framefile", ""), get.apply("script", ""), get.apply("extra", ""),
                Integer.parseInt(get.apply("moves", "0")), Boolean.parseBoolean(get.apply("cue", "false")),
                Integer.parseInt(get.apply("scoreLayout", "0")), Integer.parseInt(get.apply("difficulty", "-1")),
                Integer.parseInt(get.apply("skill", "0")), get.apply("defaultGame", ""),
                get.apply("defaultVersion", ""), Integer.parseInt(get.apply("skillLayout", "0")),
                Integer.parseInt(get.apply("lives", "3")));
    }

    private String key(String name) { return name + ":" + directory; }
}
