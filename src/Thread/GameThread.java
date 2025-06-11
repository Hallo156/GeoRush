package Thread;

import AnimationStuff.AnimationS;
import gameGen.Load;

import static AnimationStuff.AnimationS.CurrentMode;
import static FrameGen.RightPanel.challenge;
import static MoveAbleObject.Player.special;
import static gameGen.Load.ChallengeSLevels;
import static gameGen.LoadBeforeLvL.DoLoadBefore;
import static gameGen.OtherFunctions.loop;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class GameThread extends Thread{

    @Override
    public void run() {

        if(challenge) {
            AnimationS.CurrentMode = Load.ChallengeLevels;
        } else {
            AnimationS.CurrentMode = Load.NormalLevels;
        }
        if(special){
            CurrentMode = ChallengeSLevels;
        }
        DoLoadBefore();
        loop();
    }
}
