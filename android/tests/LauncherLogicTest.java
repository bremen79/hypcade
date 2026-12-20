/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.List;

/** Regression checks for the production launcher model, without Android UI. */
public final class LauncherLogicTest {
    private interface CheckedAction { void run() throws Exception; }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static void rejects(CheckedAction action, String message) throws Exception {
        try {
            action.run();
        } catch (IllegalArgumentException | IOException expected) {
            return;
        }
        throw new AssertionError(message);
    }

    private static void text(Path file, String value) throws IOException {
        Files.createDirectories(file.getParent());
        Files.write(file, value.getBytes(StandardCharsets.UTF_8));
    }

    private static String repeat(String value, int count) {
        StringBuilder result = new StringBuilder();
        for (int i = 0; i < count; ++i) result.append(value);
        return result.toString();
    }

    private static LaunchConfig config(String game, String frames, String script,
                                       String extra) {
        return new LaunchConfig("profile-id", "Example", game, frames, script, extra);
    }

    private static String valueAfter(List<String> arguments, String option) {
        int index = arguments.indexOf(option);
        check(index >= 0 && index + 1 < arguments.size(), "Missing option " + option);
        return arguments.get(index + 1);
    }

    private static void tokenization() throws Exception {
        check(LaunchConfig.inferGame("dle21.daphne/dle21.txt").equals("dle21"), "DLE21 detection");
        check(LaunchConfig.inferGame("ACE.TXT").equals("ace"), "Case-insensitive ACE detection");
        check(LaunchConfig.inferGame("lair2.daphne/video.txt").equals("lair2"), "Folder detection");
        check(LaunchConfig.inferGame("singe/game/video.txt").equals("singe"), "Singe detection");
        check(LaunchConfig.inferGame("dle21.daphne/lair.txt").isEmpty(), "Ambiguous revision must ask");
        check(LaunchConfig.inferGame("unknown/video.txt").isEmpty(), "Unknown must ask");
        LaunchConfig defaults = config("dle21", "game.txt", "", "");
        check(defaults.moveMode == MoveMode.OFF && !defaults.timingCue, "New profiles default assistance off");
        check(MoveMode.selected(-1) == MoveMode.OFF && MoveMode.selected(3) == MoveMode.OFF, "Reject invalid move modes");
        for (String game : new String[]{"lair_a", "lair_b", "lair_c", "lair_d", "lair_e", "lair_f", "laireuro", "lair_ita", "lair2"}) {
            check(Arrays.equals(MoveMode.labels(game), new String[]{"Off", "On"}), "Single policy uses On/Off: " + game);
            check(MoveMode.selected(game, MoveMode.FEWEST_MOVES) == MoveMode.MAX_SCORE, "Single-policy selection uses retained Max score: " + game);
            check(MoveMode.selected(game, MoveMode.OFF) == MoveMode.OFF, "Single policy preserves Off: " + game);
        }
        for (String game : new String[]{"dle11", "dle20", "dle21", "ace", "sae"}) {
            check(MoveMode.labels(game).length == 3, "Distinct policies retain both choices: " + game);
            check(MoveMode.selected(game, MoveMode.FEWEST_MOVES) == MoveMode.FEWEST_MOVES, "Preserve distinct Fewest policy: " + game);
        }
        LaunchConfig assisted = new LaunchConfig("old", "Game", "dle21", "game.txt", "", "", MoveMode.MAX_SCORE, true).withId("new");
        check(assisted.moveMode == MoveMode.MAX_SCORE && assisted.timingCue, "Profile identity changes preserve assistance");
        List<String> words = List.of("-bezel", "a # b\\c\".png", "single'quote", "-blend");
        check(GameCommands.split(GameCommands.join(words)).equals(words), "Lossless argument quoting");
        check(GameCommands.split(null).isEmpty(), "Null extra options should be empty");
        check(GameCommands.split("  \t \n ").isEmpty(), "Whitespace should be empty");
        List<String> actual = GameCommands.split(
                "-bezel \"pics/art with spaces.png\" 'literal $HOME' escaped\\ value \"quote\\\"value\"");
        check(actual.equals(Arrays.asList("-bezel", "pics/art with spaces.png", "literal $HOME",
                "escaped value", "quote\"value")), "Quoted arguments or literal content changed: " + actual);
        check(GameCommands.split("'literal\\path'").equals(Arrays.asList("literal\\path")),
                "Single-quoted backslash should remain literal");
        rejects(() -> GameCommands.split("\"unterminated"), "Unclosed quote accepted");
        rejects(() -> GameCommands.split("dangling\\"), "Dangling escape accepted");
        rejects(() -> GameCommands.split("''"), "Empty quoted argument accepted");
        rejects(() -> GameCommands.split("unsafe\0suffix"), "NUL accepted");
        check(GameCommands.split(repeat("x ", 128)).size() == 128, "128-argument boundary changed");
        rejects(() -> GameCommands.split(repeat("x ", 129)), "Unbounded argument count");
        rejects(() -> GameCommands.split(repeat("x", 8193)), "Unbounded input length");
    }

