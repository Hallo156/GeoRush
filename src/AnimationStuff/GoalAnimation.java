package AnimationStuff;

import static AnimationStuff.AnimationS.*;
import static gameGen.ColorS.rand;
import static gameGen.Load.mapSize;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class GoalAnimation {



    public static void animationNorm() throws InterruptedException {

        boolean multi = CurrentMode.isMulti();
        int maxFrame = CurrentMode.maxFrames();
        if(multi){
            for(int y = 0; y < maxFrame; y++){
                theBetterPlaceHolder[y][one][second] = 99;
            }
        } else {
            placeHolder[one][second] = 99;

        }
        setShowCurrentMap();
        second++;
        if (second == mapSize) {
            second = 0;
            one++;
            if (one == mapSize) {
                swusch(false);
            }
        }

    }

    public static void animationRandom() throws InterruptedException {

        setShowCurrentMap();
        boolean multi = CurrentMode.isMulti();
        int maxFrame = CurrentMode.maxFrames();
        if(multi){
            for(int y = 0; y < maxFrame; y++){
                for (int i = 0; i < 1; ) {
                    one = rand.nextInt(24);
                    second = rand.nextInt(24);
                    if (theBetterPlaceHolder[y][one][second] != 99) {
                        i++;
                    }
                }
                theBetterPlaceHolder[y][one][second] = 99;
            }
        } else {
            for (int i = 0; i < 1; ) {
                one = rand.nextInt(24);
                second = rand.nextInt(24);
                if (placeHolder[one][second] != 99) {
                    i++;
                }
            }
            placeHolder[one][second] = 99;
        }
        setCount ++;
        if (setCount == 576) {
            swusch(false);
        }

    }



    public static void animationCircle() throws InterruptedException {
        boolean multi = CurrentMode.isMulti();
        int maxFrame = CurrentMode.maxFrames();
        if(multi){
            for(int y = 0; y < maxFrame; y++){
                theBetterPlaceHolder[y][one][second] = 99;
            }
        } else {
            placeHolder[one][second] = 99;

        }
        if (setCount == 576) {
            swusch(false);
        }
        setShowCurrentMap();
        if (!reverse) {
            if (second != mapSize - XMinus - 1) {
                second++;
            } else {
                one++;
                if (one == mapSize - YMinus - 1) {
                    reverse = true;
                    YMinus++;
                }
            }
        } else {
            if (second != XMinus) {
                second--;
            } else {
                one--;
                if (one == YMinus) {
                    reverse = false;
                    XMinus++;
                }
            }
        }
        setCount++;


    }

    public static void setShowCurrentMap(){
        boolean multi = CurrentMode.isMulti();
        if(multi){
            CurrentMode.setMap(theBetterPlaceHolder);
        } else {
            CurrentMode.setMap(placeHolder);
        }
    }

    public static void animationYinYang() throws InterruptedException {


    }
}
