package gameGen;

import FrameGen.GameFrame;

import static AnimationStuff.AnimationS.CurrentMode;
import static AnimationStuff.AnimationS.restart;
import static gameGen.Load.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */


public class LoadBeforeLvL {

    public static GameFrame Map;

    public static void DoLoadBefore(){
        int[][] example = new int[mapSize][mapSize];

        Map = new GameFrame(example);
        CurrentMode.setUpFrame(Map);
        Numbers.setUpFrame(Map);
        restart();
    }
}