    private static void settingsBounds() throws Exception {
        config("lair", "", "", repeat("a", 398)).validateSettings();
        rejects(() -> config("lair", "", "", repeat("a", 399)).validateSettings(),
                "Oversized native argument accepted");
        config("lair", "", "", repeat("é", 199)).validateSettings();
        rejects(() -> config("lair", "", "", repeat("é", 200)).validateSettings(),
                "Native bound must count UTF-8 bytes, not Java characters");
        rejects(() -> config("../lair", "", "", "").validateSettings(), "Invalid game ID accepted");
        for (String option : Arrays.asList("-homedir", "-DATADIR", "-romdir", "-ramdir", "-framefile", "-script", "-zlua", "-scorebezel", "-useoverlaysb")) {
            rejects(() -> config("lair", "", "", option + " alternative").validateSettings(),
                    "Managed option override accepted: " + option);
        }
        for (String option : Arrays.asList("-manymouse", "-scoreboard", "-usbscoreboard", "-scorepanel")) {
            rejects(() -> config("lair", "", "", option).validateSettings(),
                    "Unsupported platform option accepted: " + option);
        }
    }

    private static void pathsAndArguments(Path test) throws Exception {
        Path home = Files.createDirectories(test.resolve("home"));
        Path media = Files.createDirectories(home.resolve("vldp/demo"));
        text(media.resolve("intro.m2v"), "fixture");
        text(media.resolve("main.m2v"), "fixture");
        text(media.resolve("frames.txt"), "./\r\n-20 intro.m2v\r\n+10 main.m2v ignored trailing text");
        File root = home.toFile();
        LaunchConfig arcade = config("LAIR", "vldp/demo/frames.txt", "", "-FASTBOOT -fastboot -linear_scale");
        List<String> argv = Arrays.asList(arcade.arguments(root));
        check(java.util.Collections.frequency(argv,"-fastboot")==1 && !argv.contains("-FASTBOOT") && java.util.Collections.frequency(argv,"-nosplash")==1,
                "Fast boot and splash suppression are independent launch options");
        for (String game : RomCatalog.selectableGames()) {
            if (game.equals("singe")) continue;
            List<String> startup = Arrays.asList(config(game,"vldp/demo/frames.txt","","-nosplash -NOSPLASH -NOVSYNC -linear_scale -LINEAR_SCALE").arguments(root));
            check(java.util.Collections.frequency(startup,"-nosplash")==1 && !startup.contains("-NOSPLASH"),
                    "Suppress splash exactly once for " + game);
            check(java.util.Collections.frequency(startup,"-linear_scale")==1 && !startup.contains("-LINEAR_SCALE")
                    && !startup.contains("-NOVSYNC"), "Fixed scaling and V-sync for " + game);
            check(java.util.Collections.frequency(startup,"-fastboot")==1, "Pass fast boot once for " + game);
        }
        check(!argv.contains("-scorebezel"), "Score/lives default off");
        for (String game : RomCatalog.selectableGames()) {
            check(config(game,"vldp/demo/frames.txt","", "").scoreLayout==LaunchConfig.SCORE_OFF,
                    "Default score display must be Off: " + game);
            if (!RomCatalog.supportsScorePlacement(game)) continue;
            check(Arrays.equals(LaunchConfig.scoreLayouts(game), new String[]{"Off","Left","Right","Center"}),
                    "Common score layouts: " + game);
            for (int layout=0;layout<=LaunchConfig.SCORE_CENTER;layout++) {
                LaunchConfig placed=new LaunchConfig("id","test",game,"vldp/demo/frames.txt","","",
                        MoveMode.OFF,false,layout);
                List<String> launch=Arrays.asList(placed.arguments(root));
                check(launch.contains("-scorebezel")== (layout!=0), "Score choice: " + game);
                check(!launch.contains("-dedannunbezel"), "Score must not imply skill artwork");
                if(layout!=0)check(valueAfter(launch,"-scorebezel_layout").equals(
                        LaunchConfig.SCORE_LAYOUTS[layout].toLowerCase(java.util.Locale.ROOT)), "Layout argument");
                check(placed.withId("copy").scoreLayout==layout,"Saved score layout");
            }
        }
        for(String game:new String[]{"ace","ace_a","ace_a2","sae","aceeuro"}) {
            for(int score=0;score<4;score++)for(int skillDisplay=0;skillDisplay<3;skillDisplay++) {
                LaunchConfig placed=new LaunchConfig("id","test",game,"vldp/demo/frames.txt","","",
                        MoveMode.OFF,false,score,-1,0,game,"",skillDisplay);
                List<String> launch=Arrays.asList(placed.arguments(root));
                check(launch.contains("-scorebezel")== (score!=0),"Independent score choice");
                check(launch.contains("-dedannunbezel")== (skillDisplay!=0),"Independent skill choice");
                if(skillDisplay!=0)check(valueAfter(launch,"-skillbezel_layout").equals(
                        LaunchConfig.SKILL_LAYOUTS[skillDisplay].toLowerCase(java.util.Locale.ROOT)),"Skill placement");
                check(placed.withId("copy").skillLayout==skillDisplay,"Saved skill layout");
            }
        }
        int supportedLives = 0;
        for (String game : RomCatalog.selectableGames()) {
            if (!RomCatalog.supportsLives(game)) continue;
            supportedLives++;
            for (int lives : new int[]{3, 5, 0}) {
                LaunchConfig config = new LaunchConfig("id", "test", game, "vldp/demo/frames.txt", "", "-LIVES 5 -lives 9",
                        MoveMode.OFF, false, 0, -1, 0, game, "", 0, lives);
                List<String> launch = Arrays.asList(config.withId("new").withDefault(game, "").arguments(root));
                check(java.util.Collections.frequency(launch, "-lives") == 1 && !launch.contains("-LIVES"),
                        "Only the selected lives option should reach the driver");
                check(valueAfter(launch, "-lives").equals(Integer.toString(lives)), "Lives for " + game);
            }
        }
        check(supportedLives == 30, "Lives coverage");
        check(!RomCatalog.supportsLives("singe") && !RomCatalog.supportsLives("esh"), "Unsupported lives");
        LaunchConfig noScore = new LaunchConfig("id","test","lair","vldp/demo/frames.txt","","",MoveMode.OFF,false,0);
        check(Arrays.asList(noScore.arguments(root)).contains("-noscoreboard"),"Off suppresses legacy score overlay");
        for (String game : new String[]{"laireuro", "lair_ita"}) {
            LaunchConfig hidden = new LaunchConfig("id", "test", game, "vldp/demo/frames.txt", "", "",
                    MoveMode.OFF, false, LaunchConfig.SCORE_OFF);
            check(!Arrays.asList(hidden.arguments(root)).contains("-noscoreboard"), "Preserve European native ROM text");
            String version = game.equals("lair_ita") ? "2" : "1";
            check(RomCatalog.supportsScore(RomCatalog.effectiveGame(game, Arrays.asList("-version", version))), "Mapped European revision");
            check(!RomCatalog.supportsScore(RomCatalog.effectiveGame(game, Arrays.asList("-version", "99"))), "Unknown European revision");
            check(!Arrays.asList(config(game,"vldp/demo/frames.txt","", "-version 3").arguments(root)).contains("-scorebezel"),
                    "Unmapped European revision has no RAM scoreboard");
        }
        for (String unsupported : new String[]{ "singe", "cliff"})
            check(!RomCatalog.supportsScore(unsupported), "No optional scoreboard for " + unsupported);
        check(!Arrays.asList(config("lair2", "vldp/demo/frames.txt", "", "").arguments(root)).contains("-scorebezel"),
                "DL2 US 3.19 score display defaults off");
        check(RomCatalog.supportsScore(RomCatalog.effectiveGame("lair2", Arrays.asList("-version", "5"))), "3.18 has its own scoreboard layout");
        check(RomCatalog.supportsScore(RomCatalog.effectiveGame("lair2", Arrays.asList("-version", "6"))), "Explicit 3.19 scoreboard");
        check(!Arrays.asList(config("lair2", "vldp/demo/frames.txt", "", "-version 5").arguments(root)).contains("-scorebezel"),
                "DL2 US 3.18 score display defaults off");
        File privateState = Files.createDirectories(test.resolve("private-state")).toFile();
        List<String> separated = Arrays.asList(arcade.arguments(root, privateState));
        check(valueAfter(separated, "-homedir").equals(privateState.getCanonicalPath()), "State must be private");
        check(valueAfter(separated, "-datadir").equals(root.getCanonicalPath()), "Media must remain at source");
        check(valueAfter(separated, "-romdir").equals(new File(root, "roms").getCanonicalPath()), "ROM source changed");
        check(valueAfter(separated, "-ramdir").equals(new File(privateState, "ram").getCanonicalPath()), "RAM must be private");
        check(argv.get(0).equals("lair") && argv.get(1).equals("vldp"), "SDL argv[0] handling changed");
        check(valueAfter(argv, "-homedir").equals(root.getCanonicalPath()), "Wrong home directory");
        check(valueAfter(argv, "-datadir").equals(root.getCanonicalPath()), "Wrong data directory");
        check(valueAfter(argv, "-framefile").equals(media.resolve("frames.txt").toFile().getCanonicalPath()),
                "Relative framefile did not become a native path");
        check(argv.contains("-fullscreen") && argv.contains("-gamepad"),
                "Required Android options missing");


        text(home.resolve("singe/game with spaces/start.singe"), "fixture");
        List<String> singe = Arrays.asList(config("singe", "vldp/demo/frames.txt",
                "singe/game with spaces/start.singe", "").arguments(root));
        check(java.util.Collections.frequency(singe,"-nosplash")==1 && java.util.Collections.frequency(singe,"-fastboot")==1
                && singe.contains("-linear_scale") && !singe.contains("-novsync"),
                "Singe receives the same fixed launch flags");
        check(valueAfter(singe, "-script").endsWith("game with spaces/start.singe"), "Script path was split");
        check(!singe.contains("-zlua"), "Plain script passed as ZIP");
        text(home.resolve("roms/package.ZIP"), "fixture");
        List<String> zip = Arrays.asList(config("singe", "vldp/demo/frames.txt", "roms/package.ZIP", "").arguments(root));
        check(zip.contains("-zlua") && !zip.contains("-script"), "ZIP mode missing");

        Path otherMedia = Files.createDirectories(home.resolve("vldp/video directory"));
        text(otherMedia.resolve("clip.m2v"), "fixture");
        text(media.resolve("relative.txt"), "..\\video directory\n0 clip.m2v\n");
        config("lair", "vldp/demo/relative.txt", "", "").arguments(root);

        check(LaunchConfig.relativePath(root, root).isEmpty(), "Root relative path");
        check(LaunchConfig.relativePath(root, home.resolve("vldp/demo/../video directory/clip.m2v").toFile())
                .equals("vldp/video directory/clip.m2v"), "Canonical relative path with spaces");
        check(LaunchConfig.relativePath(new File("/"), root).equals(root.getCanonicalPath().substring(1)),
                "Filesystem root containment");
        Path sibling = Files.createDirectories(test.resolve("home-other"));
        text(sibling.resolve("outside.m2v"), "fixture");
        rejects(() -> LaunchConfig.requireInside(root, sibling.resolve("outside.m2v").toFile()),
                "A shared path prefix escaped containment");
        rejects(() -> LaunchConfig.resolveFile(root, "../home-other/outside.m2v", "video"), "Traversal accepted");
        rejects(() -> LaunchConfig.resolveFile(root, media.resolve("main.m2v").toString(), "video"),
                "Absolute launcher path accepted");
        rejects(() -> LaunchConfig.resolveFile(root, "content://provider/document/1", "video"),
                "Content URI was passed as a filesystem path");
        rejects(() -> LaunchConfig.resolveFile(root, "C:\\games\\movie.m2v", "video"), "Windows path accepted");
        rejects(() -> LaunchConfig.resolveFile(root, "vldp/demo/missing.m2v", "video"), "Missing file accepted");

        // This check uses the real filesystem rather than a path-string mock.
        try {
            Files.createSymbolicLink(home.resolve("linked-video.m2v"), sibling.resolve("outside.m2v"));
            rejects(() -> LaunchConfig.resolveFile(root, "linked-video.m2v", "video"), "Symlink escaped containment");
            rejects(() -> LaunchConfig.relativePath(root, home.resolve("linked-video.m2v").toFile()),
                    "Relative path followed a link outside the selected folder");
        } catch (UnsupportedOperationException | java.nio.file.FileSystemException unsupported) {
            System.out.println("Symlink fixture unavailable on this host: " + unsupported.getClass().getSimpleName());
        }

        String full = "./\n-5 main.m2v\n+0 main.m2v\n00 main.m2v\n" + "1 main.m2v\n".repeat(497);
        text(media.resolve("full.txt"), full);
        config("lair", "vldp/demo/full.txt", "", "").arguments(root);
        for (String contents : Arrays.asList(full + "2 main.m2v\n", "./\n1 main.m2v\n0 main.m2v\n", "", "\n0 main.m2v\n", "\ufeff./\n0 main.m2v\n",
                "C:\\videos\n0 main.m2v\n", "./\n# standalone comment\n", "./\n0 absent.m2v\n",
                "./\n2147483648 main.m2v\n", "./\n")) {
            text(media.resolve("bad.txt"), contents);
            rejects(() -> config("lair", "vldp/demo/bad.txt", "", "").arguments(root),
                    "Invalid framefile accepted: " + contents.replace('\n', '|'));
        }
        text(media.resolve("bad.txt"), sibling.toString() + "\n0 outside.m2v\n");
        rejects(() -> config("lair", "vldp/demo/bad.txt", "", "").arguments(root),
                "Framefile redirected video outside the game root");
    }

