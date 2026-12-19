/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONObject;

/** Run with the Android org.json implementation on the host classpath. */
public final class ExternalLibraryTest {
    private static void check(boolean ok, String message) {
        if (!ok) throw new AssertionError(message);
    }

    private static void unavailable(File file, File home, String id) throws Exception {
        try {
            ExternalLibrary.find(file, home, id);
            throw new AssertionError("Unexpected launch for " + id);
        } catch (IOException expected) {
            check(!expected.getMessage().isEmpty(), "Missing launch error");
        }
    }

    public static void main(String[] args) throws Exception {
        try {
            Path root = Files.createDirectories(Path.of(args[0], "card"));
            Path game = Files.createDirectories(root.resolve("singe/demo"));
            Files.writeString(game.resolve("demo.txt"), "./\n0 disc.m2v\n");
            Files.write(game.resolve("disc.m2v"), new byte[]{0});
            Files.writeString(game.resolve("demo.singe"), "-- fixture");
            File home = root.toFile();
            LaunchConfig script = GameScanner.scan(home, List.of(), () -> false).games.get(0);
            LaunchConfig rom = new LaunchConfig("existing-id", "Ace \"A\" · 日本語", "ace",
                    "ace.txt", "", "-version 3 -fastboot -linear_scale -novsync", MoveMode.MAX_SCORE, true,
                    LaunchConfig.SCORE_LEFT, 2, 1, "ace", "3", 2);
            Files.write(Files.createDirectories(root.resolve("artwork")).resolve("ace.png"), new byte[]{1});
            File file = Path.of(args[0], "Hypcade", ExternalLibrary.FILE).toFile();
            unavailable(file, home, "unknown");
            ExternalLibrary.publish(file, home, List.of(rom, script), List.of(rom, script));
            JSONObject json = new JSONObject(Files.readString(file.toPath()));
            JSONArray games = json.getJSONArray("games");
            check(json.getInt("version") == 1 && games.length() == 2, "Library schema");
            JSONObject first = games.getJSONObject(0);
            check(LaunchConfig.splitArguments(first.getString("extra")).equals(List.of("-version", "3")),
                    "Fixed launch flags leaked into the library");
            check(first.getString("type").equals("daphne") && first.getString("title").equals(rom.name)
                    && first.getString("image").equals("artwork/ace.png"), "Daphne metadata");
            check(games.getJSONObject(1).getString("type").equals("singe")
                    && !games.getJSONObject(1).has("image"), "Missing artwork");
            check(GameProfiles.fields(ExternalLibrary.find(file, home, rom.id)).equals(GameProfiles.fields(rom)),
                    "Lost settings");
            unavailable(file, home, "");
            unavailable(file, home, "../ace.txt");
            unavailable(file, game.toFile(), rom.id);
            first.put("title", "Edited");
            Files.writeString(file.toPath(), json.toString());
            check(ExternalLibrary.find(file, home, rom.id).name.equals("Edited"), "Ignored library edit");
            List<LaunchConfig> all = List.of(script, rom);
            ExternalLibrary.save(file, home, all, all);
            unavailable(file, home, rom.id);
            check(ExternalLibrary.load(file, home, true).size() == 2, "Lost inactive ROM settings");
            File other = Files.createDirectories(root.resolveSibling("other")).toFile();
            LaunchConfig different = new LaunchConfig(script.id, "Other folder", "singe",
                    script.framefile, script.script, "-fastboot");
            ExternalLibrary.publish(file, other, List.of(different), List.of(different));
            unavailable(file, home, script.id);
            check(ExternalLibrary.find(file, other, script.id).name.equals("Other folder"), "Wrong active folder");
            List<LaunchConfig> restored = ExternalLibrary.load(file, home, true);
            check(restored.size() == 2 && restored.get(0).name.equals(script.name), "Folder switch lost settings");
            ExternalLibrary.save(file, home, restored, List.of(script));
            check(ExternalLibrary.load(file, other, true).size() == 1, "Other folder was overwritten");
            LaunchConfig saved = ExternalLibrary.find(file, home, script.id);
            saved.arguments(home);
            check(GameScanner.scan(home, List.of(saved), () -> false).games.get(0).id.equals(script.id),
                    "Rescan changed script ID");
            Files.delete(game.resolve("demo.singe"));
            check(GameScanner.scan(home, List.of(saved), () -> false).games.isEmpty(), "Missing script");
            ExternalLibrary.save(file, home, all, List.of());
            unavailable(file, home, script.id);
            check(ExternalLibrary.load(file, home, true).size() == 2, "Lost settings for missing game");
            check(new JSONObject(Files.readString(file.toPath())).getJSONArray("games").length() == 0,
                    "Unavailable games in public list");
            Files.writeString(file.toPath(), "{");
            unavailable(file, home, script.id);
            try {
                ExternalLibrary.save(file, home, all, List.of());
                throw new AssertionError("Overwrote damaged library");
            } catch (IOException expected) {
                check(Files.readString(file.toPath()).equals("{"), "Failed write changed original file");
            }
            System.out.println("External game library regressions passed");
        } finally {
            ExternalLibrary.writer.shutdown();
        }
    }
}
