/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package android.content;

/** Host-test surface for the preference methods used by GameProfiles. */
public interface SharedPreferences {
    String getString(String key, String fallback);
    boolean contains(String key);
    Editor edit();

    interface Editor {
        Editor putString(String key, String value);
        Editor remove(String key);
        void apply();
    }
}
