/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
package org.hypseus.android;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Collections;
public final class ArcadeSetupTest {
    private static void check(boolean value,String message) {if(!value) throw new AssertionError(message);}
    public static void main(String[] args) throws Exception {
        ControlMap emptyControls = new ControlMap();
        check(emptyControls.canPlay(false, true), "Mobile touch needs no controller");
        check(!emptyControls.canPlay(false, false), "Mobile requires some input");
        check(!emptyControls.canPlay(true, true), "Arcade requires controller even if touch requested");
        check(!emptyControls.canPlay(true, false), "Arcade blocks missing controller");
        for (String game : new String[]{"ace", "dle11", "dle20", "dle21", "sae", "lair2", "lair_a", "lair_b", "lair_c", "lair_d", "lair_e", "lair_f", "lair_ita", "laireuro", "lair", "lair_n1", "lair_x", "lair_d2", "ace_a", "ace_a2", "aceeuro", "ace91", "ace91_euro"}) {
            GuidanceSupport support = GuidanceSupport.forArguments(new String[]{game, "vldp"});
            check(support.visual && support.cue == !game.equals("lair2"), "Supported ROM guidance");
            check(!GuidanceSupport.forArguments(new String[]{game,"-VERSION","99"}).visual, "Unsupported revision");
            check(!GuidanceSupport.forArguments(new String[]{game,"-version"}).visual, "Missing revision");
        }
        for (String game : new String[]{"lair2", "lair2_319_euro", "lair2_319_span"}) {
            for (String version : new String[]{"6", "8", "9"}) {
                GuidanceSupport support=GuidanceSupport.forArguments(new String[]{game,"-version",version});
                check(support.visual && !support.cue, "All native DL2 3.19 prompts");
                check(support.watch, "Watch follows all native DL2 3.19 hint revisions");
                check(MoveMode.labels(game).length==2, "Native prompts use Off/On");
            }
            check(GuidanceSupport.forArguments(new String[]{game}).visual,"Native DL2 alias default");
            check(!GuidanceSupport.forArguments(new String[]{game,"-version","8","-version","9"}).visual,"Ambiguous DL2 revision");
            for (String version : new String[]{"4","10","-1"})
                check(!GuidanceSupport.forArguments(new String[]{game,"-version",version}).visual,"DL2 without native prompts");
        }
        for (String game : new String[]{"lair2_319_euro", "lair2_319_span"})
            check(LaunchConfig.inferGame(game+".daphne/video.txt").equals(game),"Native DL2 alias discovery");
        for (String[] revision : new String[][]{{"lair2_211","1"},{"lair2_300","2"},
                {"lair2_314","3"},{"lair2_315","0"},{"lair2_316_euro","7"},{"lair2_318","5"}}) {
            for (String game : new String[]{"lair2",revision[0]}) {
                GuidanceSupport support=GuidanceSupport.forArguments(new String[]{game,"-version",revision[1]});
                check(support.visual && !support.cue,"Older DL2 uses live ROM-derived guidance");
                check(support.watch,"Watch follows ROM-derived DL2 moves");
                check(MoveMode.labels(game).length==2,"Older DL2 guidance has Off/On labels");
            }
            check(GuidanceSupport.forArguments(new String[]{revision[0]}).watch,"Older DL2 default revision");
            check(LaunchConfig.inferGame(revision[0]+".daphne/video.txt").equals(revision[0]),"Older DL2 discovery");
        }
        check(!GuidanceSupport.forArguments(new String[]{"ace","-version","1","-version","2"}).cue, "Repeated revision cannot bypass guard");
        for (String[] revision : new String[][]{
                {"dle21", "0", "dle20"}, {"dle11", "1", "dle11"},
                {"ace", "2", "ace_a2"}, {"lair", "2", "lair_f"}, {"laireuro", "2", "lair_ita"},
                {"ace91", "1", "ace91_euro"}, {"ace_a2", "1", "ace_a2"}, {"lair_f", "3", "lair_f"},
                {"lairalt", "6", "lair_x"}, {"lair2_211", "6", "lair2"}}) {
            GuidanceSupport support = GuidanceSupport.forArguments(new String[]{revision[0], "vldp", "-version", revision[1]});
            check(support.visual && support.watch && support.game.equals(revision[2]), "Guidance must use the loaded revision");
            check(RomCatalog.label(revision[0], revision[1]).equals(RomCatalog.label(support.game)), "Guidance and ROM label disagree");
        }
        for(String[] revision:new String[][]{{"lair_n1","5"},{"lair_x","6"},{"lair_d2","3"},{"ace91","0"},{"ace91_euro","1"}})
            check(GuidanceSupport.forArguments(new String[]{revision[0],"-version",revision[1]}).visual,"Canonical revision guard");
        check(GuidanceSupport.forArguments(new String[]{"lair"}).visual, "F2 guidance is published");
        GuidanceSupport singeSupport = GuidanceSupport.forArguments(new String[]{"singe","-script","SAe.singe"});
        check(singeSupport.scriptControlled && !singeSupport.visual && !singeSupport.cue, "Lua owns moves and cues");
        check(!GuidanceSupport.forArguments(null).visual, "Smoke test has no guidance");
        check(ControlMap.KEYS[11] == 16 && ControlMap.optional(11), "Game options maps to native service key 9");
        Path root=Files.createDirectories(Path.of(args[0],"scan-games"));
        for(String game:new String[]{"ace","dle21","lair2","laireuro","lair_ita"}) {
            Path dir=Files.createDirectories(root.resolve(game+".daphne"));
            Files.writeString(dir.resolve(game+".txt"),".\n0 video.m2v\n");
            Files.write(dir.resolve("video.m2v"),new byte[]{0,0,1});
            Files.writeString(dir.resolve("readme.txt"),"not a framefile");
        }
        Path outside=Files.createDirectories(root.getParent().resolve("outside-scan"));
        Files.writeString(outside.resolve("ace.txt"),".\n0 video.m2v\n");
        Files.createSymbolicLink(root.resolve("escape"),outside);
        Files.createSymbolicLink(root.resolve("loop"),root);
        GameScanner.Result found=GameScanner.scan(root.toFile(),Collections.emptyList(),()->false);
        check(found.games.size()==5,"Discover five valid games, ignore bad framefiles and escaped/cyclic links");
        for (LaunchConfig detected : found.games) {
            int expected = LaunchConfig.SCORE_OFF;
            check(detected.scoreLayout == expected, "Default scoreboard layout for " + detected.game);
            check(!detected.extraArguments.contains("-linear_scale"), "Scaling is not a profile setting");
            check(!detected.extraArguments.contains("-fastboot"), "Fast boot is not a profile setting");
        }
        Path commands = root.resolve("ace.daphne/ace.commands");
        Files.writeString(commands, "\ufeff# test\r\n-SCANLINES -novsync -showfps "
                + "-bank 0 0010 -bank 1 1000 -version 1 -bezel \"name # one.png\" "
                + "-framefile \"/desktop/frame file.txt\" -x 640 -y 480 -rotate -90 "
                + "-config old.ini -nojoystick -useoverlaysb 2 # trailing comment\n");
        LaunchConfig imported = GameScanner.scan(root.toFile(), Collections.emptyList(), ()->false)
                .games.stream().filter(c->c.game.equals("ace")).findFirst().orElseThrow();
        java.util.List<String> importedArgs = GameCommands.split(imported.extraArguments);
        VideoOptions importedVideo = new VideoOptions(importedArgs);
        check(java.util.Arrays.asList(imported.arguments(root.toFile())).contains("-fastboot"),
                "Space Ace starts fast even when the commands file omits the flag");
        check(importedVideo.scanlines && importedVideo.showFps && !importedArgs.contains("-novsync"),
                "Command-file settings override new-profile defaults");
        check(importedArgs.contains("name # one.png") && java.util.Collections.frequency(importedArgs,"-bank")==2,
                "Preserve quoted values, comments, repeated ROM banks");
        check(!importedArgs.contains("-framefile") && !importedArgs.contains("-x") && !importedArgs.contains("-config")
                && !importedArgs.contains("-nojoystick") && !importedArgs.contains("2"), "Android owns paths, display, controls and score");
        importedVideo.scanlines=false;
        LaunchConfig edited = new LaunchConfig(imported.id, imported.name, imported.game, imported.framefile,
                imported.script, importedVideo.arguments(importedArgs), MoveMode.OFF, false, LaunchConfig.SCORE_OFF);
        Files.writeString(commands, "-scanlines -novsync -FASTBOOT -fastboot -bank 0 1111");
        check(!GameCommands.read(root.toFile(), root.resolve("ace.daphne/ace.txt").toFile())
                .toLowerCase(java.util.Locale.ROOT).contains("-fastboot"), "Ignore imported fast boot flags");
        LaunchConfig rescanned = GameScanner.scan(root.toFile(), Collections.singletonList(edited), ()->false)
                .games.stream().filter(c->c.id.equals(edited.id)).findFirst().orElseThrow();
        check(rescanned == edited && rescanned.scoreLayout == LaunchConfig.SCORE_OFF && !new VideoOptions(GameCommands.split(rescanned.extraArguments)).scanlines,
                "Rescan preserves GUI choices and imported native options despite changed file");
        check(!java.util.Arrays.asList(edited.arguments(root.toFile())).contains("-scorebezel"), "GUI score off wins");
        Files.writeString(commands, "-bezel \"unfinished");
        check(!GameScanner.scan(root.toFile(), Collections.emptyList(), ()->false).commandErrors.isEmpty(), "Malformed commands reported");
        Files.writeString(commands, "-framefile");
        check(!GameScanner.scan(root.toFile(), Collections.emptyList(), ()->false).commandErrors.isEmpty(), "Missing managed value reported");
        Files.writeString(commands, "x".repeat(8193));
        check(!GameScanner.scan(root.toFile(), Collections.emptyList(), ()->false).commandErrors.isEmpty(), "Bound command file size");
        Files.delete(commands);
        Files.writeString(outside.resolve("escape.commands"), "-scanlines");
        Files.createSymbolicLink(commands, outside.resolve("escape.commands"));
        check(!GameScanner.scan(root.toFile(), Collections.emptyList(), ()->false).commandErrors.isEmpty(), "Reject escaped command symlink");
        Files.delete(commands);
        LaunchConfig original=found.games.get(0);
        LaunchConfig saved=new LaunchConfig(original.id,"My custom settings",original.game,original.framefile,"","-scanlines",MoveMode.MAX_SCORE,true);
        GameScanner.Result again=GameScanner.scan(root.toFile(),Collections.singletonList(saved),()->false);
        check(again.games.stream().anyMatch(c->c.id.equals(saved.id) && c.moveMode == MoveMode.MAX_SCORE && c.extraArguments.equals("-scanlines")),"Preserve saved settings");
        check(GameScanner.scan(root.toFile(),Collections.emptyList(),()->true).games.isEmpty(),"Cancellation");
        Files.delete(root.resolve("ace.daphne/video.m2v"));
        check(GameScanner.scan(root.toFile(),Collections.emptyList(),()->false).games.size()==4,"Exclude missing media");
        Path singe=Files.createDirectories(root.resolve("singe/custom"));
        Files.writeString(singe.resolve("custom.txt"),".\n0 video.m2v\n");
        Files.write(singe.resolve("video.m2v"),new byte[]{0,0,1});
        Files.writeString(singe.resolve("custom.singe"),"-- fixture");
        check(GameScanner.scan(root.toFile(),Collections.emptyList(),()->false).games.stream()
            .anyMatch(c->c.game.equals("singe") && c.script.equals("singe/custom/custom.singe")),"Pair Singe script automatically");
        Files.writeString(singe.resolve("DL2e.txt"), ".\n0 video.m2v\n");
        Files.writeString(singe.resolve("DL2e.zip"), "fixture");
        Files.writeString(singe.resolve("MyGame.FRAME"), ".\n0 video.m2v\n");
        Files.writeString(singe.resolve("MyGame.singe"), "-- fixture");
        var paired = GameScanner.scan(root.toFile(), Collections.emptyList(), () -> false).games;
        LaunchConfig dl2e = paired.stream().filter(c -> c.framefile.endsWith("/DL2e.txt")).findFirst()
                .orElseThrow(() -> new AssertionError("Mixed-case Singe ZIP was not discovered"));
        check(dl2e.script.equals("singe/custom/DL2e.zip"), "Preserve Singe ZIP casing during discovery");
        var launch = java.util.Arrays.asList(dl2e.arguments(root.toFile()));
        check(launch.contains("-zlua") && launch.get(launch.indexOf("-zlua") + 1).endsWith("/DL2e.zip"),
                "Singe derives the case-sensitive startup script name from the ZIP path");
        check(paired.stream().anyMatch(c -> c.framefile.endsWith("/MyGame.FRAME")
                && c.script.equals("singe/custom/MyGame.singe")), "Match mixed-case loose scripts");
        Files.writeString(singe.resolve("other.framefile"), ".\n0 video.m2v\n");
        Files.writeString(singe.resolve("Other.ZIP"), "fixture");
        check(GameScanner.scan(root.toFile(), Collections.emptyList(), () -> false).games.stream()
                .anyMatch(c -> c.script.equals("singe/custom/Other.ZIP")), "Keep original ZIP name on case-insensitive match");
        if (!Files.exists(singe.resolve("OTHER.zip"))) {
            Files.writeString(singe.resolve("OTHER.zip"), "fixture");
            check(GameScanner.scan(root.toFile(), Collections.emptyList(), () -> false).games.stream()
                    .noneMatch(c -> c.framefile.endsWith("/other.framefile")), "Skip ambiguous ZIP names");
            Files.writeString(singe.resolve("other.zip"), "fixture");
            check(GameScanner.scan(root.toFile(), Collections.emptyList(), () -> false).games.stream()
                    .anyMatch(c -> c.script.equals("singe/custom/other.zip")), "Prefer exact ZIP name");
        }
        Files.writeString(root.resolve("ace.daphne/custom.lst"),".\n0 video.m2v\n");
        Files.write(root.resolve("ace.daphne/video.m2v"),new byte[]{0,0,1});
        LaunchConfig manual=new LaunchConfig("manual","Manual legacy game","ace","ace.daphne/custom.lst","","");
        check(GameScanner.scan(root.toFile(),Collections.singletonList(manual),()->false).games.stream()
            .anyMatch(c->c.id.equals("manual")),"Preserve explicit nonstandard framefiles");
        java.util.List<String> inherited=GameCommands.split("-SCANLINES -scanlines -BLEND -NOVSYNC -linear_scale -fastboot -bank 0 0010 -bezel \"name with spaces.png\"");
        VideoOptions video=new VideoOptions(inherited);
        check(video.scanlines,"Read legacy options case-insensitively");
        video.scanlines=false;
        java.util.List<String> output=GameCommands.split(video.arguments(inherited));
        check(output.equals(java.util.Arrays.asList("-BLEND","-bank","0","0010","-bezel","name with spaces.png")),"Disable flags without losing unrelated options");
        video.scanlines=true;
        output=GameCommands.split(video.arguments(inherited));
        check(java.util.Collections.frequency(output,"-scanlines")==1 && output.contains("-BLEND") && !output.contains("-novsync"),"No duplicate flags");
        check(output.contains("-BLEND"), "Command-file blend is preserved without a GUI control");
        VideoOptions fps=new VideoOptions(java.util.Collections.emptyList());
        check(!fps.showFps,"FPS defaults off");fps.showFps=true;
        java.util.List<String> fpsArgs=GameCommands.split(fps.arguments(java.util.Collections.emptyList()));
        check(new VideoOptions(fpsArgs).showFps,"FPS persists");fps.showFps=false;
        check(!fps.arguments(fpsArgs).contains("-showfps"),"FPS can be disabled");
        String[] old={"dle21","vldp","-framefile","/sd/games.txt","-ROTATE","90","-x","1920","-y","1080","-scanlines"};
        java.util.List<String> fixed=java.util.Arrays.asList(ArcadeDisplay.arguments(old,1280,960));
        check(fixed.contains("/sd/games.txt") && fixed.contains("-scanlines"),"Preserve game and video preferences");
        check(!fixed.contains("90") && !fixed.contains("1920") && !fixed.contains("1080"),"Replace inherited display overrides");
        check(fixed.get(fixed.indexOf("-x")+1).equals("1280") && fixed.get(fixed.indexOf("-y")+1).equals("960"),"Cabinet resolution");
        check(fixed.get(fixed.indexOf("-rotate")+1).equals("0"),"No media rotation");
        check(java.util.Arrays.equals(ArcadeDisplay.arguments(new String[]{"--android-smoke-test"},1280,960),new String[]{"--android-smoke-test"}),"Keep smoke-test entry point");
        java.util.List<String> rotated=java.util.Arrays.asList(ArcadeDisplay.arguments(old,600,800));
        check(rotated.get(rotated.indexOf("-x")+1).equals("800") && rotated.get(rotated.indexOf("-y")+1).equals("600"),"Native landscape size on other cabinets");
        ControlMap map=new ControlMap();
        check(map.add(new ControlMap.Binding(0,"USB|日本語",19,2,-1,0)),"First binding");
        check(!map.add(new ControlMap.Binding(1,"USB|日本語",19,2,-1,0)),"Reject duplicate physical button");
        check(map.add(new ControlMap.Binding(1,"USB|日本語",0,0,1,1)),"Axis binding");
        check(map.add(new ControlMap.Binding(2,"USB|日本語",0,0,1,-1)),"Opposite axis direction");
        check(map.encode().contains("0|VVNCfOaXpeacrOiqng==|19|2|-1|0\n"),
                "Keep the persisted Base64 format across Android API levels");
        ControlMap decoded=ControlMap.decode(map.encode());
        check(decoded.encode().equals(map.encode()),"Lossless persisted mapping");
        check(ControlMap.decode(map.encode()+"    ").bindings.size()==3,"Preference XML trailing indentation");
        check(decoded.bindings.get(0).keyMatches(19,2),"Scancode match");
        check(!decoded.bindings.get(0).keyMatches(19,3),"Distinct physical scancode");
        check(ControlMap.decode("1\ninvalid").bindings.isEmpty(),"Corrupt mapping fallback");
        check(ControlMap.decode("2\n").bindings.isEmpty(),"Unknown version fallback");
        check(!new ControlMap().isComplete(), "Empty setup is blocked");
        check(!decoded.isComplete(), "Partial setup is blocked");
        ControlMap required = new ControlMap();
        for (int action=0; action<ControlMap.NAMES.length; action++)
            if (!ControlMap.optional(action)) required.add(new ControlMap.Binding(action,"keyboard",30+action,0,-1,0));
        check(required.isComplete(), "Optional actions may be skipped");
        check(required.canPlay(false, false), "Configured mobile works without touch");
        check(required.canPlay(false, true), "Configured mobile works with touch");
        check(required.canPlay(true, false), "Configured arcade works");
        check(!decoded.canPlay(false, false), "Partial mapping cannot replace touch");
        check(ControlMap.decode(required.encode()).isComplete(), "Saved setup remains complete");
        for (ControlMap.Binding binding : required.bindings) {
            ControlMap missing = ControlMap.decode(required.encode());
            missing.bindings.removeIf(b -> b.action == binding.action);
            check(!missing.isComplete(), "Every required action including Exit must be assigned");
        }
        check(!ControlMap.decode(required.encode()+"invalid").isComplete(), "Corruption cannot unlock launch");
        System.out.println("Game discovery and controller mapping regressions passed");
    }
}
