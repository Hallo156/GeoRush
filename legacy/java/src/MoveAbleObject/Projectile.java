package MoveAbleObject;

import gameGen.FieldGen;

import static MoveAbleObject.Player.playerDeath;
import static gameGen.Load.*;
import static gameGen.Load.Teleports;
import static gameGen.OtherFunctions.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class Projectile extends MoveAble {

    private boolean removeNext = false;
    private final Move attackType;
    private final int startX;
    private final int startY;
    private final int startZ;
    private int generationIn;
    private final boolean reverse;
    private boolean immune = false;

    public Projectile(Move attackType, int z, int y, int x, boolean reverse, int howLong) {
        super(20);
        this.attackType = attackType;
        startX = x;
        startY = y;
        startZ = z;
        generationIn = howLong;
        this.reverse = reverse;
    }

    public void setImmune(boolean immune) {
        this.immune = immune;
    }

    public boolean isImmune() {
        return immune;
    }

    public boolean isRemoveNext() {
        return removeNext;
    }

    public void reMove(FieldGen FieldGen) {
        if (attackType == Move.DOWN) {
            removeLine(0, 1, FieldGen);
        } else if (attackType == Move.LEFT) {
            removeLine(-1, 0, FieldGen);
        } else if (attackType == Move.RIGHT) {
            removeLine(1, 0, FieldGen);
        } else if (attackType == Move.UP) {
            removeLine(0, -1, FieldGen);
        } else if (attackType == Move.DOWNRIGHT) {
            removeLine(1, 1, FieldGen);
        } else if (attackType == Move.DOWNLEFT) {
            removeLine(-1, 1, FieldGen);
        } else if (attackType == Move.UPRIGHT) {
            removeLine(1, -1, FieldGen);
        } else if (attackType == Move.UPLEFT) {
            removeLine(-1, -1, FieldGen);
        } else if (attackType == Move.SmallBox) {
            removeBox(1, FieldGen);
        } else if (attackType == Move.MediumBox) {
            removeBox(2, FieldGen);
        } else if (attackType == Move.LargeBox) {
            removeBox(3, FieldGen);
        }
    }

    public void move(FieldGen FieldGen) {
        if (attackType == Move.DOWN) {
            checkMoveLine(0, 1, FieldGen);
        } else if (attackType == Move.LEFT) {
            checkMoveLine(-1, 0, FieldGen);
        } else if (attackType == Move.RIGHT) {
            checkMoveLine(1, 0, FieldGen);
        } else if (attackType == Move.UP) {
            checkMoveLine(0, -1, FieldGen);
        } else if (attackType == Move.DOWNRIGHT) {
            checkMoveLine(1, 1, FieldGen);
        } else if (attackType == Move.DOWNLEFT) {
            checkMoveLine(-1, 1, FieldGen);
        } else if (attackType == Move.UPRIGHT) {
            checkMoveLine(1, -1, FieldGen);
        } else if (attackType == Move.UPLEFT) {
            checkMoveLine(-1, -1, FieldGen);
        } else if (attackType == Move.SmallBox) {
            checkMoveBox(1, FieldGen);
        } else if (attackType == Move.MediumBox) {
            checkMoveBox(2, FieldGen);
        } else if (attackType == Move.LargeBox) {
            checkMoveBox(3, FieldGen);
        }  else if (attackType == Move.Rain) {
            checkNext(FieldGen);
        }
        generationIn--;
        if (generationIn == -2) {
            removeNext = true;
        }
    }

    public void checkNext(FieldGen FieldGen){
        if(generationIn == 10) {
            currentFrame = startZ;
            locY = startY;
            locX = startX;
        }
        generationIn = 0;
        int check = getFromMulti(currentFrame,locY,locX,FieldGen);
        if(check == 19){
            setFromMulti(currentFrame,locY,locX,FieldGen,0);
        }
        locY ++;
        if(isInMap(locX,locY)) {
            check = getFromMulti(currentFrame, locY, locX, FieldGen);
            if (noWall(check) && noObject(check)) {
                if (!noPlayer(check, 1)) {
                    if (Players.isNotGoal(locX, locY, currentFrame)) {
                        PlayerDeath(locY, locX);
                    }
                } else if (check > 29 && check < 35) {
                    if (currentMulti) {
                        int[] a = Teleports.theOtherDim(check, locX, locY, currentFrame);
                        locX = a[0];
                        locY = a[1];
                        currentFrame = a[2];
                    } else {
                        int[] a = Teleports.theOther(check, locX, locY);
                        locX = a[0];
                        locY = a[1];
                    }
                }
                setFromMulti(currentFrame, locY, locX, FieldGen, 19);
            } else {
                removeNext = true;
            }
        } else {
            removeNext = true;
        }

    }

    public void checkMoveLine(int x, int y, FieldGen FieldGen) {
        boolean noDestination = true;
        if (reverse) {
            x = -x;
            y = -y;
        }
        int check = getFromMulti(startZ,startY,startX, FieldGen);
        if(noObject(check) && noWall(check) && noPlayer(check, generationIn)){
            setUpLocation(startZ,startY,startX, FieldGen, check);
        }

        int newX = startX + x;
        int newY = startY + y;
        int newZ = startZ;
        while (noDestination) {
            if(playerDeath){
                break;
            }
            if (isInMap(newX, newY)) {
                check = getFromMulti(newZ, newY, newX, FieldGen);
                if (check > 29 && check < 35) {
                    if (currentMulti) {
                        int[] a = Teleports.theOtherDim(check, newX, newY, newZ);
                        newX = a[0];
                        newY = a[1];
                        newZ = a[2];
                    } else {
                        int[] a = Teleports.theOther(check, newX, newY);
                        newX = a[0];
                        newY = a[1];
                    }
                }
                if (noWall(check)) {
                    if ((noObject(check) && check != 20 && noPlayer(check, generationIn)) || ((check == 20 || check == 19) && generationIn == -1) || (enemy(check) && generationIn == 0)) {
                        setUpLocation(newZ, newY, newX, FieldGen, check);
                    }
                    newX += x;
                    newY += y;
                } else {
                    noDestination = false;
                }
            } else {
                noDestination = false;
            }
        }
    }

    public void checkMoveBox(int radAround, FieldGen FieldGen) {
        int newX;
        int newY;
        int newZ = startZ;
        for (int i = -radAround; i < radAround + 1; i++) {
            for (int j = -radAround; j < radAround + 1; j++) {
                if(playerDeath){
                    break;
                }
                newX = startX + j;
                newY = startY + i;
                if (isInMap(newX, newY)) {
                    int check = getFromMulti(newZ, newY, newX, FieldGen);
                    if ((noWall(check) && noObject(check) && noPlayer(check, generationIn)) || enemy(check)) {
                        setUpLocation(newZ, newY, newX, FieldGen, check);
                    } else if ((check == 20 || check == 19) && generationIn == -1) {
                        setUpLocation(newZ, newY, newX, FieldGen, check);
                    }
                }
            }
        }
    }

    private void setUpLocation(int z, int y, int x, FieldGen FieldGen, int check) {
        if (generationIn == 0) {
            if (check == 1) {
                PlayerDeath(y, x);
            } else if (check == 2) {
                if (Players.isNotGoal(x, y, z)) {
                    PlayerDeath(y, x);
                }
            } else if (check > 9 && check < 19) {
                Enemies.removeSpecific(z, y, x);
                setFromMulti(z, y, x, FieldGen, 19);
            } else {
                setFromMulti(z, y, x, FieldGen, 19);
            }
        } else if (generationIn == 1 || generationIn == 2 && check != 19) {
            setFromMulti(z, y, x, FieldGen, 1003);
        } else if (generationIn == 3 || generationIn == 4 && check != 1003 && check != 19) {
            setFromMulti(z, y, x, FieldGen, 1002);
        } else if (generationIn == 5 || generationIn == 6 && !(check > 1001 && check < 1004) && check != 19) {
            setFromMulti(z, y, x, FieldGen, 1001);
        } else if (generationIn > 6 && !(check > 1000 && check < 1004) && check != 19) {
            setFromMulti(z, y, x, FieldGen, 1000);
        }
    }

    private void setUpCutOff(int z, int y, int x, FieldGen FieldGen, int check, int cutOff) {
        if (check == 1000 && cutOff < 7) {
            setFromMulti(z, y, x, FieldGen, 0);
        } else if (check == 1001 && cutOff < 5) {
            setFromMulti(z, y, x, FieldGen, 0);
        } else if (check == 1002 && cutOff < 3) {
            setFromMulti(z, y, x, FieldGen, 0);
        } else if (check == 1003 && cutOff < 1) {
            setFromMulti(z, y, x, FieldGen, 0);
        } else if (check == 19 && cutOff < 1) {
            setFromMulti(z, y, x, FieldGen, 0);
        }
    }

    private void removeLine(int x, int y, FieldGen FieldGen){
        boolean noDestination = true;
        if (reverse) {
            x = -x;
            y = -y;
        }
        int check = getFromMulti(startZ,startY,startX, FieldGen);
        if(noWall(check)){
            if ((noObject(check) && check != 20 && noPlayer(check, generationIn)) || ((check == 20 || check == 19) && generationIn == -1) || (enemy(check) && generationIn == 0)) {
                if(enemy(check) && generationIn == 0){
                    Enemies.removeSpecific(startZ,startY,startX);
                }
                setFromMulti(startZ,startY,startX, FieldGen,0);
            }
        }
        int newX = startX + x;
        int newY = startY + y;
        int newZ = startZ;
        int cutOff = 99;
        while (noDestination) {
            if (isInMap(newX, newY)) {
                check = getFromMulti(newZ, newY, newX, FieldGen);
                if (check > 29 && check < 35) {
                    if (currentMulti) {
                        int[] a = Teleports.theOtherDim(check, newX, newY, newZ);
                        newX = a[0];
                        newY = a[1];
                        newZ = a[2];
                    } else {
                        int[] a = Teleports.theOther(check, newX, newY);
                        newX = a[0];
                        newY = a[1];
                    }
                }
                if (noWall(check) && cutOff == 99) {
                    if((check == 1 || check == 2) && generationIn == 0){
                        PlayerDeath(newY,newX);
                        playerDeath = true;
                    }
                    if ((noObject(check) && check != 20 && noPlayer(check, generationIn)) || ((check == 20 || check == 19) && generationIn == -1) || (enemy(check) && generationIn == 0)) {
                        if(enemy(check) && generationIn == 0){
                            Enemies.removeSpecific(newZ,newY,newX);
                        }
                        setFromMulti(newZ,newY,newX,FieldGen, 0);
                    }
                    newX += x;
                    newY += y;
                } else {
                    cutOff = generationIn;
                    setUpCutOff(newZ, newY, newX, FieldGen, check, cutOff);
                    newX += x;
                    newY += y;
                }
            } else {
                noDestination = false;
            }
        }
    }

    public void removeBox(int radAround, FieldGen FieldGen) {
        int newX;
        int newY;
        int newZ = startZ;
        for (int i = -radAround; i < radAround + 1; i++) {
            for (int j = -radAround; j < radAround + 1; j++) {
                newX = startX + j;
                newY = startY + i;
                if (isInMap(newX, newY)) {
                    int check = getFromMulti(newZ, newY, newX, FieldGen);
                    if((check == 1 || check == 2) && generationIn == 0){
                        PlayerDeath(newY,newX);
                        playerDeath = true;
                    }
                    if ((noWall(check) && noObject(check) && noPlayer(check, 1)) || enemy(check)) {
                        setFromMulti(newZ, newY, newX, FieldGen, 0);
                    } else if(generationIn == -1){
                        if(check == 19 || check == 20){
                            setFromMulti(newZ, newY, newX, FieldGen, 0);
                        }
                    }
                }
            }
        }
    }

}
