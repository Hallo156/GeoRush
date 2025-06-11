package gameGen;


import FrameGen.GameFrame;
import MoveAbleObject.Move;

import java.awt.*;

import static AnimationStuff.AnimationS.CurrentMode;
import static MoveAbleObject.Player.skipARemove;
import static MoveAbleObject.Player.special;
import static gameGen.ColorS.changeColors;
import static gameGen.Load.*;
import static gameGen.OtherFunctions.TimeStop;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class FieldGen {

    private int[][] map = new int[mapSize][mapSize];
    private final int[] saveMap;
    private GameFrame gameFrame;
    private boolean MultiLevel = false;
    private int[][] extraSaveMaps;
    private int[][][] extraMaps;
    private int maxMaps;
    private final Dimension[] frameLoc = new Dimension[24];

    public static boolean Lock1 = true;
    public static boolean Lock2 = true;
    public static boolean Lock3 = true;
    public static boolean Lock4 = true;
    public static boolean Lock5 = true;


    public FieldGen(int[] saveMap) {
        this.saveMap = saveMap;
    }

    public void setFrame(GameFrame gameFrame){
        this.gameFrame = gameFrame;
    }

    public void setMapSpecific(int Z, int Y, int X, int what){
        if(Z == -1){
            map[Y][X] = what;
        } else {
            extraMaps[Z][Y][X] = what;
        }
    }

    public int getMapSpecific(int Z, int Y, int X){
        if(Z == -1){
            return map[Y][X];
        } else {
            return extraMaps[Z][Y][X];
        }
    }

    public void setMultiLevel(int[][] extraSaveMaps) {
        MultiLevel = true;
        this.extraSaveMaps = extraSaveMaps;
        maxMaps = extraSaveMaps.length;
    }

    public boolean isMultiLevel() {
        return MultiLevel;
    }

    public int getMaxMaps() {
        return maxMaps;
    }

    public void setFrameLoc(Dimension[] frameLoc) {
        for(int i = 0; i < maxMaps; i++){
            this.frameLoc[i] = new Dimension();
        }
        for(int i = 0; i < maxMaps; i++){
            this.frameLoc[i].setSize(frameLoc[i].getSize());
        }
    }

    public Dimension getFrameLoc(int which) {
        return frameLoc[which];
    }

    public void moveActive(Move move) {
        if(TimeStop > -1000){
            TimeStop--;
        }
        Load.MoveUnits++;
        Buttons.generateButton(this);
        if(move == Move.DOWN) {
            Players.movePlayer(this);
        } else {
            Players.moveActive(this, move);
        }
        if(!skipARemove) {
            if (TimeStop < 0) {
                if (move != Move.UP) {
                    Enemies.moveEnemy(this);
                    MultiEnemies.moveMultiEnemy(this);
                    AttackBlocks.doBlocks();
                    Projectiles.doProjectiles(this);
                }
            } else {
                MultiEnemies.moveOther(this);
                AttackBlocks.doOtherBlocks();
                Projectiles.doOtherProjectiles(this);
                if(special && CurrentMode.getCurrentItem() == 3){
                    TimeStop -= 4;
                } else {
                    TimeStop -= 9;
                }
            }
            Buttons.checkToOpen(this);
            Teleports.generateTeleports(this);
            showMap();
        } else {
            cleanUp();
            Frames.removeAll();
            setGameFrameVis(true);
            skipARemove = false;
        }

    }

    public void openDoors(int key) {
        if(MultiLevel){
            for(int y = 0; y < maxMaps; y++){
                for (int i = 0; i < map.length; i++) {
                    for (int j = 0; j < map.length; j++) {
                        if (extraMaps[y][i][j] == key || extraMaps[y][i][j] == key + 30) {
                            extraMaps[y][i][j] = 0;
                        }
                    }
                }
            }
        } else {
            for (int i = 0; i < map.length; i++) {
                for (int j = 0; j < map.length; j++) {
                    if (map[i][j] == key || map[i][j] == key + 30) {
                        map[i][j] = 0;
                    }
                }
            }
        }

    }


    public void switchPlayer(int Type, boolean exact) {
        if(exact){
            Players.switchActiveNum(this, Type);
        } else {
            if(Type == 2){
                Players.switchActiveRoll(this, -1);
            } else {
                Players.switchActiveRoll(this, 1);
            }
        }
    }

    public Dimension[] getFrameLoc() {
        return frameLoc;
    }

    public int[][] getOneExtraMap(int which) {
        return extraMaps[which];
    }

    public int[][][] getExtraMaps() {
        return extraMaps;
    }

    public int[][] getMap() {
        return map;
    }

    public void switchMap(boolean empty) {

        cleanUp();

        if (empty) {
            if(!MultiLevel){
                map = new int[mapSize][mapSize];
            } else {
                extraMaps = new int[maxMaps][mapSize][mapSize];
            }

        } else {
            if(!MultiLevel) {
                map = Load.ArrayToArray(saveMap);
            } else {
                for(int i = 0; i < maxMaps; i++){
                    Load.Add1DTo3D(extraSaveMaps[i], i, extraMaps);
                }
            }
        }

    }

    private void cleanUp(){
        Players.removeAll();
        Enemies.removeAll();
        MultiEnemies.removeAll();
        Teleports.removeAll();
        Buttons.removeAll();
        Projectiles.removeAll();
        AttackBlocks.removeAll();
    }

    public void setTempMap(int[][] map) {
        if(MultiLevel && !gameFrame.isVisible()){
            for(int i = 0; i < maxMaps; i++){
                for(int j = 0; j < mapSize; j++){
                    System.arraycopy(map[j], 0, extraMaps[i][j], 0, mapSize);
                }

            }
        } else {
            this.map = map;
        }

    }

    public void setTempMap(int[][][] map) {
        if (maxMaps >= 0) System.arraycopy(map, 0, this.extraMaps, 0, maxMaps);

    }

    public void setGameFrameVis(boolean visible){
        gameFrame.setVisible(visible);
    }

    public int getSaveMapS(int pos) {
        return saveMap[pos];
    }

    public void showMap() {
        changeColors();
        if(!MultiLevel || gameFrame.isVisible()){
            gameFrame.updateArray(map);
        } else {
            for(int i = 0; i < maxMaps; i ++){
                Frames.updateSpecific(extraMaps[i],i);
            }
        }
    }

    public int getExtraSaveMapS(int frame, int pos) {
        return extraSaveMaps[frame][pos];
    }

    /*
    0 = Empty
    1 = Active Player
    2 = Inactive Player/s
    4 = Goal
    5,6,7,8,9 = Button

    ((10-29 Potential Enemy))
    10,11 = Walking Enemy
    15,16 = Flying Enemy
    20 = DeathBlock
    30-34 = Teleport
    35,36,37,38,39 = Door

    ((40-79 Potential Walls))
    40 = Wall
80-89
98 Finish
99 BlackBlock
999 PlayerTrail
1000 EnemyTrail
     */
}
