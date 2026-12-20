/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Locale;

/** Imports argument lists once; native Hypseus remains the option parser. */
final class GameCommands {
    static void removeWithValue(List<String> options, String key) {
        for (int i = options.size() - 1; i >= 0; i--) {
            if (!key.equalsIgnoreCase(options.get(i))) continue;
            if (i + 1 == options.size() || options.get(i + 1).startsWith("-"))
                throw new IllegalArgumentException("Missing value for " + key);
            options.subList(i, i + 2).clear();
        }
    }

    static String read(File root, File framefile) throws IOException {
        String name = framefile.getName();
        int dot = name.lastIndexOf('.');
        File file = new File(framefile.getParentFile(),
                (dot < 0 ? name : name.substring(0, dot)) + ".commands");
        if (!file.exists()) return "";
        LaunchConfig.requireInside(root.getCanonicalFile(), file.getCanonicalFile());
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try (FileInputStream input = new FileInputStream(file)) {
            byte[] buffer = new byte[1024];
            int n;
            while ((n = input.read(buffer)) != -1) {
                if (bytes.size() + n > 8192) throw new IOException("Command file exceeds 8192 bytes");
                bytes.write(buffer, 0, n);
            }
        }
        String text = new String(bytes.toByteArray(), StandardCharsets.UTF_8);
        if (text.startsWith("\ufeff")) text = text.substring(1);
        // Strip comments only outside quotes; keep quoted # and escaped quotes intact.
        StringBuilder clean = new StringBuilder();
        char quote = 0;
        boolean escape = false, comment = false;
        for (char c : text.replace("\\\r\n", "").replace("\\\n", "").toCharArray()) {
            if (comment) { if (c != '\n' && c != '\r') continue; comment = false; }
            if (!escape && quote == 0 && c == '#') { comment = true; continue; }
            clean.append(c);
            if (escape) { escape = false; continue; }
            if (c == '\\' && quote != '\'') { escape = true; continue; }
            if (c == quote) quote = 0;
            else if (quote == 0 && (c == '\'' || c == '"')) quote = c;
        }
        List<String> input = LaunchConfig.splitArguments(clean.toString());
        List<String> kept = new ArrayList<>();
        // Paths, screen geometry and controller configuration belong to Android.
        List<String> oneValue = Arrays.asList("-homedir", "-datadir", "-romdir", "-ramdir",
                "-framefile", "-script", "-zlua", "-scorebezel_layout", "-skillbezel_layout", "-keymapfile", "-config", "-x", "-y",
                "-rotate", "-useoverlaysb", "-scanline_shunt", "-scanline_alpha");
        List<String> flags = Arrays.asList("-scorebezel", "-annunbezel", "-dedannunbezel", "-annunlamps", "-fullscreen",
                "-gamepad", "-nomanymouse", "-nojoystick", "-tiphat", "-openhat");
        for (int i = 0; i < input.size(); i++) {
            String value = input.get(i), option = value.toLowerCase(Locale.ROOT);
            if (option.equals("-gamepad_reorder"))
                throw new IOException("-gamepad_reorder is unavailable; use Configure controller");
            if (oneValue.contains(option)) {
                if (++i >= input.size() || input.get(i).startsWith("-") &&
                        !input.get(i).matches("-\\d+(\\.\\d+)?"))
                    throw new IOException("Missing value for " + option);
            } else if (!flags.contains(option)) kept.add(value);
        }
        RomCatalog.validateVersion(kept);
        return new VideoOptions(kept).arguments(kept);
    }
}
