package gameGen;

import MoveAbleObject.Move;
import MoveAbleObject.Player;

import java.io.*;

import static AnimationStuff.AnimationS.*;
import static FrameGen.RightPanel.legacy;
import static FrameGen.RightPanel.randomizeStrings;
import static MoveAbleObject.Player.*;
import static gameGen.Load.*;
import static gameGen.LoadBeforeLvL.Map;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class OtherFunctions {

    public static boolean gameRunning = false;

    public static int TimeStop = -1000;
    public static boolean TimeStopAble = false;

    public static boolean runLoop = true;
    public static boolean hover = false;
    public static boolean deathAnimation = false;
    public static int diedX;
    public static int diedY;
    public static boolean currentMulti = false;

    public static void Movement(Move move, int key) {
        if (legacy) {
            if (move == Move.UP) {
                Switch++;
            }
            if (Switch > 1) {
                if (move == Move.RIGHT) {
                    CurrentMode.Switch(2, false);
                } else if (move == Move.LEFT) {
                    CurrentMode.Switch(1, false);
                }

            } else {
                CurrentMode.move(move);
            }
        } else {
            if (move == Move.UP || move == Move.DOWN || move == Move.RIGHT || move == Move.LEFT) {
                CurrentMode.move(move);
            } else if (move == Move.ExactSwitch) {
                CurrentMode.Switch(key - 1, true);
                hover = false;
            } else if (move == Move.NextSwitch) {
                CurrentMode.Switch(key, false);
                hover = false;
            } else if (move == Move.Hover) {
                hover = !hover;
            }
        }
        String newName = "GeoRush";
        if (hover) {
            newName = "HoverRush";
        }
        if (TimeStopAble && TimeStop == -1000) {
            newName += " TIMESTOPABLE";
        } else if (TimeStopAble && TimeStop < 0) {
            newName += " " + (-TimeStop);
        } else if (TimeStop > 0) {
            newName = "TimeRush: " + TimeStop;
        }
        Frames.setTitles(newName);
        Map.setTitle(newName);
    }

    private static int frameCount;



    public static void saveArray(Object array, String filePath) {
        try (FileOutputStream fileOut = new FileOutputStream(filePath);
             ObjectOutputStream out = new ObjectOutputStream(fileOut)) {
            out.writeObject(array);
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

    public static Object loadArray(String filePath) {
        Object array = null;
        try (FileInputStream fileIn = new FileInputStream(filePath);
             ObjectInputStream in = new ObjectInputStream(fileIn)) {
            array = in.readObject();
        } catch (IOException | ClassNotFoundException e) {
            e.printStackTrace();
        }
        return array;
    }






    public static void loop() {

        while (runLoop) {
            try {

                if (animation) {
                    NextAni();
                    Thread.sleep(2);
                    CurrentMode.show();
                } else if (deathAnimation) {
                    youDied();
                    Thread.sleep(10);
                    CurrentMode.show();
                } else {
                    if (frameCount % 2 == 0) {
                        Switch = 0;
                    }
                    if (frameCount % 3 == 0) {
                        Movement(Move.DOWN, -1);
                    }
                    Thread.sleep(101);
                }
                frameCount++;
                if (frameCount == 1000) {
                    frameCount = 0;
                } if(special){
                    randomizeStrings();
                }
            } catch (InterruptedException ignored) {

            }
        }

    }

    public static boolean noWall(int check) {
        if (check > 34 && check < 80) {
            return false;
        } else if (check == 99) {
            return false;
        } else if (check > 84 && check < 90) {
            return Buttons.checkIfClosed(check);
        } else if(TimeStop > 0 && (check == 19 || check == 103)){
            return false;
        }
        return true;
    }

    public static boolean noObject(int check) {
        if ((check > 3 && check < 30) || check == 98) {
            return false;
        }
        return true;
    }

    public static boolean noPlayer(int check, int gen) {
        if (check > 0 && check < 4) {
            if(gen == 0) {
                return true;
            }
            return false;
        }
        return true;
    }

    public static boolean enemy(int check){
        if(check > 9 && check < 20){
            return true;
        }
        return false;
    }

    public static void collectable(int check, FieldGen FieldGen, Player Player) {
        if (check > 3 && check < 10) {
            if (check == 4) {
                Player.setGoal(true);
                Players.allGoal(FieldGen);
            } else {
                FieldGen.openDoors(check);
            }
        } else if(check == 9999){
            TimeStopAble = true;
        } else if(check == 98){
            Player.setGoal(true);
            Players.allGoal(FieldGen);
        }
    }

    public static int getFromMulti(int Z, int Y, int X, FieldGen FieldGen) {
        if (currentMulti) {
            return FieldGen.getMapSpecific(Z, Y, X);
        } else {
            return FieldGen.getMapSpecific(-1, Y, X);
        }
    }

    public static void setFromMulti(int Z, int Y, int X, FieldGen FieldGen, int what) {
        if (currentMulti) {
            FieldGen.setMapSpecific(Z, Y, X, what);
        } else {
            FieldGen.setMapSpecific(-1, Y, X, what);
        }
    }

    public static void PlayerDeath(int Y, int X) {
        if (TimeStop < 1) {
            playerDeath = true;
            hover = false;
            Load.Deaths++;
            deathAnimation = true;
            diedX = X;
            diedY = Y;
            Projectiles.removeAll();
            AttackBlocks.removeAll();
            if (special){
                Frames.removeAll();
                runLoop = false;
                gameRunning = false;
                deathAnimation = false;
            }
        } else {
            resetOnce = true;
        } if (special && CurrentMode.getCurrentItem() == 3){
            Frames.removeAll();
            Map.dispose();
            runLoop = false;
            gameRunning = false;
            deathAnimation = false;
            resetOnce = false;
        }
    }

    public static void PlayerFallDeath(int Y, int X) {
            playerDeath = true;
            hover = false;
            Load.Deaths++;
            deathAnimation = true;
            diedX = X;
            diedY = Y;
            Projectiles.removeAll();
            AttackBlocks.removeAll();
            if (special){
                Frames.removeAll();
                runLoop = false;
                gameRunning = false;
                deathAnimation = false;
            }
        }

    public static boolean isInMap(int x, int y) {
        if (x > -1 && x < mapSize && y > -1 && y < mapSize) {
            return true;
        }
        return false;
    }
}
