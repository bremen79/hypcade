/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

/** The validated picker choices in catalog order. */
final class RomInventory {
    private static final int DEFAULT_VERSION = -1;
    private static final int INVALID_VERSION = -2;

    final String[] games;
    final String active;
    final String detected;

    private RomInventory(String[] games, String active, String detected) {
        this.games = games;
        this.active = active;
        this.detected = detected;
    }

    private static final class Driver {
        static { System.loadLibrary("main"); }

        static String resolve(String game, int version) {
            return nativeResolve(game, version);
        }
        static String[] validate(File root, String[] games, int[] versions) {
            return nativeValidate(root.getPath(), games, versions);
        }
    }

    private static native String nativeResolve(String game, int version);
    private static native String[] nativeValidate(String root, String[] games, int[] versions);

    private static File romDirectory(File home) throws IOException {
        File root = home.getCanonicalFile();
        File roms = new File(root, "roms").getCanonicalFile();
        LaunchConfig.requireInside(root, roms);
        return roms;
    }

    static RomInventory scan(File home, String[] catalog, String game, String version,
                             String defaultGame, String defaultVersion) throws IOException {
        int active = catalog.length, detected = active + 1;
        String[] games = Arrays.copyOf(catalog, detected + 1);
        int[] versions = new int[games.length];
        Arrays.fill(versions, DEFAULT_VERSION);
        games[active] = game;
        games[detected] = defaultGame;
        configureVersion(games, versions, active, version);
        configureVersion(games, versions, detected, defaultVersion);

        String[] matches = Driver.validate(romDirectory(home), games, versions);
        if (matches == null) return null;
        List<String> available = new ArrayList<>();
        for (int i = 0; i < catalog.length; i++) {
            if (!matches[i].isEmpty()) available.add(catalog[i]);
        }
        return new RomInventory(available.toArray(new String[0]), matches[active], matches[detected]);
    }

    static List<LaunchConfig> available(File home, List<LaunchConfig> profiles) throws IOException {
        String[] games = new String[profiles.size()];
        int[] versions = new int[games.length];
        for (int i = 0; i < games.length; i++) {
            LaunchConfig config = profiles.get(i);
            games[i] = config.game;
            configureVersion(games, versions, i, RomCatalog.version(LaunchConfig.splitArguments(config.extraArguments)));
        }
        String[] matches = Driver.validate(romDirectory(home), games, versions);
        if (matches == null) throw new IOException("Could not check the installed ROMs.");
        List<LaunchConfig> result = new ArrayList<>();
        for (int i = 0; i < games.length; i++)
            if (!matches[i].isEmpty()) result.add(profiles.get(i));
        return result;
    }

    static String resolve(String game, String version) {
        int parsed = parseVersion(version);
        return parsed == INVALID_VERSION ? "" : Driver.resolve(game, parsed);
    }

    private static int parseVersion(String version) {
        if (version.isEmpty()) return DEFAULT_VERSION;
        if (version.matches("[+]?[0-9]+")) {
            try { return Integer.parseInt(version); }
            catch (NumberFormatException invalid) { return INVALID_VERSION; }
        }
        return INVALID_VERSION;
    }

    private static void configureVersion(String[] games, int[] versions, int index, String version) {
        if (games[index].equals("singe")) return;
        int parsed = parseVersion(version);
        if (parsed == INVALID_VERSION) games[index] = "";
        else versions[index] = parsed;
    }
}
