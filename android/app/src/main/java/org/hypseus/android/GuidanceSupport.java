/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.util.Arrays;
import java.util.List;

/** Capabilities of the bundled ROM guidance; Singe owns its own Lua options. */
final class GuidanceSupport {
    final String game;
    final boolean visual;
    final boolean cue;
    final boolean watch;
    final boolean scriptControlled;

    private GuidanceSupport(String game, boolean visual, boolean cue, boolean watch) {
        this.game = game;
        this.watch = watch;
        this.visual = visual;
        this.cue = cue;
        this.scriptControlled = game.equals("singe");
    }

    static GuidanceSupport forArguments(String[] arguments) {
        return arguments == null || arguments.length == 0
                ? forGame("", java.util.Collections.emptyList())
                : forGame(arguments[0], Arrays.asList(arguments).subList(1, arguments.length));
    }

    static GuidanceSupport forGame(String game, List<String> options) {
        if (game.equals("singe")) return new GuidanceSupport(game, false, false, false);
        String effective = RomCatalog.effectiveGame(game, options);
        if (RomCatalog.isDl2(effective)) {
            boolean watch = effective.equals("lair2") || effective.equals("lair2_319_euro");
            return new GuidanceSupport(effective, true, false, watch);
        }
        boolean visual = MovePolicyCatalog.hasCalculated(effective);
        return new GuidanceSupport(effective, visual, visual, visual);
    }
}
