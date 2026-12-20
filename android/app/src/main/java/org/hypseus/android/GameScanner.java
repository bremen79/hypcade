/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.UUID;
import java.util.function.BooleanSupplier;

/** Read-only discovery; never follows links outside the source or reads video payloads. */
final class GameScanner {
    static final class Result {
        final List<LaunchConfig> games = new ArrayList<>();
        int skipped;
        boolean limited;
        final List<String> commandErrors = new ArrayList<>();
    }
    static Result scan(File folder, List<LaunchConfig> saved, BooleanSupplier cancelled) throws IOException {
        File root = folder.getCanonicalFile();
        Result result = new Result();
        if (!root.isDirectory() || !root.canRead()) throw new IOException("Game folder is unavailable.");
        Set<String> visited = new HashSet<>(), discovered = new HashSet<>();
        // Explicit saved entries may use nonstandard framefile extensions.
        for (LaunchConfig config : saved) {
            if (cancelled.getAsBoolean()) return result;
            try {
                config.arguments(root);
                LaunchConfig selected = config;
                try { selected = config.discoverDefault(root); }
                catch (IOException | IllegalArgumentException unavailableDefault) { /* Saved settings remain authoritative. */ }
                if (discovered.add(config.framefile+"\n"+config.script)) result.games.add(selected);
            } catch (IOException | IllegalArgumentException unavailable) { /* Not on this card. */ }
        }
        List<File> pending = new ArrayList<>();
        pending.add(root);
        int count = 0;
        while (!pending.isEmpty() && !cancelled.getAsBoolean()) {
            File dir = pending.remove(pending.size()-1).getCanonicalFile();
            try { LaunchConfig.requireInside(root, dir); } catch (IOException outside) { continue; }
            if (!visited.add(dir.getPath())) continue;
            File[] files = dir.listFiles();
            if (files == null) { result.skipped++; continue; }
            Arrays.sort(files, Comparator.comparing(File::getName));
            SingeScripts scripts = null;
            for (File file : files) {
                if (cancelled.getAsBoolean()) return result;
                if (++count > 40000) { result.limited = true; pending.clear(); break; }
                if (file.getName().startsWith(".")) continue;
                if (file.isDirectory()) {
                    if (!file.getName().equalsIgnoreCase("roms")) pending.add(file);
                    continue;
                }
                String name = file.getName().toLowerCase(Locale.ROOT);
                if (!name.endsWith(".txt") && !name.endsWith(".frame") && !name.endsWith(".framefile")) continue;
                try {
                    String path = LaunchConfig.relativePath(root, file);
                    String game = LaunchConfig.inferGame(path);
                    String script = "";
                    // Keep explicit saved revisions and scripts, including nonstandard layouts.
                    LaunchConfig selected = null;
                    for (LaunchConfig old : saved) if (old.framefile.equals(path)) { selected = old; break; }
                    if (selected == null) {
                        if (game.isEmpty()) { result.skipped++; continue; }
                        if (game.equals("singe")) {
                            if (scripts == null) scripts = new SingeScripts(files);
                            File chosen = scripts.forFramefile(file.getName());
                            if (chosen == null) { result.skipped++; continue; }
                            script = LaunchConfig.relativePath(root, chosen);
                        }
                        String id = UUID.nameUUIDFromBytes((path+"\n"+script).getBytes(StandardCharsets.UTF_8)).toString();
                        try {
                            String commands = GameCommands.read(root, file);
                            String effective = RomCatalog.effectiveGame(game, GameCommands.split(commands));
                            String title = title(effective.isEmpty() ? game : effective, path);
                            selected = new LaunchConfig(id, title, game, path, script, commands);
                            selected.validateSettings();
                        }
                        catch (IOException | IllegalArgumentException invalid) {
                            if (result.commandErrors.size() < 5) result.commandErrors.add(path + ": " + invalid.getMessage());
                            continue;
                        }
                    }
                    selected.arguments(root); // validates framefile/media/script paths, without decoding/copying
                    if (discovered.add(selected.framefile+"\n"+selected.script)) result.games.add(selected);
                } catch (IOException | IllegalArgumentException invalid) { result.skipped++; }
            }
        }
        result.games.sort(Comparator.comparing((LaunchConfig c) -> c.name, String.CASE_INSENSITIVE_ORDER).thenComparing(c -> c.framefile));
        return result;
    }

    // Index once per Singe directory. The actual ZIP basename selects the startup script.
    private static final class SingeScripts {
        private final Map<String, List<File>> byName = new HashMap<>();
        private final List<File> loose = new ArrayList<>();

        SingeScripts(File[] files) {
            for (File file : files) {
                String name = file.getName().toLowerCase(Locale.ROOT);
                if ((!name.endsWith(".singe") && !name.endsWith(".zip")) || !file.isFile()) continue;
                byName.computeIfAbsent(name, key -> new ArrayList<>()).add(file);
                if (name.endsWith(".singe")) loose.add(file);
            }
        }

        File forFramefile(String framefile) {
            String stem = framefile.substring(0, framefile.lastIndexOf('.'));
            for (String suffix : new String[]{".singe", ".zip"}) {
                String expected = stem + suffix;
                List<File> matches = byName.get(expected.toLowerCase(Locale.ROOT));
                if (matches == null) continue;
                if (matches.size() == 1) return matches.get(0);
                for (File file : matches) if (file.getName().equals(expected)) return file;
                return null;
            }
            return loose.size() == 1 ? loose.get(0) : null;
        }
    }

    private static String title(String game, String path) {
        File parent = new File(path).getParentFile();
        String title = game.equals("singe") && parent != null ? parent.getName() : RomCatalog.name(game);
        return title + " · " + path;
    }
}
