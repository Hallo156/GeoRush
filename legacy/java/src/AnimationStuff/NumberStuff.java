package AnimationStuff;

import static AnimationStuff.AnimationS.*;
import static gameGen.Load.*;
import static gameGen.OnlyArray.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class NumberStuff {

    private static int numS = 0;

    public static int[][] setUpNum(int what) {
        String whaat = Integer.toString(what);
        int[][] b = new int[5][5 * whaat.length()];
        for (int i = 0; i < whaat.length(); i++) {
            char digit = whaat.charAt(i);
            int digitValue = Character.getNumericValue(digit);
            if (digitValue > -1 && digitValue < 10) {
                addNum(b, i, digitValue);
            }
        }
        return b;
    }

    public static void addNum(int[][] b, int currentLength, int nextNum) {

        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {
                numSelector(b, j + currentLength*5, i, nextNum);
            }
        }
    }

    public static void numberAni(int[] D1Array, int[][] D2Array) {
        int b = 0;
        for (int i = 0; i < mapSize; i++) {
            for (int j = 0; j < mapSize; j++) {
                if (i < 7) {
                    placeHolder[i][j] = D1Array[j + mapSize * i];
                } else if (i > 9 && i < 15 && j > 12 - D2Array[0].length / 2 - 1) {
                    int a = i - 10;
                    if (j > 12 + D2Array[0].length / 2 - 1) {
                        b = D2Array[0].length - 1;
                    }
                    placeHolder[i][j] = D2Array[a][b];
                    b++;
                    if (b > D2Array[0].length - 1) {
                        b = 0;
                    }
                } else if(i > 16 && i < 23 && D2Array[0].length > 24){
                    int a = i -17;
                    placeHolder[i][j] = GG[j + mapSize * a];
                }else {
                    placeHolder[i][j] = 0;
                }
                if (reverse) {
                    if (placeHolder[i][j] == 0) {
                        placeHolder[i][j] = 99;
                    } else {
                        placeHolder[i][j] = 0;
                    }
                }
            }
        }
        if (reverse) {
            reverse = false;
        } else {
            reverse = true;
        }
        CurrentMode.setMap(placeHolder);

    }

    public static void numSelector(int[][] To, int PosX, int PosY, int which) {
        if (numS == 25) {
            numS = 0;
        }
        if (which == 0) {
            To[PosY][PosX] = ZeroSmoll[numS];
        } else if (which == 1) {
            To[PosY][PosX] = OneSmoll[numS];
        } else if (which == 2) {
            To[PosY][PosX] = TwoSmoll[numS];
        } else if (which == 3) {
            To[PosY][PosX] = ThreeSmoll[numS];
        } else if (which == 4) {
            To[PosY][PosX] = FourSmoll[numS];
        } else if (which == 5) {
            To[PosY][PosX] = FiveSmoll[numS];
        } else if (which == 6) {
            To[PosY][PosX] = SixSmoll[numS];
        } else if (which == 7) {
            To[PosY][PosX] = SevenSmoll[numS];
        } else if (which == 8) {
            To[PosY][PosX] = EightSmoll[numS];
        } else {
            To[PosY][PosX] = NineSmoll[numS];
        }
        numS++;
    }
}
