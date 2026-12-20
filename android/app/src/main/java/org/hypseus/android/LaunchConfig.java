/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** The launcher model and argument validation; deliberately independent of Android UI classes. */
public final class LaunchConfig {
    /** Framefiles describe media, not ROM identity; only infer unambiguous names. */
    static String inferGame(String path) {
        if (path == null || path.isEmpty()) return "";
        File file = new File(path.toLowerCase(Locale.ROOT));
        String name = file.getName().replaceFirst("[.][^.]+$", "");
        String match = RomCatalog.isSelectable(name) ? name : "";
        for (File parent = file.getParentFile(); parent != null; parent = parent.getParentFile()) {
            String folder = parent.getName();
            String candidate = folder.endsWith(".daphne") ? folder.substring(0, folder.length()-7)
                    : folder.equals("singe") ? "singe" : "";
            if (RomCatalog.isSelectable(candidate)) {
                if (!match.isEmpty() && !match.equals(candidate)) return "";
                match = candidate;
            }
        }
        return match;
    }

    public final String id;
    public final String name;
    public final String game;
    public final String defaultGame;
    public final String defaultVersion;
    public final String framefile;
    public final String script;
    public final String extraArguments;
    private final String effective;
    public final int moveMode;
    public final boolean timingCue;
    static final int SCORE_OFF = 0, SCORE_LEFT = 1, SCORE_RIGHT = 2, SCORE_CENTER = 3;
    static final String[] SCORE_LAYOUTS = {"Off", "Left", "Right", "Center"};
    static final String[] SKILL_LAYOUTS = {"Off", "Left", "Right"};
    public final int skillLayout;
    public final int scoreLayout;
    public final int difficulty;
    public final int lives;
    public final int skill;

    public LaunchConfig(String id, String name, String game, String framefile, String script,
                        String extraArguments) {
        this(id, name, game, framefile, script, extraArguments, MoveMode.OFF, false);
    }

    public LaunchConfig(String id, String name, String game, String framefile, String script,
                        String extraArguments,
                        int moveMode, boolean timingCue) {
        this(id, name, game, framefile, script, extraArguments, moveMode, timingCue, defaultScoreLayout(game));
    }

    public LaunchConfig(String id, String name, String game, String framefile, String script,
                        String extraArguments, int moveMode, boolean timingCue, int scoreLayout) {
        this(id, name, game, framefile, script, extraArguments, moveMode, timingCue, scoreLayout,
                GameDifficulty.importedSelection(clean(game).toLowerCase(Locale.ROOT), GameCommands.split(clean(extraArguments))));
    }

    public LaunchConfig(String id, String name, String game, String framefile, String script,
                        String extraArguments, int moveMode, boolean timingCue, int scoreLayout, int difficulty) {
        this(id, name, game, framefile, script, extraArguments, moveMode, timingCue, scoreLayout, difficulty, 0);
    }

    public LaunchConfig(String id, String name, String game, String framefile, String script,
                        String extraArguments, int moveMode, boolean timingCue, int scoreLayout, int difficulty, int skill) {
        this(id, name, game, framefile, script, extraArguments, moveMode, timingCue,
                scoreLayout, difficulty, skill, game, GameCommands.version(GameCommands.split(clean(extraArguments))));
    }

    public LaunchConfig(String id, String name, String game, String framefile, String script,
                        String extraArguments, int moveMode, boolean timingCue, int scoreLayout,
                        int difficulty, int skill, String defaultGame, String defaultVersion) {
        this(id, name, game, framefile, script, extraArguments, moveMode, timingCue,
                scoreLayout, difficulty, skill, defaultGame, defaultVersion, 0);
    }

    public LaunchConfig(String id, String name, String game, String framefile, String script,
                        String extraArguments, int moveMode, boolean timingCue, int scoreLayout,
                        int difficulty, int skill, String defaultGame, String defaultVersion, int skillLayout) {
        this(id, name, game, framefile, script, extraArguments, moveMode, timingCue, scoreLayout,
                difficulty, skill, defaultGame, defaultVersion, skillLayout, 3);
    }

