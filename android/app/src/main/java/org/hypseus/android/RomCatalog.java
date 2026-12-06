/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** Launcher ROM names, capabilities and revision selection. */
final class RomCatalog {
    private RomCatalog() {}

    private static final String[] ACE = {"", "", "ace_a2", "ace_a"};
    private static final String[] LAIR = {"", "", "lair_f", "lair_e"};
    private static final String[] LAIR_ALT = {"", "", "lair_b", "lair_c", "lair_d", "lair_n1", "lair_x"};
    private static final String[] LAIR_EURO = {"", "", "lair_ita", "lair_d2"};
    private static final String[] DL2 = {"lair2_315", "lair2_211", "lair2_300", "lair2_314", "",
            "lair2_318", "lair2", "lair2_316_euro", "lair2_319_euro", "lair2_319_span"};

    private static final int SCOREBOARD = 1;
    private static final int SCORE_PLACEMENT = 1 << 1;
    private static final int DEFAULT_SCOREBOARD = 1 << 2;
    private static final int FAST_BOOT = 1 << 3;
    private static final int SKILL_SELECTION = 1 << 4;
    private static final int SKILL_DISPLAY = 1 << 5;
    private static final int DL2_WATCH = 1 << 6;
    private static final int UNLISTED = 1 << 7;

    private static final int PLACED_SCOREBOARD = SCOREBOARD | SCORE_PLACEMENT;
    private static final int CLASSIC_SCOREBOARD = PLACED_SCOREBOARD | DEFAULT_SCOREBOARD;
    private static final int CLASSIC_ACE = CLASSIC_SCOREBOARD | FAST_BOOT | SKILL_SELECTION | SKILL_DISPLAY;

    private static final class Rom {
        final String name;
        final int capabilities;

        Rom(String name, int capabilities) {
            this.name = name;
            this.capabilities = capabilities;
        }
    }

