/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;

/** Imports, validates and edits launcher arguments. Native Hypseus parses game options. */
final class GameCommands {
    static final List<String> STARTUP = Collections.unmodifiableList(Arrays.asList(
            "-fullscreen", "-nosplash", "-fastboot", "-linear_scale", "-gamepad"));
    private static final List<String> DISPLAY_FLAGS = Arrays.asList(
            "-annunbezel", "-dedannunbezel", "-annunlamps", "-noscoreboard");
    private static final List<String> IMPORT_VALUES = Arrays.asList(
            "-keymapfile", "-config", "-x", "-y", "-rotate", "-scanline_shunt", "-scanline_alpha");
    private static final List<String> IMPORT_FLAGS = Arrays.asList(
            "-nomanymouse", "-nojoystick", "-tiphat", "-openhat");

    private static final Set<String> MANAGED_VALUES = new HashSet<>(Arrays.asList(
            "-homedir", "-datadir", "-romdir", "-ramdir", "-framefile", "-script", "-zlua",
            "-scorebezel_layout", "-skillbezel_layout", "-useoverlaysb"));
    private static final Set<String> UNSUPPORTED_OPTIONS = new HashSet<>(Arrays.asList(
            "-manymouse", "-scoreboard", "-scoreport", "-usbscoreboard", "-scorepanel"));

    static boolean fixedOption(String value) {
        String option = value.toLowerCase(Locale.ROOT);
        return STARTUP.contains(option) || DISPLAY_FLAGS.contains(option)
                || option.equals("-novsync") || option.equals("-software_video");
    }

    static List<String> inherited(String game, List<String> options) {
        List<String> result = new ArrayList<>(options);
        removeWithValue(result, "-lives");
        result.removeIf(option -> !RomCatalog.acceptsFrameOption(game, option));
        return result;
    }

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
        List<String> input = split(text.replace("\\\r\n", "").replace("\\\n", ""), true);
        validateVersion(input);
        List<String> kept = new ArrayList<>();
        for (int i = 0; i < input.size(); i++) {
            String value = input.get(i), option = value.toLowerCase(Locale.ROOT);
            if (option.equals("-gamepad_reorder"))
                throw new IOException("-gamepad_reorder is unavailable; use Configure controller");
            if (option.equals("-scorebezel") || IMPORT_FLAGS.contains(option) || fixedOption(option)) continue;
            if (MANAGED_VALUES.contains(option) || IMPORT_VALUES.contains(option)) {
                if (++i >= input.size() || input.get(i).startsWith("-") &&
                        !input.get(i).matches("-\\d+(\\.\\d+)?"))
                    throw new IOException("Missing value for " + option);
            } else kept.add(value);
        }
        return new VideoOptions(kept).arguments(kept);
    }

    static void validate(List<String> options) {
        validateVersion(options);
        for (String argument : options) {
            String option = argument.toLowerCase(Locale.ROOT);
            if (option.equals("-scorebezel") || MANAGED_VALUES.contains(option)) {
                throw new IllegalArgumentException(option
                        + " is set by the launcher. Use the file fields above.");
            }
            if (UNSUPPORTED_OPTIONS.contains(option)) {
                throw new IllegalArgumentException(option
                        + " requires desktop input or scoreboard hardware and is unavailable on Android.");
            }
            checkArgument(argument);
        }
    }

    static void checkArgument(String argument) {
        // Some upstream game-specific parsers still use 400-byte argument buffers.
        if (argument.isEmpty() || argument.indexOf('\0') >= 0
                || argument.getBytes(StandardCharsets.UTF_8).length > 398) {
            throw new IllegalArgumentException("A launch argument is empty or too long. "
                    + "Use shorter folder names and arguments (at most 398 UTF-8 bytes each).");
        }
    }

    static String version(List<String> options) {
        String revision = readVersion(options);
        return revision == null ? "" : revision;
    }

    private static void validateVersion(List<String> options) {
        if (readVersion(options) == null)
            throw new IllegalArgumentException("Use at most one -version option and supply its revision.");
    }

    static String readVersion(List<String> options) {
        String revision = "";
        for (int i = 0; i < options.size(); i++) {
            if (!options.get(i).equalsIgnoreCase("-version")) continue;
            if (!revision.isEmpty() || ++i == options.size()) return null;
            revision = options.get(i);
            if (revision.isEmpty() || revision.startsWith("-")) return null;
        }
        return revision;
    }

    /** Explicit selections supersede any imported -version; Default can restore it. */
    static String withVersion(List<String> options, String version) {
        List<String> result = new ArrayList<>(options);
        // The picker can also repair an incomplete saved revision.
        for (int i = result.size() - 1; i >= 0; i--) {
            if (!result.get(i).equalsIgnoreCase("-version")) continue;
            result.remove(i);
            if (i < result.size() && !result.get(i).startsWith("-")) result.remove(i);
        }
        if (!version.isEmpty()) {
            result.add("-version");
            result.add(version);
        }
        return join(result);
    }

    static String join(List<String> options) {
        StringBuilder result = new StringBuilder();
        for (String value : options) {
            if (result.length() > 0) result.append(' ');
            result.append('"').append(value.replace("\\", "\\\\").replace("\"", "\\\"")).append('"');
        }
        return result.toString();
    }

    /**
     * Tokenize quoted arguments without invoking a shell or expanding variables.
     * Backslash escapes the next character outside single quotes.
     */
    static List<String> split(String input) {
        return split(input, false);
    }

    private static List<String> split(String input, boolean comments) {
        List<String> result = new ArrayList<>();
        if (input == null || input.isEmpty()) return result;
        if (input.length() > 8192) {
            throw new IllegalArgumentException("Extra arguments are too long (maximum 8192 characters).");
        }
        StringBuilder word = new StringBuilder();
        char quote = 0;
        boolean escaped = false;
        boolean started = false;
        for (int i = 0; i < input.length(); i++) {
            char ch = input.charAt(i);
            if (ch == 0) throw new IllegalArgumentException("Arguments cannot contain NUL characters.");
            if (escaped) {
                word.append(ch);
                escaped = false;
                started = true;
            } else if (ch == '\\' && quote != '\'') {
                escaped = true;
                started = true;
            } else if (quote != 0) {
                if (ch == quote) quote = 0;
                else word.append(ch);
            } else if (ch == '\'' || ch == '"') {
                quote = ch;
                started = true;
            } else if (comments && ch == '#') {
                while (i + 1 < input.length() && input.charAt(i + 1) != '\n' && input.charAt(i + 1) != '\r') i++;
            } else if (Character.isWhitespace(ch)) {
                if (started) {
                    addWord(result, word);
                    started = false;
                }
            } else {
                word.append(ch);
                started = true;
            }
        }
        if (escaped) throw new IllegalArgumentException("Extra arguments end with an unfinished backslash escape.");
        if (quote != 0) throw new IllegalArgumentException("Close the quotation mark in extra arguments.");
        if (started) addWord(result, word);
        return result;
    }

    private static void addWord(List<String> result, StringBuilder word) {
        if (word.length() == 0) throw new IllegalArgumentException("An empty quoted argument is not supported.");
        result.add(word.toString());
        word.setLength(0);
        if (result.size() > 128) throw new IllegalArgumentException("Use at most 128 extra arguments.");
    }
}
