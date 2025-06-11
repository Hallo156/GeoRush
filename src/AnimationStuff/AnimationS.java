package AnimationStuff;

import Lists.LevelList;

import static AnimationStuff.NumberStuff.*;
import static FrameGen.RightPanel.Volume;
import static MoveAbleObject.Player.special;
import static gameGen.ColorS.rand;
import static AnimationStuff.GoalAnimation.*;
import static gameGen.Load.*;
import static gameGen.LoadBeforeLvL.Map;
import static gameGen.OnlyArray.*;
import static gameGen.OtherFunctions.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class AnimationS {

    private static int Phase = 0;
    private static boolean newWhich = true;
    private static int which;
    private static boolean back = false;
    private static int currentBefore = 0;
    private static int startX = 99;
    private static int startY;

    public static int setCount = 0;
    public static int one = 0;
    public static int second = 0;
    public static int XMinus = 0;
    public static int YMinus = 0;

    public static LevelList CurrentMode;

    public static int[][] placeHolder = new int[mapSize][mapSize];
    public static int[][][] theBetterPlaceHolder = new int[mapSize][mapSize][mapSize];
    public static boolean reverse = false;


    public static void restart() {
        currentBefore = 0;
        //special = true;
        //TimeStopAble = true;
        CurrentMode.setCurrentItem(0);
        one = 0;
        second = 0;
        setCount = 0;
        XMinus = 0;
        YMinus = 0;
        startX = 99;
        which = 0;
        Phase = 0;
        newWhich = true;
        back = false;
        Finish = false;
        reverse = false;
        animation = true;
        placeHolder = new int[mapSize][mapSize];
        theBetterPlaceHolder = new int[mapSize][mapSize][mapSize];
        if(special){
            CurrentMode = ChallengeSLevels;
            CurrentMode.setUpFrame(Map);
            currentBefore = 0;
        }
    }

    public static void NextAni() throws InterruptedException {
        if (back) {
            if (Finish) {
                if (Phase < 10) {
                    win();
                } else if (Phase < 15) {
                    numberAni(LvL, LvLsA);
                } else if (Phase < 20) {
                    numberAni(Death, DeathsA);
                } else {
                    Phase = 9;
                }
                Phase++;
                Thread.sleep(500);
            } else {
                animationBack();
            }
        } else {
            if (newWhich) {
                which = 0;
                which = rand.nextInt(3);
                newWhich = false;
                if (CurrentMode.isMulti()) {
                    int[][][] original = CurrentMode.getFullExtraMap();
                    for (int i = 0; i < original.length; i++) {
                        theBetterPlaceHolder[i] = new int[original[i].length][];
                        for (int j = 0; j < original[i].length; j++) {
                            theBetterPlaceHolder[i][j] = new int[original[i][j].length];
                            System.arraycopy(original[i][j], 0, theBetterPlaceHolder[i][j], 0, original[i][j].length);
                        }
                    }
                } else {
                    int[][] original = CurrentMode.getCurrentMap();
                    for (int i = 0; i < original.length; i++) {
                        placeHolder[i] = new int[original[i].length];
                        System.arraycopy(original[i], 0, placeHolder[i], 0, original[i].length);
                    }
                }
            }

            if (which == 0) {
                animationNorm();
            }
            if (which == 1) {
                animationRandom();
            }
            if (which == 2) {
                animationCircle();
            }
        }
    }

    public static void win() {
        for (int i = 0; i < mapSize; i++) {
            for (int j = 0; j < mapSize; j++) {
                placeHolder[i][j] = Win[i * mapSize + j];
                if (reverse) {
                    if (placeHolder[i][j] == 0) {
                        placeHolder[i][j] = 99;
                    } else {
                        placeHolder[i][j] = 0;
                    }
                }
            }
        }
        reverse = !reverse;
        CurrentMode.setMap(placeHolder);
    }

    public static void swusch(boolean All) throws InterruptedException {
        one = 0;
        second = 0;
        setCount = 0;
        reverse = false;
        XMinus = 0;
        YMinus = 0;
        startX = 99;
        newWhich = true;
        if (Finish) {
            DeathsA = setUpNum(Deaths);
            LvLsA = setUpNum(LvLClear);
        }
        if (All) {
            animation = false;
            hover = false;
            back = false;
            currentBefore++;
            CurrentMode.afterAni(true);
            CurrentMode.setCurrentItem(currentBefore);
            currentMulti = CurrentMode.isMulti();
            CurrentMode.afterAni(false);
            if(!special){
                if(TimeStop > -500){
                    TimeStop = -500;
                }
            int e = rand.nextInt(5);
                {
                    switch (e) {
                        case 0:
                            musicPlayer.switchMusic(Music1);
                            break;
                        case 1:
                            musicPlayer.switchMusic(Music2);
                            break;
                        case 2:
                            musicPlayer.switchMusic(Music3);
                            break;
                        case 3:
                            musicPlayer.switchMusic(Music4);
                            break;
                        case 4:
                            musicPlayer.switchMusic(Music5);
                            break;
                    }
                    musicPlayer.setVolume(Volume);
                }
            } else {
                TimeStop = -1000;
            }
        } else {
            back = true;
        }
    }

    public static void youDied() {
        int[][] use = CurrentMode.getCurrentMap();
        setCount++;
        one = -setCount;
        second = -setCount;

        while (second < setCount + 1) {
            if (diedY + one > -1 && diedY + one < mapSize && diedX + second > -1 && diedX + second < mapSize) {
                if (!(one == 0 && second == 0)) {
                    if (setCount % 6 == 0) {
                        use[diedY + one][diedX + second] = 10;
                    } else {
                        use[diedY + one][diedX + second] = 20;
                    }
                } else {
                    use[diedY + one][diedX + second] = 40;
                }
            }
            one++;
            if (one > setCount) {
                one = -setCount;
                second++;
            }
        }


        CurrentMode.setMap(use);

        if (setCount == 25) {
            one = 0;
            second = 0;
            setCount = 0;
            deathAnimation = false;
            CurrentMode.resetMap();
        }
    }

    public static void animationBack() throws InterruptedException {

        if (startX == 99) {
            Thread.sleep(500);
            for (int i = 0; i < mapSize; i++) {
                for (int j = 0; j < mapSize; j++) {
                    placeHolder[i][j] = Numbers.getMap(currentBefore + 1, i * mapSize + j);
                }
            }
            CurrentMode.setMap(placeHolder);
            CurrentMode.show();

            Thread.sleep(1000);
            if (CurrentMode.isMulti()) {
                Frames.removeAll();
                CurrentMode.setFrameVis();
                CurrentMode.setMap(placeHolder);
            }

            startX = rand.nextInt(24);
            startY = rand.nextInt(24);

        }
        second = startX - XMinus;
        one = startY - YMinus;
        boolean multi = CurrentMode.isMulti(currentBefore + 1);
        for (int i = 0; i < 1; ) {
            if ((one < mapSize && second < mapSize) && (one > -1 && second > -1)) {
                if (multi) {
                    for (int j = 0; j < CurrentMode.maxFrames(currentBefore + 1); j++) {
                        if (theBetterPlaceHolder[j][one][second] != 0) {
                            theBetterPlaceHolder[j][one][second] = CurrentMode.getExtraMap(currentBefore + 1, j, one * mapSize + second);
                        }
                    }
                } else {
                    if (placeHolder[one][second] != 0) {
                        placeHolder[one][second] = CurrentMode.getMap(currentBefore + 1, one * mapSize + second);
                    }
                }
            }
            second++;
            if (second > startX + XMinus) {
                one++;
                second = startX - XMinus;
                if (one > startY + YMinus) {
                    i++;
                }
            }
        }
        XMinus++;
        YMinus++;
        setCount++;
        Thread.sleep(50);

        setShowCurrentMap();

        if (setCount == 24) {
            swusch(true);
        }

    }

}
