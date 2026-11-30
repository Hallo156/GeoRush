package MoveAbleObject;

import gameGen.FieldGen;

import static gameGen.OtherFunctions.currentMulti;

public abstract class MoveAble {

    protected int locX;
    protected int locY;
    protected int currentFrame;
    protected boolean teleport;
    protected int number;

    /**
     *
     * @author Hi156
     *
     * Version: 1.0
     *
     */

    public MoveAble(int number){
        this.number = number;
        if(!currentMulti){
            currentFrame = 0;
        }
    }

    public void checkCol(FieldGen FieldGen, int check){
    }

    public int getNumber() {
        return number;
    }

    public void setNumber(int number) {
        this.number = number;
    }

    public void setTeleport(boolean teleport) {
        this.teleport = teleport;
    }

    public boolean isTeleport() {
        return teleport;
    }

    public void setLocX(int locX) {
        this.locX = locX;
    }

    public void setLocY(int locY) {
        this.locY = locY;
    }

    public int getLocX() {
        return locX;
    }

    public int getLocY() {
        return locY;
    }

    public void setLocXYZ(int locX, int locY, int Z){

        this.locX = locX;
        this.locY = locY;
        currentFrame = Z;
    }

    public int getCurrentFrame() {
        return currentFrame;
    }
}
