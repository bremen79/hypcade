/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.DataInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** One editable library for the active game folder. Never take launch arguments from intents. */
final class ExternalLibrary {
    static final String ACTION = "org.hypseus.android.LAUNCH_GAME";
    static final String FILE = "hypcade-library.json";
    private static final int MAX_BYTES = 8 * 1024 * 1024;
    // Serialize library reads and writes even across Activity recreation.
    static final ExecutorService writer = Executors.newSingleThreadExecutor();

    private ExternalLibrary() {}

    private static String artwork(File root, LaunchConfig game) {
        File frames = new File(root, game.framefile);
        String stem = frames.getName().replaceFirst("[.][^.]+$", "");
        for (File base : new File[]{new File(root, "artwork/" + stem),
                new File(frames.getParentFile(), stem), new File(root, "artwork/" + game.game)}) {
            for (String ext : new String[]{".png", ".jpg", ".jpeg", ".webp"}) {
                File image = new File(base.getPath() + ext);
                try {
                    if (image.isFile() && image.canRead()) return LaunchConfig.relativePath(root, image);
                } catch (IOException ignored) { /* Missing or outside this library. */ }
            }
        }
        return null;
    }

    static LaunchConfig fromJson(JSONObject json) {
        return GameProfiles.decode(json.optString("id", ""), json::optString);
    }

    private static JSONObject read(File file) throws IOException, JSONException {
        if (!file.exists()) return new JSONObject().put("version", 1);
        if (!file.isFile()) throw new IOException("Invalid library file.");
        try (FileInputStream stream = new FileInputStream(file);
             DataInputStream input = new DataInputStream(stream)) {
            long size = stream.getChannel().size();
            if (size > MAX_BYTES) throw new IOException("Library file is too large.");
            byte[] bytes = new byte[(int) size];
            input.readFully(bytes);
            JSONObject library = new JSONObject(new String(bytes, StandardCharsets.UTF_8));
            if (library.getInt("version") != 1) throw new IOException("Unsupported library version.");
            library.getString("directory");
            library.getJSONArray("games");
            return library;
        }
    }

    private static List<LaunchConfig> readGames(File file, File home, boolean includeInactive)
            throws IOException {
        List<LaunchConfig> games = new ArrayList<>();
        try {
            JSONObject library = read(file);
            String path = home.getPath();
            JSONArray active = path.equals(library.optString("directory")) ? library.optJSONArray("games") : null;
            JSONObject inactive = library.optJSONObject("inactive");
            JSONArray saved = includeInactive && inactive != null ? inactive.optJSONArray(path) : null;
            HashSet<String> ids = new HashSet<>();
            for (JSONArray entries : new JSONArray[]{active, saved}) {
                if (entries == null) continue;
                for (int i = 0; i < entries.length(); i++) {
                    LaunchConfig game = fromJson(entries.getJSONObject(i));
                    if (game.id.isEmpty() || !ids.add(game.id))
                        throw new IOException("Invalid or duplicate game ID.");
                    games.add(game);
                }
            }
            return games;
        } catch (JSONException | IllegalArgumentException error) {
            throw new IOException("Cannot read " + FILE + ". Check the game settings.", error);
        }
    }

    // Read after all pending settings changes, including a previous Activity's final save.
    static List<LaunchConfig> load(File file, File home, boolean includeInactive) throws IOException {
        try {
            return writer.submit(() -> readGames(file, home, includeInactive)).get();
        } catch (InterruptedException interrupted) {
            Thread.currentThread().interrupt();
            throw new IOException("Library read cancelled.", interrupted);
        } catch (java.util.concurrent.ExecutionException failure) {
            throw new IOException(failure.getCause().getMessage(), failure.getCause());
        }
    }

    static LaunchConfig find(File file, File home, String id) throws IOException {
        if (id.isEmpty()) throw new IOException("Missing game_id.");
        for (LaunchConfig game : load(file, home, false)) if (game.id.equals(id)) return game;
        throw new IOException("Game unavailable. Rescan the current folder in Hypcade.");
    }

    static void save(File file, File home, List<LaunchConfig> profiles,
                     List<LaunchConfig> discovered) throws IOException {
        publish(file, home, profiles, RomInventory.available(home, discovered));
    }

    // The public games array only lists playable titles. Keep other settings in
    // the same file so changing folders or temporarily removing media is lossless.
    static void publish(File file, File home, List<LaunchConfig> profiles,
                        List<LaunchConfig> available) throws IOException {
        try {
            JSONObject library = read(file);
            JSONObject inactive = library.has("inactive") ? library.getJSONObject("inactive") : new JSONObject();
            String previous = library.optString("directory");
            String path = home.getPath();
            if (!previous.isEmpty() && !previous.equals(path)) {
                JSONArray old = library.getJSONArray("games");
                JSONArray saved = inactive.optJSONArray(previous);
                if (saved != null) for (int i = 0; i < saved.length(); i++) old.put(saved.get(i));
                inactive.put(previous, old);
            }
            JSONArray games = new JSONArray(), missing = new JSONArray();
            HashSet<String> playable = new HashSet<>();
            for (LaunchConfig game : available) {
                playable.add(game.id);
                games.put(new JSONObject(GameProfiles.fields(game)).put("id", game.id)
                        .put("type", game.game.equals("singe") ? "singe" : "daphne")
                        .put("image", artwork(home, game)));
            }
            for (LaunchConfig game : profiles) if (!playable.contains(game.id))
                missing.put(new JSONObject(GameProfiles.fields(game)).put("id", game.id));
            inactive.put(path, missing.length() == 0 ? null : missing);
            String json = library.put("directory", path).put("games", games)
                    .put("inactive", inactive.length() == 0 ? null : inactive).toString(2);
            byte[] bytes = json.getBytes(StandardCharsets.UTF_8);
            if (bytes.length > MAX_BYTES) throw new IOException("Library file is too large.");
            File root = file.getParentFile();
            if (!root.isDirectory() && !root.mkdirs()) throw new IOException("Cannot create " + root);
            File temp = File.createTempFile(".hypcade-", ".tmp", root);
            try {
                try (FileOutputStream out = new FileOutputStream(temp)) {
                    out.write(bytes);
                    out.getFD().sync();
                }
                if (!temp.renameTo(file)) throw new IOException("Cannot replace " + FILE);
            } finally {
                if (temp.exists() && !temp.delete()) throw new IOException("Cannot remove temporary library.");
            }
        } catch (JSONException invalid) {
            throw new IOException("Cannot encode the game library.", invalid);
        }
    }
}