    // The ROM selector follows this order. Keep game titles alphabetical and their revisions together.
    private static final Map<String, Rom> ROMS = new LinkedHashMap<>();
    static {
        add("astron", "Astron Belt");
        add("astronp", "Astron Belt");
        add("badlands", "Badlands");
        add("badlandp", "Badlands");
        add("bega", "Bega’s Battle");
        add("begar1", "Bega’s Battle (revision 1)");
        add("cliff", "Cliff Hanger", FAST_BOOT);
        add("cliffalt", "Cliff Hanger (alternate)", FAST_BOOT);
        add("cliffalt2", "Cliff Hanger (alternate 2)", FAST_BOOT);
        add("cobra", "Cobra Command");
        add("cobraab", "Cobra Command");
        add("cobraconv", "Cobra Command");
        add("cobram3", "Cobra Command");

        add("lair", "Dragon’s Lair F2", CLASSIC_SCOREBOARD | FAST_BOOT);
        add("lair_f", "Dragon’s Lair F", CLASSIC_SCOREBOARD | FAST_BOOT);
        add("lair_e", "Dragon’s Lair E", CLASSIC_SCOREBOARD | FAST_BOOT);
        add("lair_d", "Dragon’s Lair D", CLASSIC_SCOREBOARD | FAST_BOOT);
        add("lair_c", "Dragon’s Lair C", CLASSIC_SCOREBOARD | FAST_BOOT);
        add("lair_b", "Dragon’s Lair B", CLASSIC_SCOREBOARD | FAST_BOOT);
        add("lair_a", "Dragon’s Lair A", CLASSIC_SCOREBOARD | FAST_BOOT);
        add("lair_n1", "Dragon’s Lair serial no. 1", CLASSIC_SCOREBOARD);
        add("lair_x", "Dragon’s Lair early revision", CLASSIC_SCOREBOARD);
        add("laireuro", "Dragon’s Lair European", PLACED_SCOREBOARD);
        add("lair_d2", "Dragon’s Lair European D2", PLACED_SCOREBOARD);
        add("lair_ita", "Dragon’s Lair Italian", PLACED_SCOREBOARD);
        add("dle21", "Dragon’s Lair Enhanced 2.1", CLASSIC_SCOREBOARD | FAST_BOOT);
        add("dle20", "Dragon’s Lair Enhanced 2.0", CLASSIC_SCOREBOARD | FAST_BOOT | UNLISTED);
        add("dle11", "Dragon’s Lair Enhanced 1.1", CLASSIC_SCOREBOARD | FAST_BOOT);

        add("lair2", "Dragon’s Lair II US 3.19", PLACED_SCOREBOARD | DL2_WATCH);
        add("lair2_318", "Dragon’s Lair II US 3.18", PLACED_SCOREBOARD);
        add("lair2_315", "Dragon’s Lair II US 3.15", PLACED_SCOREBOARD);
        add("lair2_314", "Dragon’s Lair II US 3.14", PLACED_SCOREBOARD);
        add("lair2_300", "Dragon’s Lair II US 3.00", PLACED_SCOREBOARD);
        add("lair2_211", "Dragon’s Lair II US 2.11", PLACED_SCOREBOARD);
        add("lair2_319_euro", "Dragon’s Lair II European 3.19", PLACED_SCOREBOARD | DL2_WATCH);
        add("lair2_316_euro", "Dragon’s Lair II European 3.16", PLACED_SCOREBOARD);
        add("lair2_319_span", "Dragon’s Lair II Spanish 3.19", PLACED_SCOREBOARD);

        add("esh", "Esh’s Aurunmilla");
        add("eshalt", "Esh’s Aurunmilla (alternate)");
        add("eshalt2", "Esh’s Aurunmilla (alternate 2)");
        add("galaxy", "Galaxy Ranger");
        add("galaxyp", "Galaxy Ranger");
        add("gtg", "Goal to Go", FAST_BOOT);
        add("gpworld", "GP World");
        add("interstellar", "Inter Stellar");
        add("mach3", "MACH 3");
        add("roadblaster", "Road Blaster");
        add("singe", "Singe");

        add("ace", "Space Ace A3", CLASSIC_ACE);
        add("ace_a2", "Space Ace A2", CLASSIC_ACE);
        add("ace_a", "Space Ace A", CLASSIC_ACE);
        add("aceeuro", "Space Ace European", PLACED_SCOREBOARD | SKILL_DISPLAY);
        add("sae", "Space Ace Enhanced", CLASSIC_ACE);
        add("ace91", "Space Ace ’91 US", PLACED_SCOREBOARD);
        add("ace91_euro", "Space Ace ’91 European", PLACED_SCOREBOARD);

        add("blazer", "Star Blazer");
        add("sdq", "Super Don Quix-ote");
        add("sdqshort", "Super Don Quix-ote");
        add("tq", "Thayer’s Quest", SCOREBOARD);
        add("uvt", "Us vs. Them");
    }

    private static void add(String id, String name) { add(id, name, 0); }

    private static void add(String id, String name, int capabilities) {
        ROMS.put(id, new Rom(name, capabilities));
    }

    private static boolean has(String game, int capability) {
        Rom rom = ROMS.get(game);
        return rom != null && (rom.capabilities & capability) != 0;
    }

    static boolean isSelectable(String game) {
        Rom rom = ROMS.get(game);
        return rom != null && (rom.capabilities & UNLISTED) == 0;
    }

    static String[] selectableGames() {
        List<String> games = new ArrayList<>();
        for (String game : ROMS.keySet()) if (isSelectable(game)) games.add(game);
        return games.toArray(new String[0]);
    }

    static int checkedMenuIndex(String[] games, String game, List<String> options,
                                String defaultGame, String defaultVersion) {
        String effective = effectiveGame(game, options);
        if (effective.isEmpty()) return -1;
        boolean hasDefault = !defaultGame.isEmpty();
        if (hasDefault && game.equals(defaultGame) && version(options).equals(defaultVersion)) return 0;
        int index = Arrays.asList(games).indexOf(effective);
        return index >= 0 && hasDefault ? index + 1 : index;
    }