    private static int lastBank(List<String> options, int bank) {
        int value = -1;
        for (int i = 0; i + 2 < options.size(); i++)
            if (options.get(i).equals("-bank") && options.get(i + 1).equals(Integer.toString(bank)))
                value = Integer.parseInt(options.get(i + 2), 2) ^ 255;
        return value;
    }

    private static void difficulties() {
        List<String> inherited = Arrays.asList("-bank", "0", "11011101", "-bank", "1", "00100111", "-blend");
        for (int level = 0; level < 4; level++) {
            List<String> options = GameDifficulty.arguments("lair", level, 0, inherited);
            check((lastBank(options, 0) & ~4) == (0x22 & ~4), "Difficulty changed coinage/lives in bank A");
            check((lastBank(options, 1) & ~0x90) == (0xd8 & ~0x90), "Difficulty changed other bank B switches");
            check(options.contains("-blend"), "Difficulty dropped native options");
            check((lastBank(options, 0) & 4) == (level < 2 ? 4 : 0), "Wrong DL difficulty mode");
            check((lastBank(options, 1) & 0x90) == (level == 0 || level == 3 ? 0x10 : 0), "Wrong DL difficulty progression");
        }
        List<String> duplicate = Arrays.asList("-bank", "0", "11111111", "-bank", "0", "10101010");
        check((lastBank(GameDifficulty.arguments("lair", 2, 0, duplicate), 0) & ~4) == (0x55 & ~4), "Last bank setting not preserved");
        for (String game : Arrays.asList("dle11", "dle20")) {
            check(RomCatalog.supportsLives(game) && MovePolicyCatalog.hasFewest(game), "Enhanced settings " + game);
        }
        check(GameDifficulty.choices("dle11").length == 4 && GameDifficulty.importedSelection("dle11", Arrays.asList()) == 0, "Enhanced starts on Easy");
        for (int level = 0; level < 4; level++) {
            List<String> options = GameDifficulty.arguments("dle11", level, 0, inherited);
            check(((lastBank(options, 1) & 128) != 0) == (level == 0), "Enhanced Easy gate");
            check(GameDifficulty.importedSelection("dle11", options) == level, "Enhanced difficulty round trip");
        }
        check(GameDifficulty.choices("dle21").length == 1, "DLE21 must not expose difficulty");
        check(GameDifficulty.choices("lair2").length == 5, "DL2 must show actual levels, with no default choice");
        check(GameDifficulty.choices("lair2", Arrays.asList("-version", "5")).length == 1, "Unverified DL2 revision enabled");
        check(GameDifficulty.choices("lair2_211", Arrays.asList("-version", "6")).length == 5, "US 3.19 preset should follow the override");
        check(GameDifficulty.importedSelection("laireuro", Arrays.asList("-version", "2")) == 0,
                "An Italian override must use the Italian factory switches");
        for (int i = 0; i <= 4; i++) {
            List<String> options = GameDifficulty.arguments("lair2", i, 0, Arrays.asList("-preset", "2", "-blend"));
            check(options.get(options.size() - 2).equals("-preset"), "DL2 must use the existing preset hook");
            check(options.get(options.size() - 1).equals(Integer.toString(i)), "Wrong DL2 difficulty argument");
            check(options.contains("-blend"), "DL2 difficulty dropped other options");
            check(options.size() == 3, "Duplicate DL2 preset");
        }
        check(GameDifficulty.importedSelection("lair2", Arrays.asList("-preset", "3")) == 3, "Command-file difficulty not imported");
        List<String> aceBanks = Arrays.asList("-bank", "0", "11000010", "-bank", "1", "00000001", "-blend");
        int[] aceBits = {0x0c, 4, 8, 0};
        check(GameDifficulty.choices("ace").length == 4, "Space Ace operator difficulty should have four explicit DIP choices");
        check(GameDifficulty.importedSelection("ace", Arrays.asList()) == 0, "Space Ace factory DIP setting decoded incorrectly");
        for (int i = 0; i < aceBits.length; i++) {
            List<String> options = GameDifficulty.arguments("ace", i, 0, aceBanks);
            check((lastBank(options, 0) & 0x0c) == aceBits[i], "Wrong Space Ace difficulty DIP polarity");
            check((lastBank(options, 0) & ~0x0c) == (0x3d & ~0x0c), "Space Ace difficulty changed coinage, lives or audio");
            check(lastBank(options, 1) == 0xfe && options.contains("-blend"), "Space Ace difficulty changed unrelated options");
            check(GameDifficulty.importedSelection("ace", options) == i, "Saved Space Ace difficulty did not read back");
        }
        for (int i = 0; i < 3; i++) check(GameDifficulty.startSkill("ace", i) == i + 1, "Wrong Ace skill switch");
        check(GameDifficulty.startSkill("lair", 2) == 0, "Skill switch leaked into another game");
        check(GameDifficulty.selected("ace", 9) == 0, "Out-of-range difficulty accepted");
        for (int skill = 0; skill < 3; skill++) {
            int value = lastBank(GameDifficulty.arguments("sae", 1, skill, Arrays.asList()), 1);
            check((value & 0x60) == new int[]{0x60, 0x20, 0x40}[skill], "SAE operator skill selector");
            check((value & 0x80) == 0, "SAE hard setting preserved alongside skill");
        }
        check((lastBank(GameDifficulty.arguments("cliff", 0, 0, Arrays.asList()), 0) & 15) == 15, "Wrong easiest Cliff setting");
        check((lastBank(GameDifficulty.arguments("cliff", 15, 0, Arrays.asList()), 0) & 15) == 0, "Wrong hardest Cliff setting");
        check(lastBank(GameDifficulty.arguments("roadblaster", 0, 0, Arrays.asList()), 1) == 0xf8, "Road Blaster defaults changed beyond difficulty");
        check(lastBank(GameDifficulty.arguments("roadblaster", 1, 0, Arrays.asList()), 1) == 0xe8, "Wrong active-low Road Blaster difficulty");
        String[] dipGames = {"lair", "lair_a", "lair_b", "lair_c", "lair_d", "lair_e", "lair_f",
                "ace", "ace_a", "ace_a2", "sae", "roadblaster", "cliff", "cliffalt", "cliffalt2"};
        for (String game : dipGames) {
            String[] choices = GameDifficulty.choices(game);
            for (int i = 0; i < choices.length; i++) {
                check(!choices[i].equalsIgnoreCase("Game default"), "Placeholder difficulty in " + game);
                check(GameDifficulty.importedSelection(game, GameDifficulty.arguments(game, i, 0, inherited)) == i,
                        "Difficulty did not round-trip for " + game + " level " + i);
            }
            check(GameDifficulty.selected(game, -1) == GameDifficulty.importedSelection(game, Arrays.asList()),
                    "Unset difficulty does not match native defaults for " + game);
        }
        check(GameDifficulty.importedSelection("lair", Arrays.asList()) == 0, "DL factory setting is Easy");
        check(GameDifficulty.choices("dle21").length == 1, "DLE21 author removed difficulty settings");
        check(GameDifficulty.importedSelection("lair_a", Arrays.asList()) == 2, "Early DL factory progression is after 5 scenes");
        check(GameDifficulty.importedSelection("laireuro", Arrays.asList()) == 3, "European factory difficulty is Level 3");
        check(GameDifficulty.importedSelection("lair_ita", Arrays.asList()) == 0, "Italian factory difficulty is Level 0");
        for (String game : new String[]{"laireuro", "lair_ita"}) {
            check(GameDifficulty.choices(game).length == 4, "European board exposes four native difficulty settings");
            for (int level=0; level<4; level++) {
                List<String> options=GameDifficulty.arguments(game,level,0,inherited);
                check((lastBank(options,0)&0xc0)==((3-level)<<6), "Wrong European difficulty bits");
                check((lastBank(options,0)&0x3f)==(0x22&0x3f), "European difficulty changed unrelated bank-A bits");
                check(lastBank(options,1)==0xd8, "European difficulty changed bank B");
                check(GameDifficulty.importedSelection(game,options)==level, "European difficulty does not round-trip");
            }
        }
        check(GameDifficulty.importedSelection("cliff", Arrays.asList()) == 2, "Cliff factory setting is Level 2");
        check(GameDifficulty.importedSelection("cliffalt", Arrays.asList()) == 0, "Alternate Cliff factory setting is Level 0");
        for (int a : new int[]{0, 4}) for (int b : new int[]{0x80, 0x90})
            check(GameDifficulty.importedSelection("lair", Arrays.asList("-bank", "0", Integer.toBinaryString(a ^ 255),
                    "-bank", "1", Integer.toBinaryString(b ^ 255))) == 0, "DL alternate Easy DIP combination not decoded");
        LaunchConfig profile = new LaunchConfig("id", "Ace", "ace", "ace.txt", "", "", MoveMode.OFF, false, LaunchConfig.SCORE_LEFT, 2, 1);
        check(profile.withId("other").difficulty == 2 && profile.withId("other").skill == 1, "Copy lost game difficulty or skill");
    }