    LaunchConfig(String id, String name, String game, String framefile, String script,
                 String extraArguments, int moveMode, boolean timingCue, int scoreLayout,
                 int difficulty, int skill, String defaultGame, String defaultVersion, int skillLayout, int lives) {
        this.lives = lives == 0 || lives == 5 ? lives : 3;
        this.skillLayout = skillLayout >= 0 && skillLayout < SKILL_LAYOUTS.length ? skillLayout : 0;
        this.defaultGame = clean(defaultGame).toLowerCase(Locale.ROOT);
        this.defaultVersion = clean(defaultVersion);
        this.id = clean(id);
        this.name = clean(name);
        this.game = clean(game).toLowerCase(Locale.ROOT);
        this.scoreLayout = scoreLayout >= SCORE_OFF && scoreLayout < scoreLayouts(this.game).length
                ? scoreLayout : defaultScoreLayout(this.game);
        String extra = clean(extraArguments);
        String revision = "";
        try {
            List<String> options = GameCommands.split(extra);
            if (options.removeIf(GameCommands::fixedOption)) extra = GameCommands.join(options);
            revision = RomCatalog.effectiveGame(this.game, options);
        } catch (IllegalArgumentException invalid) {
            // Launch validation reports the invalid argument string.
        }
        this.extraArguments = extra;
        this.effective = revision;
        this.moveMode = MoveMode.selected(effective, moveMode);
        this.difficulty = GameDifficulty.selected(effective, difficulty);
        this.skill = GameDifficulty.selectedSkill(skill);
        this.timingCue = timingCue;
        this.framefile = clean(framefile);
        this.script = clean(script);
    }

    String effectiveGame() { return effective; }

    private static String clean(String text) {
        return text == null ? "" : text.trim();
    }

    public LaunchConfig withId(String newId) {
        return new LaunchConfig(newId, name, game, framefile, script,
                extraArguments, moveMode, timingCue, scoreLayout, difficulty, skill, defaultGame, defaultVersion, skillLayout, lives);
    }

    LaunchConfig withDefault(String detected, String version) {
        return new LaunchConfig(id, name, game, framefile, script, extraArguments,
                moveMode, timingCue, scoreLayout, difficulty, skill, detected, version, skillLayout, lives);
    }

    LaunchConfig discoverDefault(File root) throws IOException {
        if (!defaultGame.isEmpty()) return this;
        String detected = inferGame(framefile);
        if (detected.isEmpty()) return this;
        String imported = GameCommands.read(root, resolveFile(root, framefile, "framefile"));
        return withDefault(detected, GameCommands.version(GameCommands.split(imported)));
    }

    static String[] scoreLayouts(String game) { return SCORE_LAYOUTS; }

    static int defaultScoreLayout(String game) { return SCORE_OFF; }

    public void validateSettings() {
        validatedOptions();
    }

    private List<String> validatedOptions() {
        if (!game.matches("[a-z][a-z0-9_]{0,62}")) {
            throw new IllegalArgumentException("Enter a game ID such as lair, ace or singe.");
        }
        if (name.length() > 100) {
            throw new IllegalArgumentException("Keep the profile name under 101 characters.");
        }
        List<String> options = GameCommands.split(extraArguments);
        GameCommands.validate(options);
        return options;
    }

    /** Returns argv after the executable name; SDL supplies argv[0]. */
    public String[] arguments(File home) throws IOException {
        return arguments(home, home);
    }

    public String[] arguments(File home, File stateHome) throws IOException {
        List<String> options = validatedOptions();
        File root = home.getCanonicalFile();
        if (!root.isDirectory()) {
            throw new IOException("Game storage is unavailable. Choose the game folder first.");
        }
        File frames = resolveFile(root, framefile, "framefile");
        validateFramefile(root, frames);

        List<String> args = new ArrayList<>();
        args.add(game);
        args.add("vldp");
        args.add("-homedir");
        args.add(stateHome.getCanonicalPath());
        args.add("-romdir");
        args.add(new File(root, "roms").getPath());
        args.add("-ramdir");
        args.add(new File(stateHome, "ram").getCanonicalPath());
        args.add("-datadir");
        args.add(root.getPath());
        args.addAll(GameCommands.STARTUP);
        args.add("-framefile");
        args.add(frames.getPath());
        if (game.equals("singe")) {
            File lua = resolveFile(root, script, "Singe script or ZIP package");
            args.add(script.toLowerCase(Locale.ROOT).endsWith(".zip") ? "-zlua" : "-script");
            args.add(lua.getPath());
        }
        if (scoreLayout == SCORE_OFF && RomCatalog.usesDefaultScoreboard(effective))
            args.add("-noscoreboard");
        if (scoreLayout != SCORE_OFF && RomCatalog.supportsScore(effective)) {
            args.add("-scorebezel");
            if (RomCatalog.supportsScorePlacement(effective)) {
                args.add("-scorebezel_layout");
                args.add(SCORE_LAYOUTS[scoreLayout].toLowerCase(Locale.ROOT));
            }
        }
        if (skillLayout != 0 && RomCatalog.supportsSkillDisplay(effective)) {
            args.add("-dedannunbezel");
            args.add("-skillbezel_layout");
            args.add(SKILL_LAYOUTS[skillLayout].toLowerCase(Locale.ROOT));
        }
        List<String> inherited = GameCommands.inherited(effective, options);
        args.addAll(GameDifficulty.arguments(effective, difficulty, skill, inherited));
        if (RomCatalog.supportsLives(effective)) {
            args.add("-lives");
            args.add(Integer.toString(lives));
        }
        for (String argument : args) GameCommands.checkArgument(argument);
        return args.toArray(new String[0]);
    }

