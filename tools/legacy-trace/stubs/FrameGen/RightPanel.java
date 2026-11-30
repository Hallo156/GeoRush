package FrameGen;

import Thread.GameThread;

/** Trace stub: the menu panel's statics and the one call the game logic makes into it. */
public class RightPanel {
    public static float Volume = 50;
    public static boolean legacy = false;
    public static boolean challenge = false;
    public static int deathsBefore = 0;
    public static GameThread Game;

    public static void randomizeStrings() {
    }

    public void levelClearedMessage() {
        deathsBefore = gameGen.Load.Deaths;
    }
}