    public static void main(String[] arguments) throws Exception {
        romChoices(Paths.get(arguments[0]));
        commandVersions(Paths.get(arguments[0]));
        GameProfilesTest.run(Paths.get(arguments[0]));
        savedDl2Difficulty(Paths.get(arguments[0]));
        difficulties();
        tokenization();
        settingsBounds();
        pathsAndArguments(Paths.get(arguments[0]));
        System.out.println("Launcher model regressions passed");
    }

    private static void romChoices(Path temporary) throws Exception {
        String[] choices = RomCatalog.selectableGames();
        List<String> menu = Arrays.asList(choices);
        check(menu.get(0).equals("astron") && menu.get(menu.size() - 1).equals("uvt"),
                "ROM selector starts with Astron Belt and ends with Us vs. Them");
        int dl2 = menu.indexOf("lair2");
        check(dl2 >= 0 && menu.subList(dl2, dl2 + 9).equals(Arrays.asList("lair2", "lair2_318", "lair2_315",
                "lair2_314", "lair2_300", "lair2_211", "lair2_319_euro", "lair2_316_euro", "lair2_319_span")),
                "DL2 revisions are grouped by region and newest first");
        for (String id : menu) {
            check(RomCatalog.label(id).endsWith("(" + id + ")"), "Missing readable ROM label: " + id);
            check(RomCatalog.effectiveGame(id, java.util.Collections.emptyList()).equals(id),
                    "Picker entry must resolve to its native ROM set: " + id);
        }
        check(!RomCatalog.isSelectable("dle20") && RomCatalog.label("dle21", "0").contains("(dle20)"),
                "Imported DLE 2.0 remains available through its version argument");
        check(RomCatalog.label("ace").equals("Space Ace A3 (ace)"), "Default Space Ace revision");
        check(RomCatalog.label("ace", "2").equals("Space Ace A2 (ace_a2)"), "Imported revision label");
        check(RomCatalog.label("lair2", "5").contains("US 3.18"), "Imported DL2 revision label");
        check(RomCatalog.label("ace", "999").contains("version 999"), "Unknown revisions remain visible");
        check(RomCatalog.label("lair_f", "3").contains("(lair_f)"), "F alias ignores a second revision");
        check(RomCatalog.label("ace_a2", "1").contains("(ace_a2)"), "Version 1 leaves the Space Ace alias active");
        check(RomCatalog.label("esh", "4").endsWith("eshfix7"), "Native-only Esh revisions resolve");
        List<String> options = Arrays.asList("-VERSION", "2", "-linear_scale", "-tag", "space and \"quotes\"", "path\\file");
        check(RomCatalog.checkedMenuIndex(choices, "ace_a2", true, true) == 0,
                "An active imported default checks the Default entry");
        check(RomCatalog.checkedMenuIndex(choices, "ace_a2", true, false)
                == menu.indexOf("ace_a2") + 1, "An explicit override checks its own row even when the ROM matches Default");
        check(RomCatalog.checkedMenuIndex(choices, "ace_a2", false, false) == menu.indexOf("ace_a2"),
                "A version argument checks the effective revision");
        check(RomCatalog.checkedMenuIndex(new String[]{"singe", "ace_a2"}, "ace", false, false) == -1,
                "A missing or unvalidated revision checks no row");
        List<String> explicit = GameCommands.split(GameCommands.withVersion(options, ""));
        check(explicit.equals(options.subList(2, options.size())), "Override removes only version and preserves quoted arguments");
        List<String> restored = GameCommands.split(GameCommands.withVersion(explicit, "2"));
        check(GameCommands.version(restored).equals("2"), "Default restores imported revision");
        check(GameCommands.version(GameCommands.split(GameCommands.withVersion(
                Arrays.asList("-version", "1", "-version", "3"), "2"))).equals("2"), "Replace repeated revision switches");

        Path root = temporary.resolve("rom-menu");
        text(root.resolve("ace.daphne/ace.txt"), ".\n0 video.m2v\n");
        text(root.resolve("ace.daphne/video.m2v"), "fixture");
        Path commands = root.resolve("ace.daphne/ace.commands");
        text(commands, "-version 2 -linear_scale");
        LaunchConfig discovered = GameScanner.scan(root.toFile(), java.util.Collections.emptyList(), () -> false).games.get(0);
        check(discovered.defaultGame.equals("ace") && discovered.defaultVersion.equals("2"), "Capture original imported selection");
        check(discovered.name.equals("Space Ace A2 · " + discovered.framefile), "Discovery names use the selected ROM");
        LaunchConfig fromOverride = new LaunchConfig("", "", "laireuro", discovered.framefile,
                "", "-version 2", MoveMode.MAX_SCORE, false, LaunchConfig.SCORE_LEFT);
        List<String> launch = Arrays.asList(fromOverride.arguments(root.toFile()));
        check(fromOverride.effectiveGame().equals("lair_ita") && launch.contains("-scorebezel"),
                "Score settings must follow the effective ROM");
        check(launch.get(0).equals("laireuro") && GameCommands.version(launch).equals("2"),
                "Preserve the native game and version arguments");
        check(lastBank(launch, 0) == 0xdf, "Use the Italian factory bank when launching the override");
        LaunchConfig overridden = new LaunchConfig(discovered.id, discovered.name, "ace_a", discovered.framefile,
                "", GameCommands.withVersion(GameCommands.split(discovered.extraArguments), ""),
                MoveMode.OFF, false, LaunchConfig.SCORE_LEFT, -1, 0, discovered.defaultGame, discovered.defaultVersion);
        text(commands, "-version 3");
        LaunchConfig saved = GameScanner.scan(root.toFile(), Arrays.asList(overridden), () -> false).games.get(0);
        check(saved.game.equals("ace_a") && saved.defaultVersion.equals("2") && saved.name.equals(overridden.name),
                "Rescan preserves override, captured default and profile name");
        check(saved.withId("copy").defaultVersion.equals("2"), "Copy preserves captured default");
        LaunchConfig missingDefault = overridden.withDefault("", "");
        LaunchConfig recovered = GameScanner.scan(root.toFile(), Arrays.asList(missingDefault), () -> false).games.get(0);
        check(recovered.defaultGame.equals("ace") && recovered.defaultVersion.equals("3"), "Initialize absent default from discovery inputs");
        check(recovered.game.equals("ace_a") && recovered.extraArguments.equals(overridden.extraArguments), "Initializing default must preserve saved choices");
        installedRoms(root);
    }

