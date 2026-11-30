package gameGen;

import AnimationStuff.AnimationS;
import FrameGen.GameFrame;
import FrameGen.LeftPanel;
import FrameGen.RightPanel;
import Lists.ButtonList;
import Lists.LevelList;
import MoveAbleObject.Move;
import MoveAbleObject.Player;

import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.nio.charset.StandardCharsets;
import java.util.Random;

/**
 * Plays seeded random input sequences through the original game rules, one level at a time,
 * and writes the state hash after every input. The C++ port replays the same inputs and must
 * reach the same hashes. Run by tools/java_traces.ps1 on a patched copy of legacy/java.
 *
 * Args: outDir runsPerLevel maxSteps
 */
public class TraceMain {
    private static volatile long progress = 0;
    private static volatile String where = "start";

    public static void main(String[] args) throws Exception {
        String outDir = args[0];
        int runs = Integer.parseInt(args[1]);
        int maxSteps = Integer.parseInt(args[2]);
        startWatchdog();

        Load.rightPanel = new RightPanel();
        Load.leftPanel = new LeftPanel();
        Load.DoLoad();

        traceMode(outDir, "normal", 1, Load.NormalLevels, OnlyArray.NamesNormal, false, runs, maxSteps);
        traceMode(outDir, "challenge", 2, Load.ChallengeLevels, OnlyArray.NamesChallenge, false, runs, maxSteps);
        traceMode(outDir, "secret", 3, Load.ChallengeSLevels, new String[]{"Null", "Extra1", "Extra2", "Extra3"}, true,
                runs, maxSteps);
        System.exit(0);
    }

    private static void startWatchdog() {
        Thread dog = new Thread(() -> {
            long last = -1;
            while (true) {
                try {
                    Thread.sleep(10000);
                } catch (InterruptedException e) {
                    return;
                }
                if (progress == last) {
                    System.err.println("HANG in " + where);
                    System.exit(3);
                }
                last = progress;
            }
        });
        dog.setDaemon(true);
        dog.start();
    }

    private static void traceMode(String outDir, String mode, int modeNo, LevelList list, String[] names, boolean special,
                                  int runs, int maxSteps) throws Exception {
        for (int idx = 1; idx < names.length; idx++) {
            String file = String.format("%s/%s_%02d_%s.trace", outDir, mode, idx, names[idx]);
            try (Writer w = new OutputStreamWriter(new FileOutputStream(new File(file)), StandardCharsets.UTF_8)) {
                w.write("# GeoRush reference run from the Java original (tools/java_traces.ps1). Do not edit.\n");
                w.write("level " + names[idx] + " mode " + mode + " index " + idx + "\n");
                for (int r = 0; r < runs; r++) {
                    long seed = modeNo * 1000L + idx * 10L + r;
                    where = names[idx] + " run " + r;
                    // The last run of a level starts with the time stop ability, which random walks never pick up.
                    runOne(w, list, idx, special, seed, maxSteps, r == runs - 1);
                }
            }
        }
    }

    private static void resetFlags(boolean special) {
        OtherFunctions.TimeStop = -1000;
        OtherFunctions.TimeStopAble = false;
        OtherFunctions.hover = false;
        OtherFunctions.deathAnimation = false;
        OtherFunctions.runLoop = true;
        OtherFunctions.gameRunning = true;
        OtherFunctions.currentMulti = false;
        Player.playerDeath = false;
        Player.resetOnce = false;
        Player.skipARemove = false;
        Player.SKey = false;
        Player.special = special;
        FieldGen.Lock1 = true;
        FieldGen.Lock2 = true;
        FieldGen.Lock3 = true;
        FieldGen.Lock4 = true;
        FieldGen.Lock5 = true;
        Load.Buttons = new ButtonList();
        Load.Deaths = 0;
        Load.LvLClear = 0;
        Load.MoveUnits = 0;
        Load.Finish = false;
        Load.animation = false;
        Load.Switch = 0;
        RightPanel.deathsBefore = 0;
        RightPanel.legacy = false;
    }

