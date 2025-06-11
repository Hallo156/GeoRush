package MoveAbleObject;

import gameGen.FieldGen;

import static MoveAbleObject.Player.playerDeath;
import static gameGen.Load.Players;
import static gameGen.Load.Teleports;
import static gameGen.OtherFunctions.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class Enemy extends MoveAble {

    protected boolean right = true;
    protected boolean skip = false;

    public Enemy(int number) {
        super(number);
        if(number == 11 || number == 16){
            this.number = number - 1;
            right = false;
        }
    }

    public void setRight(boolean right) {
        this.right = right;
    }

    public void movement(FieldGen FieldGen) {
        int length = FieldGen.getMap().length;
        setFromMulti(currentFrame,locY,locX,FieldGen,getNumber());
        int X = 0;
        int Y = 0;
        if(getNumber() == 10){
            if(right){
                X = 1;
            } else {
                X = -1;
            }
        } else if(getNumber() == 15){
            if(right){
                Y = 1;
            } else {
               Y = -1;
            }
        }
        if(locX +X < 0 || locX + X > length-1){
            X = 0;
            right = !right;
        }
        if(locY +Y < 0 || locY + Y > length-1){
            Y = 0;
            right = !right;
        }
        int check = getFromMulti(currentFrame,locY+Y,locX+X,FieldGen);

        if (noObject(check) && noWall(check)) {
            setFromMulti(currentFrame,locY,locX,FieldGen,1000);
            locX += X;
            locY += Y;
            checkCol(FieldGen, check);
            if(!playerDeath){
                if(skip){
                    locX -= X;
                    locY -= Y;
                    right = !right;
                    skip = false;
                }
                setFromMulti(currentFrame,locY,locX,FieldGen,getNumber());
            }
            setTeleport(true);
        } else if(locX == 0 || locX == length-1 || locY == 0 || locY == length-1){

        } else {
            right = !right;
        }


    }

    @Override
    public void checkCol(FieldGen FieldGen, int check) {
        if(check == 1){
            PlayerDeath(locY,locX);
        } else if(check > 29 && check < 35) {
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
        } else if(check == 2) {
            if(Players.isNotGoal(locX, locY, currentFrame)){
                PlayerDeath(locY,locX);
            } else {
                skip = true;
            }
        }
    }
}
