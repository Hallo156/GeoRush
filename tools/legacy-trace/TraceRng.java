package gameGen;

import java.util.Random;

/** Seeded random streams that replace the unseeded ones in the game rules for a reference run. */
public class TraceRng {
    public static Random attack = new Random(1);
    public static Random enemy = new Random(2);

    public static void seed(long seed) {
        attack = new Random(seed * 2 + 1);
        enemy = new Random(seed * 2 + 2);
    }
}