    private static void commandVersions(Path temporary) throws Exception {
        Path root = temporary.resolve("command-versions");
        String frames = "lair.daphne/lair.txt";
        Path framefile = root.resolve(frames);
        Path commands = root.resolve("lair.daphne/lair.commands");
        text(framefile, ".\n0 video.m2v\n");
        text(root.resolve("lair.daphne/video.m2v"), "fixture");

        for (String flag : List.of("-pal_sa", "-PAL_SA_SC", "-spaceace91", "-pal_dl", "-pal_dl_sc")) {
            boolean lair = flag.startsWith("-pal_dl");
            String source = lair ? "lair" : "ace";
            String other = lair ? "laireuro" : "ace91";
            text(commands, flag + " -blend");
            String imported = GameCommands.read(root.toFile(), framefile.toFile());
            LaunchConfig override = config(other, frames, "", imported);
            List<String> args = Arrays.asList(override.arguments(root.toFile()));
            check(!args.contains(flag) && args.contains("-blend"), "Incompatible conversion " + flag);
            check(Arrays.asList(config(source, frames, "", override.extraArguments + " -version 2")
                    .arguments(root.toFile())).contains(flag), "Lost conversion on restore " + flag);
        }

        for (String rom : List.of("lair2_318", "lair2_319_euro", "ace91")) {
            LaunchConfig other = config(rom, frames, "", "-PRESET 4 -blend");
            List<String> args = Arrays.asList(other.arguments(root.toFile()));
            check(!args.contains("-PRESET") && !args.contains("4") && args.contains("-blend"),
                    "Incompatible i86 preset " + rom);
        }
        List<String> unrelated = List.of("-preset", "1");
        check(GameDifficulty.arguments("badlands", 0, 0, unrelated).equals(unrelated), "Unrelated preset");
        text(commands, "-SOFTWARE_VIDEO -blend");
        String clean = GameCommands.read(root.toFile(), framefile.toFile());
        check(GameCommands.split(clean).equals(List.of("-blend")), "Retired command imported");
        LaunchConfig saved = config("lair", frames, "", "-software_video -blend");
        check(!Arrays.asList(saved.arguments(root.toFile())).contains("-software_video")
                && saved.extraArguments.contains("-blend"), "Retired flag in saved arguments");

        for (String duplicate : List.of("-version 2 -version 3", "-version 2\n-VERSION 2")) {
            text(commands, duplicate);
            rejects(() -> GameCommands.read(root.toFile(), framefile.toFile()),
                    "Manual framefile selection accepted duplicate versions");
            GameScanner.Result scan = GameScanner.scan(root.toFile(), List.of(), () -> false);
            check(scan.games.isEmpty() && scan.commandErrors.size() == 1
                    && scan.commandErrors.get(0).contains("one -version"),
                    "Discovery must report duplicate versions and skip the profile");
            rejects(() -> config("lair", frames, "", duplicate).arguments(root.toFile()),
                    "Launch accepted duplicate versions");
            check(Files.readString(commands).equals(duplicate), "Discovery rewrote the command file");
        }

        text(commands, "-version -fullscreen 2");
        rejects(() -> GameCommands.read(root.toFile(), framefile.toFile()), "Filtered flag supplied a revision");
        check(GameCommands.split(GameCommands.withVersion(List.of("-version", "-blend"), "2"))
                .equals(List.of("-blend", "-version", "2")), "Repair version without losing next flag");
        text(commands, "-VERSION 2 # -version 3\n-linear_scale");
        LaunchConfig valid = GameScanner.scan(root.toFile(), List.of(), () -> false).games.get(0);
        check(valid.defaultVersion.equals("2") && valid.effectiveGame().equals("lair_f"),
                "A single version must still select the same ROM in the picker and at launch");
        check(GameCommands.version(Arrays.asList(valid.arguments(root.toFile()))).equals("2"),
                "Launch must pass the same single version");
    }

