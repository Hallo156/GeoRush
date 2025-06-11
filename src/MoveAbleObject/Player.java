package MoveAbleObject;

import gameGen.FieldGen;
import static AnimationStuff.AnimationS.restart;
import static gameGen.Load.*;
import static gameGen.OtherFunctions.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class Player extends MoveAble{

    public static boolean playerDeath = false;
    public static boolean resetOnce = false;
    public static boolean special = false;
    public static boolean skipARemove = false;
    public static boolean SKey = false;
    protected boolean goal = false;
    protected boolean active;
    protected boolean inJump = false;
    protected int jumpCount;

    public Player(boolean active, int number) {
        super(number);
        this.active = active;

    }

    public boolean isInJump() {
        return inJump;
    }

    public void setInJump(boolean inJump) {
        this.inJump = inJump;
    }

    public boolean isActive() {
        return active;
    }

    public boolean isGoal() {
        return goal;
    }

    public void setGoal(boolean goal) {
        this.goal = goal;
    }

    public void setActive(boolean active) {
        this.active = active;
    }

    public void movement(FieldGen FieldGen, Move move){
        int currentFill = getFromMulti(currentFrame,locY,locX,FieldGen);
        if(currentFill == 20 || currentFill == 19 || (currentFill > 2000 && currentFill < 2200) || (currentFill > 39 && currentFill < 80)){
            PlayerDeath(locY,locX);
        }
        setFromMulti(currentFrame,locY,locX,FieldGen,getNumber());
        int X = 0;
        int Y = 0;
        if(move == Move.UP && jumpCount < 1 && isInJump()){
            jumpCount = -1;
        } else if((!hover && (move == Move.DOWN && jumpCount==0) || (getNumber() == 2 && (move == Move.DOWN && jumpCount==0)))){
                Y = 1;
        } else if(move == Move.LEFT){
            X = -1;
        } else if(move == Move.RIGHT){
            X = 1;
        } else if(move == Move.UP && !isInJump()){
                setInJump(true);
                jumpCount = 3;
        } else if(jumpCount>0){
            jumpCount --;
            Y = -1;
        } else if(jumpCount < 0){
            jumpCount ++;
        }
        if(isInMap(locX +X, locY + Y)) {
            int check = getFromMulti(currentFrame,locY+Y,locX+X,FieldGen);
            if (noWall(check) && ((getNumber() == 1 && check != 2) || (check != 1 && check != 2 && getNumber() == 2))) {
                setFromMulti(currentFrame,locY,locX,FieldGen,999);
                locX += X;
                locY += Y;
                checkCol(FieldGen, check);
                if(resetOnce){
                    resetOnce = false;
                    locX -= X;
                    locY -= Y;
                    if(move == Move.DOWN){
                        setInJump(false);
                    }
                }
                if(!playerDeath) {
                    setFromMulti(currentFrame,locY,locX,FieldGen,getNumber());
                }
            } else if(move == Move.DOWN){
                setInJump(false);
            }
        }

    }

    @Override
    public void checkCol(FieldGen FieldGen, int check) {
        if(check != 0) {
            if ((check > 9 && check < 21)) {
                if(!goal) {
                    PlayerDeath(locY,locX);
                } else {
                    locY--;
                }
            } else if (check > 29 && check < 35) {
                if(currentMulti){
                    int[] a = Teleports.theOtherDim(check, locX,locY,currentFrame);
                    locX = a[0];
                    locY = a[1];
                    currentFrame = a[2];
                } else {
                    int[] a = Teleports.theOther(check, locX,locY);
                    locX = a[0];
                    locY = a[1];
                }
            } else if(check > 2000 && check < 2200){
                PlayerDeath(locY,locX);
            } else if (check == 660 || (check == 661 && SKey)){
                SKey = false;
                if(special){
                    animation = true;
                } else {
                    special = true;
                    restart();
                    playerDeath = true;
                    skipARemove = true;
                    musicPlayer.stop();
                }
            } if (check == 662){
                SKey = true;
            }
            collectable(check,FieldGen, this);

        } else if(locY == FieldGen.getMap().length-1){
            PlayerFallDeath(locY,locX);
        }



    }
}
