/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import android.content.SharedPreferences;

/** Profiles and the selected draft belong to the canonical game folder. */
final class GameProfiles {
    private final SharedPreferences preferences;
    final String directory;

    GameProfiles(SharedPreferences preferences, String directory) {
        this.preferences = preferences;
        this.directory = directory;
    }

    // Existing installations have one global profile set. Bind it once to the
    // folder selected at startup, before the user can switch libraries.
    void adoptPreviousProfiles() {
        if (directory.isEmpty()) return;
        SharedPreferences.Editor edit = preferences.edit();
        for (String name : new String[]{"profiles", "draft"}) {
            String previous = preferences.getString(name, null);
            if (previous == null) continue;
            if (!preferences.contains(key(name))) edit.putString(key(name), previous);
            edit.remove(name);
        }
        edit.apply();
    }

    String read(String name, String fallback) {
        return directory.isEmpty() ? fallback : preferences.getString(key(name), fallback);
    }

    void save(String name, String value) {
        if (!directory.isEmpty()) preferences.edit().putString(key(name), value).apply();
    }

    private String key(String name) { return name + ":" + directory; }
}