    static boolean supportsScore(String game) { return has(game, SCOREBOARD); }
    static boolean supportsScorePlacement(String game) { return has(game, SCORE_PLACEMENT); }
    static boolean usesDefaultScoreboard(String game) { return has(game, DEFAULT_SCOREBOARD); }
    static boolean supportsFastBoot(String game) { return has(game, FAST_BOOT); }
    static boolean supportsSkillSelection(String game) { return has(game, SKILL_SELECTION); }
    static boolean supportsSkillDisplay(String game) { return has(game, SKILL_DISPLAY); }
    static boolean supportsDl2Watch(String game) { return has(game, DL2_WATCH); }

    static boolean isDl2(String game) {
        return !game.isEmpty() && Arrays.asList(DL2).contains(game);
    }

    /** Resolve the driver's effective ROM for launcher features. Empty means unrecognized. */
    static String effectiveGame(String game, List<String> options) {
        String revision = null;
        for (int i = 0; i < options.size(); i++) {
            if (!options.get(i).equalsIgnoreCase("-version")) continue;
            if (revision != null || ++i == options.size() || options.get(i).isEmpty()) return "";
            revision = options.get(i);
        }
        return effectiveGame(game, revision == null ? "" : revision);
    }

    private static String effectiveGame(String game, String revision) {
        if (game.equals("lairalt")) game = "lair_a";
        if (game.equals("dle2")) game = "dle21";
        if (revision.isEmpty()) return game;
        if (!revision.matches("[+]?[0-9]+")) return "";
        final int version;
        try {
            version = Integer.parseInt(revision);
        } catch (NumberFormatException invalid) {
            return "";
        }
        if (isDl2(game)) return revisionAt(DL2, version);
        switch (game) {
            // These native setters keep the ROM already selected by the alias
            // when the base revision is requested.
            case "ace": case "ace_a": case "ace_a2":
                return version == 1 ? game : revisionAt(ACE, version);
            case "lair": case "lair_f": case "lair_e":
                if (version == 1) return game;
                String selected = revisionAt(LAIR, version);
                // The F/E aliases have already switched away from F2. Their
                // native setter ignores further revision changes.
                return selected.isEmpty() || game.equals("lair") ? selected : game;
            case "lair_a": case "lair_b": case "lair_c": case "lair_d": case "lair_n1": case "lair_x":
                return version == 1 ? game : revisionAt(LAIR_ALT, version);
            case "laireuro": case "lair_ita": case "lair_d2":
                return version == 1 ? game : revisionAt(LAIR_EURO, version);
            case "ace91": case "ace91_euro":
                return version == 0 ? game : version == 1 ? "ace91_euro" : "";
            case "dle20": case "dle21":
                return version == 0 ? "dle20" : version == 1 ? game : "";
            case "sae": case "aceeuro": case "dle11":
                return version == 1 ? game : "";
            default:
                return game;
        }
    }

    private static String revisionAt(String[] revisions, int version) {
        return version < revisions.length ? revisions[version] : "";
    }

    static String name(String game) {
        Rom rom = ROMS.get(game);
        return rom == null ? game : rom.name;
    }

    static String label(String game) {
        Rom rom = ROMS.get(game);
        return rom == null ? game : rom.name + " (" + game + ")";
    }

    static String version(List<String> options) {
        String result = "";
        for (int i = 0; i < options.size(); i++)
            if (options.get(i).equalsIgnoreCase("-version") && i + 1 < options.size()) result = options.get(++i);
        return result;
    }

    /** Explicit selections supersede any imported -version; Default can restore it. */
    static String arguments(List<String> options, String version) {
        List<String> result = new ArrayList<>();
        for (int i = 0; i < options.size(); i++) {
            if (options.get(i).equalsIgnoreCase("-version")) {
                if (i + 1 < options.size()) i++;
            } else result.add(options.get(i));
        }
        if (!version.isEmpty()) { result.add("-version"); result.add(version); }
        StringBuilder text = new StringBuilder();
        for (String word : result) {
            if (text.length() > 0) text.append(' ');
            text.append('"').append(word.replace("\\", "\\\\").replace("\"", "\\\"")).append('"');
        }
        return text.toString();
    }

    static String label(String game, String version) {
        if (version.isEmpty()) return label(game);
        String effective = effectiveGame(game, version);
        return effective.isEmpty() ? label(game) + " · version " + version : label(effective);
    }
}
