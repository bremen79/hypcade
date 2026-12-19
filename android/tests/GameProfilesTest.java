/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import android.content.SharedPreferences;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

final class GameProfilesTest {
    static final class Preferences implements SharedPreferences {
        private final Map<String, String> values = new HashMap<>();

        @Override public String getString(String key, String fallback) {
            return values.getOrDefault(key, fallback);
        }

        @Override public boolean contains(String key) { return values.containsKey(key); }

        @Override public Editor edit() {
            return new Editor() {
                private final Map<String, String> changes = new HashMap<>();

                @Override public Editor putString(String key, String value) {
                    changes.put(key, value);
                    return this;
                }

                @Override public Editor remove(String key) { return putString(key, null); }

                @Override public void apply() {
                    changes.forEach((key, value) -> {
                        if (value == null) values.remove(key);
                        else values.put(key, value);
                    });
                }
            };
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    static void run(Path temp) throws Exception {
        Path first = fixture(temp.resolve("library-a"), "2");
        Path second = fixture(temp.resolve("library-b"), "3");
        Preferences preferences = new Preferences();
        preferences.edit().putString("profiles", "version on first card").putString("draft", "first draft").apply();
        GameProfiles firstLibrary = new GameProfiles(preferences, first.toFile().getCanonicalPath());
        firstLibrary.adoptPreviousProfiles();
        check(firstLibrary.read("profiles", "").equals("version on first card"), "Upgrade dropped existing profiles");
        check(firstLibrary.read("draft", "").equals("first draft"), "Upgrade dropped the active profile");

        GameProfiles secondLibrary = new GameProfiles(preferences, second.toFile().getCanonicalPath());
        secondLibrary.adoptPreviousProfiles();
        check(secondLibrary.read("draft", "").isEmpty(), "A draft leaked between libraries");
        check(secondLibrary.read("profiles", "[]").equals("[]"), "Profiles leaked between libraries");
        LaunchConfig discovered = GameScanner.scan(second.toFile(), List.of(), () -> false).games.get(0);
        check(discovered.defaultVersion.equals("3"), "Identical framefile paths must use their own command defaults");

        LaunchConfig custom = new LaunchConfig(discovered.id, "My Ace", "ace", discovered.framefile,
                "", "-version 3 -fastboot", MoveMode.MAX_SCORE, true, LaunchConfig.SCORE_RIGHT,
                2, 1, "ace", "3", 2, 0);
        secondLibrary.save("selected", custom.id);
        GameProfiles restart = new GameProfiles(preferences, secondLibrary.directory);
        check(restart.read("selected", "").equals(custom.id), "Lost launcher selection");
        Map<String, Object> fields = GameProfiles.fields(custom);
        check(!fields.get("extra").toString().contains("-fastboot"), "Fast boot must not be saved");
        LaunchConfig decoded = GameProfiles.decode(custom.id, (key, fallback) ->
                fields.getOrDefault(key, fallback).toString());
        check(decoded.lives == 0, "Lost unlimited lives");
        check(discovered.lives == 3, "New game must start with three lives");
        check(fields.equals(GameProfiles.fields(decoded)), "Lost game settings");
        firstLibrary.imported();
        check(firstLibrary.read("profiles", "").isEmpty() && firstLibrary.read("draft", "").isEmpty(),
                "Private game data remained after import");

        secondLibrary.save("profiles", "second profile");
        secondLibrary.save("draft", "second draft");
        GameProfiles reopened = new GameProfiles(preferences, first.toFile().getCanonicalPath());
        check(reopened.read("profiles", "").isEmpty(), "Another folder leaked into the first");
        check(secondLibrary.read("draft", "").equals("second draft"), "Second library draft was not saved");
    }

    private static Path fixture(Path root, String revision) throws Exception {
        Path game = Files.createDirectories(root.resolve("ace.daphne"));
        Files.writeString(game.resolve("ace.txt"), "./\n0 disc.m2v\n");
        Files.write(game.resolve("disc.m2v"), new byte[]{0});
        Files.writeString(game.resolve("ace.commands"), "-version " + revision + "\n");
        return root;
    }
}