    private static void runOne(Writer w, LevelList list, int idx, boolean special, long seed, int maxSteps,
                               boolean timeStopAble) throws Exception {
        resetFlags(special);
        OtherFunctions.TimeStopAble = timeStopAble;
        Load.Frames.removeAll();
        AnimationS.CurrentMode = list;
        LoadBeforeLvL.Map = new GameFrame(new int[Load.mapSize][Load.mapSize]);
        list.setUpFrame(LoadBeforeLvL.Map);
        Load.Numbers.setUpFrame(LoadBeforeLvL.Map);
        list.afterAni(true);
        list.setCurrentItem(idx);
        OtherFunctions.currentMulti = list.isMulti();
        list.afterAni(false);
        TraceRng.seed(seed);
        Random ev = new Random(seed ^ 0x5EEDL);

        w.write("run seed " + seed + " timestop " + (timeStopAble ? 1 : 0) + "\n");
        w.write("init " + hash(list) + "\n");
        String end = "limit";
        for (int step = 0; step < maxSteps; step++) {
            if (Load.animation) {
                end = "complete";
                break;
            }
            if (!OtherFunctions.runLoop) {
                end = "gameover";
                break;
            }
            String e = pick(ev);
            apply(e);
            int guard = 0;
            while (OtherFunctions.deathAnimation && guard++ < 100) {
                AnimationS.youDied();
            }
            progress++;
            w.write(e + " " + hash(list) + "\n");
        }
        if (Load.animation) {
            end = "complete";
        } else if (!OtherFunctions.runLoop) {
            end = "gameover";
        }
        w.write("end " + end + "\n");
    }

    private static String pick(Random ev) {
        int r = ev.nextInt(100);
        if (r < 24) return "R";
        if (r < 44) return "L";
        if (r < 58) return "U";
        if (r < 88) return "D";
        if (r < 91) return "H";
        if (r < 94) return "N";
        if (r < 96) return "P";
        if (r < 99) return "S" + (1 + ev.nextInt(3));
        return "F";
    }

    private static void apply(String e) {
        switch (e) {
            case "R" -> OtherFunctions.Movement(Move.RIGHT, -1);
            case "L" -> OtherFunctions.Movement(Move.LEFT, -1);
            case "U" -> OtherFunctions.Movement(Move.UP, -1);
            case "D" -> OtherFunctions.Movement(Move.DOWN, -1);
            case "H" -> OtherFunctions.Movement(Move.Hover, -1);
            case "N" -> OtherFunctions.Movement(Move.NextSwitch, 1);
            case "P" -> OtherFunctions.Movement(Move.NextSwitch, 2);
            case "F" -> {
                if (OtherFunctions.TimeStop < -999 && OtherFunctions.TimeStopAble) {
                    OtherFunctions.TimeStop = 1000;
                }
            }
            default -> OtherFunctions.Movement(Move.ExactSwitch, e.charAt(1) - '0');
        }
    }

    private static long h;

    private static void feed(int v) {
        for (int i = 0; i < 4; i++) {
            h ^= (v >>> (8 * i)) & 0xFF;
            h *= 0x100000001b3L;
        }
    }

    /** FNV-1a 64 over every screen's cells and the scalars the rules carry between inputs. */
    private static String hash(LevelList list) {
        h = 0xcbf29ce484222325L;
        if (OtherFunctions.currentMulti) {
            int[][][] maps = list.getFullExtraMap();
            for (int z = 0; z < list.maxFrames(); z++) {
                for (int[] row : maps[z]) {
                    for (int v : row) feed(v);
                }
            }
        } else {
            for (int[] row : list.getCurrentMap()) {
                for (int v : row) feed(v);
            }
        }
        feed(Load.Deaths);
        feed(OtherFunctions.TimeStop);
        feed(OtherFunctions.hover ? 1 : 0);
        feed(OtherFunctions.TimeStopAble ? 1 : 0);
        feed(FieldGen.Lock1 ? 1 : 0);
        feed(FieldGen.Lock2 ? 1 : 0);
        feed(FieldGen.Lock3 ? 1 : 0);
        feed(FieldGen.Lock4 ? 1 : 0);
        feed(FieldGen.Lock5 ? 1 : 0);
        feed(Load.animation ? 1 : 0);
        return String.format("%016x", h);
    }
}
