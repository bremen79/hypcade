/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.util.ArrayList;
import java.util.List;

/** Launcher-owned options; preserve unrelated inherited arguments and their quoting. */
final class VideoOptions {
    boolean scanlines, showFps;

    VideoOptions(List<String> options) {
        for (String option : options) {
            if (option.equalsIgnoreCase("-showfps")) showFps = true;
            if (option.equalsIgnoreCase("-scanlines")) scanlines = true;
        }
    }

    String arguments(List<String> inherited) {
        List<String> options = new ArrayList<>(inherited);
        options.removeIf(option -> GameCommands.fixedOption(option)
                || option.equalsIgnoreCase("-showfps") || option.equalsIgnoreCase("-scanlines"));
        if (showFps) options.add("-showfps");
        if (scanlines) options.add("-scanlines");
        return GameCommands.join(options);
    }
}