    private static void installedRoms(Path root) throws IOException {
        Path program = root.resolve("roms/lair2/dl2_319.bin");
        Files.createDirectories(program.getParent());
        byte[] chip = new byte[0x10000];
        // Synthetic bytes with the expected checksum of DL2 US 3.19.
        byte[] suffix = {0x23, 0x55, (byte)0xab, 0x2f};
        System.arraycopy(suffix, 0, chip, chip.length - suffix.length, suffix.length);
        Files.write(program, chip);

        String[] choices = {"lair2", "lair2_211", "singe"};
        RomInventory available = RomInventory.scan(root.toFile(), choices, "lair2_211", "6", "lair2", "");
        check(Arrays.equals(available.games, new String[]{"lair2", "singe"})
                && available.active.equals("lair2") && available.detected.equals("lair2"),
                "Inventory uses the effective native revision and includes installed sets");

        LaunchConfig us = new LaunchConfig("id1", "US", "lair2_211", "us.txt", "", "-version 6");
        LaunchConfig missing = new LaunchConfig("id2", "Missing", "lair2_211", "us.txt", "", "");
        LaunchConfig singe = new LaunchConfig("id3", "Script", "singe", "game.txt", "game.singe", "");
        List<LaunchConfig> configs = List.of(us, missing, singe);
        check(RomInventory.available(root.toFile(), configs).equals(List.of(us, singe)),
                "Shared library must use the saved revision and omit missing ROMs");

        chip[0] = 1;
        Files.write(program, chip);
        check(RomInventory.available(root.toFile(), configs).equals(List.of(singe)),
                "A corrupted ROM must not be shared");
        RomInventory invalid = RomInventory.scan(root.toFile(), choices, "lair2", "", "lair2", "");
        check(Arrays.equals(invalid.games, new String[]{"singe"})
                && invalid.active.isEmpty() && invalid.detected.isEmpty(), "A wrong CRC hides the revision and Default");
    }

    private static void savedDl2Difficulty(Path temporary) throws IOException {
        Path state = temporary.resolve("dl2-settings");
        check(GameDifficulty.readDl2Level(state.toFile()) == 0, "Fresh EEPROM factory level changed");
        Path file = state.resolve("ram/lair2_319.gz");
        Files.createDirectories(file.getParent());
        byte[] data = new byte[128];
        data[0] = 0x41; data[1] = 0x12;
        for (int level = 0; level <= 4; level++) {
            data[28] = (byte)level;
            try (java.util.zip.GZIPOutputStream out = new java.util.zip.GZIPOutputStream(Files.newOutputStream(file))) { out.write(data); }
            check(GameDifficulty.readDl2Level(state.toFile()) == level, "UI read wrong saved EEPROM level");
        }
        data[0] = 0;
        try (java.util.zip.GZIPOutputStream out = new java.util.zip.GZIPOutputStream(Files.newOutputStream(file))) { out.write(data); }
        check(GameDifficulty.readDl2Level(state.toFile()) == 0, "Invalid EEPROM should use ROM factory level");
    }

}
