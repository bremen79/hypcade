/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.util.Arrays;
import java.util.List;

/** Capabilities of the bundled ROM guidance; Singe owns its own Lua options. */
final class GuidanceSupport {
    final boolean visual;
    final boolean cue;
    final boolean watch;
    final boolean scriptControlled;

    private GuidanceSupport(boolean visual, boolean cue, boolean scriptControlled) {
        this(visual, cue, scriptControlled, visual);
    }

    private GuidanceSupport(boolean visual, boolean cue, boolean scriptControlled, boolean watch) {
        this.watch = watch;
        this.visual = visual;
        this.cue = cue;
        this.scriptControlled = scriptControlled;
    }

    static GuidanceSupport forArguments(String[] arguments) {
        return arguments == null || arguments.length == 0
                ? forGame("", java.util.Collections.emptyList())
                : forGame(arguments[0], Arrays.asList(arguments).subList(1, arguments.length));
    }

    static GuidanceSupport forGame(String game, List<String> options) {
        if ("singe".equals(game)) return new GuidanceSupport(false, false, true);
        String dl2Version;
        switch (game) {
            case "lair2": dl2Version="6"; break;
            case "lair2_211": dl2Version="1"; break;
            case "lair2_300": dl2Version="2"; break;
            case "lair2_314": dl2Version="3"; break;
            case "lair2_315": dl2Version="0"; break;
            case "lair2_316_euro": dl2Version="7"; break;
            case "lair2_318": dl2Version="5"; break;
            case "lair2_319_euro": dl2Version="8"; break;
            case "lair2_319_span": dl2Version="9"; break;
            default: dl2Version=null;
        }
        if (dl2Version != null) {
            String version = dl2Version;
            boolean seenVersion = false;
            for (int i = 0; i < options.size(); i++) {
                if ("-version".equalsIgnoreCase(options.get(i))) {
                    if (seenVersion || ++i == options.size()) return new GuidanceSupport(false, false, false);
                    seenVersion = true;
                    version = options.get(i);
                }
            }
            boolean visual = Arrays.asList("0","1","2","3","5","6","7","8","9").contains(version);
            // Display and automatic-play availability have independent revision gates.
            return new GuidanceSupport(visual, false, false, visual && ("6".equals(version) || "8".equals(version)));
        }
        boolean visual = MovePolicyCatalog.hasCalculated(game);
        String supportedVersion = "lair2".equals(game) || "lair_x".equals(game) ? "6"
                : "lair_n1".equals(game) ? "5" : "lair_d2".equals(game) ? "3"
                : "lair_ita".equals(game) ? "2" : "ace91".equals(game) ? "0" : "1";
        // Reject unsupported or ambiguous revision selections, including repeated flags.
        for (int i = 0; i < options.size(); i++) {
            if ("-version".equalsIgnoreCase(options.get(i))) {
                if (++i == options.size() || !supportedVersion.equals(options.get(i))) visual = false;
            }
        }
        return new GuidanceSupport(visual, visual, false);
    }
}