    public static File resolveFile(File home, String relativePath, String label) throws IOException {
        if (relativePath == null || relativePath.trim().isEmpty()) {
            throw new IllegalArgumentException("Choose a " + label + ".");
        }
        if (relativePath.indexOf('\0') >= 0 || relativePath.startsWith("content:")) {
            throw new IllegalArgumentException("Choose a filesystem folder first, then choose its " + label + ".");
        }
        if (new File(relativePath).isAbsolute() || relativePath.matches("^[A-Za-z]:.*")) {
            throw new IllegalArgumentException("Use a path inside the selected game folder, "
                    + "for example vldp/lair/lair.txt.");
        }
        File root = home.getCanonicalFile();
        File result = new File(root, relativePath).getCanonicalFile();
        requireInside(root, result);
        if (!result.isFile() || !result.canRead()) {
            throw new IOException("Cannot read " + label + ": " + relativePath
                    + ". Import its folder or use Browse to select the file.");
        }
        return result;
    }

    public static void requireInside(File root, File file) throws IOException {
        relativePath(root, file);
    }

    /** Canonical, contained relative path without the API-26 java.nio.file API. */
    public static String relativePath(File root, File file) throws IOException {
        String base = root.getCanonicalPath();
        String path = file.getCanonicalPath();
        if (path.equals(base)) return "";
        String prefix = base.endsWith(File.separator) ? base : base + File.separator;
        if (!path.startsWith(prefix)) {
            throw new IOException("The selected path leaves the game's selected folder.");
        }
        return path.substring(prefix.length());
    }

    /** Reject the common desktop-path mistakes before entering native code. */
    private static void validateFramefile(File home, File framefile) throws IOException {
        if (framefile.length() > 4 * 1024 * 1024) {
            throw new IOException("This framefile is unusually large. Choose the small text "
                    + "file that maps frame numbers to MPEG files, not the video itself.");
        }
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(
                new FileInputStream(framefile), StandardCharsets.UTF_8))) {
            String directory = reader.readLine();
            if (directory == null || directory.trim().isEmpty()) {
                throw new IOException("The framefile's first line must name the video folder. "
                        + "Use ./ when the video is beside the framefile.");
            }
            if (directory.charAt(0) == '\ufeff') {
                throw new IOException("Save the framefile as UTF-8 without a byte-order mark (BOM).");
            }
            directory = directory.replace('\\', '/');
            if (directory.matches("^[A-Za-z]:.*")) {
                throw new IOException("The framefile contains a Windows video path. Change its "
                        + "first line to a relative folder, such as ./, and select it again.");
            }
            File media = new File(directory);
            if (!media.isAbsolute()) media = new File(framefile.getParentFile(), directory);
            media = media.getCanonicalFile();
            requireInside(home, media);
            if (!media.isDirectory()) {
                throw new IOException("The video folder named by the framefile is missing: "
                        + directory + ". Import the complete game folder with its videos.");
            }

            String line;
            int lineNumber = 1;
            final int maxEntries = 500; // MAX_MPEG_FILES in ldp-vldp.h
            int entries = 0, previous = Integer.MIN_VALUE;
            while ((line = reader.readLine()) != null) {
                lineNumber++;
                if (line.trim().isEmpty()) continue;
                String[] words = line.trim().split("\\s+", 3);
                if (words.length < 2 || !words[0].matches("[+-]?\\d+")) {
                    throw new IOException("Framefile line " + lineNumber
                            + " must contain a frame number followed by an MPEG filename.");
                }
                try {
                    int frame = Integer.parseInt(words[0]);
                    if (frame < previous) throw new IOException("Frame numbers go backwards on line " + lineNumber + ".");
                    previous = frame;
                    if (++entries > maxEntries) throw new IOException("Framefiles support at most " + maxEntries + " entries.");
                } catch (NumberFormatException error) {
                    throw new IOException("Frame number is out of range on line " + lineNumber + ".");
                }
                File video = new File(media, words[1]).getCanonicalFile();
                requireInside(home, video);
                if (!video.isFile()) {
                    throw new IOException("Video missing on framefile line " + lineNumber + ": "
                            + words[1] + ". Names are case-sensitive; place the matching MPEG file in that folder.");
                }
            }
            if (entries == 0) throw new IOException("The framefile has no frame-to-video entries.");
        }
    }
}
