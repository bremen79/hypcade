/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

/** ROM menu labels and revision selection, independent of Android views. */
final class RomCatalog {
    private RomCatalog() {}

    private static final String[] ACE = {"", "", "ace_a2", "ace_a"};
    private static final String[] LAIR = {"", "", "lair_f", "lair_e"};
    private static final String[] LAIR_ALT = {"", "", "lair_b", "lair_c", "lair_d", "lair_n1", "lair_x"};
    private static final String[] LAIR_EURO = {"", "", "lair_ita", "lair_d2"};
    private static final String[] DL2 = {"lair2_315", "lair2_211", "lair2_300", "lair2_314", "",
            "lair2_318", "lair2", "lair2_316_euro", "lair2_319_euro", "lair2_319_span"};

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

    static String label(String game) {
        String name;
        switch (game) {
            case "lair": name = "Dragon’s Lair F2"; break;
            case "lair_f": name = "Dragon’s Lair F"; break;
            case "lair_e": name = "Dragon’s Lair E"; break;
            case "lair_d": name = "Dragon’s Lair D"; break;
            case "lair_c": name = "Dragon’s Lair C"; break;
            case "lair_b": name = "Dragon’s Lair B"; break;
            case "lair_a": name = "Dragon’s Lair A"; break;
            case "lair_n1": name = "Dragon’s Lair serial no. 1"; break;
            case "lair_x": name = "Dragon’s Lair early revision"; break;
            case "laireuro": name = "Dragon’s Lair European"; break;
            case "lair_ita": name = "Dragon’s Lair Italian"; break;
            case "lair_d2": name = "Dragon’s Lair European D2"; break;
            case "dle11": name = "Dragon’s Lair Enhanced 1.1"; break;
            case "dle20": name = "Dragon’s Lair Enhanced 2.0"; break;
            case "dle21": name = "Dragon’s Lair Enhanced 2.1"; break;
            case "ace": name = "Space Ace A3"; break;
            case "ace_a2": name = "Space Ace A2"; break;
            case "ace_a": name = "Space Ace A"; break;
            case "aceeuro": name = "Space Ace European"; break;
            case "ace91": name = "Space Ace ’91 US"; break;
            case "ace91_euro": name = "Space Ace ’91 European"; break;
            case "sae": name = "Space Ace Enhanced"; break;
            case "singe": name = "Singe"; break;
            case "lair2": name = "Dragon’s Lair II US 3.19"; break;
            case "lair2_211": name = "Dragon’s Lair II US 2.11"; break;
            case "lair2_300": name = "Dragon’s Lair II US 3.00"; break;
            case "lair2_314": name = "Dragon’s Lair II US 3.14"; break;
            case "lair2_315": name = "Dragon’s Lair II US 3.15"; break;
            case "lair2_316_euro": name = "Dragon’s Lair II European 3.16"; break;
            case "lair2_318": name = "Dragon’s Lair II US 3.18"; break;
            case "lair2_319_euro": name = "Dragon’s Lair II European 3.19"; break;
            case "lair2_319_span": name = "Dragon’s Lair II Spanish 3.19"; break;
            case "astron": name = "Astron Belt"; break;
            case "astronp": name = "Astron Belt"; break;
            case "badlands": name = "Badlands"; break;
            case "badlandp": name = "Badlands"; break;
            case "bega": name = "Bega’s Battle"; break;
            case "begar1": name = "Bega’s Battle (revision 1)"; break;
            case "blazer": name = "Star Blazer"; break;
            case "cliff": name = "Cliff Hanger"; break;
            case "cliffalt": name = "Cliff Hanger (alternate)"; break;
            case "cliffalt2": name = "Cliff Hanger (alternate 2)"; break;
            case "cobra": name = "Cobra Command"; break;
            case "cobraab": name = "Cobra Command"; break;
            case "cobraconv": name = "Cobra Command"; break;
            case "cobram3": name = "Cobra Command"; break;
            case "esh": name = "Esh’s Aurunmilla"; break;
            case "eshalt": name = "Esh’s Aurunmilla (alternate)"; break;
            case "eshalt2": name = "Esh’s Aurunmilla (alternate 2)"; break;
            case "galaxy": name = "Galaxy Ranger"; break;
            case "galaxyp": name = "Galaxy Ranger"; break;
            case "gpworld": name = "GP World"; break;
            case "gtg": name = "Goal to Go"; break;
            case "interstellar": name = "Inter Stellar"; break;
            case "mach3": name = "MACH 3"; break;
            case "roadblaster": name = "Road Blaster"; break;
            case "sdq": name = "Super Don Quix-ote"; break;
            case "sdqshort": name = "Super Don Quix-ote"; break;
            case "tq": name = "Thayer’s Quest"; break;
            case "uvt": name = "Us vs. Them"; break;
            default: return game;
        }
        return name + " (" + game + ")";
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
