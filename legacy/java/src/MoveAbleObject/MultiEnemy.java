package MoveAbleObject;

import gameGen.FieldGen;

import java.util.Random;

import static gameGen.FieldGen.*;
import static gameGen.Load.*;
import static gameGen.OnlyArray.*;
import static gameGen.OtherFunctions.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class MultiEnemy extends MoveAble {

    private int[][][][] sprite;
    private int whichSprite;
    private int whichMovement;
    private int animationType = 0;
    private Move[][] Movements;
    private boolean right;
    private int spriteWidth;
    private int spriteHeight;
    private boolean canFly;
    private boolean inJump = false;
    private int shutDownNum = -1;
    private boolean[] destroy;
    private boolean immune = false;

    public MultiEnemy(int number) {
        super(number);
        setUpSprite();
    }

    //Movements which are not Frozen should be as many as sprites are existent for an animation
    // Frozen shouldn't be the last number.

    private void setUpSprite() {
        if (getNumber() == Multi.Test.value) {
            this.sprite = MultiTest;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            shutDownNum = 1;
            right = true;
            canFly = false;
            Movements = new Move[][]{{Move.Idle, Move.Idle,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen, Move.Idle},
                    {Move.Idle,Move.Frozen,Move.Frozen,Move.Idle,Move.Frozen,Move.Frozen,Move.Idle,Move.Idle,Move.Idle},
                    {Move.Idle,Move.Frozen,Move.Frozen,Move.Idle,Move.Frozen,Move.Frozen,Move.Idle,Move.Idle,Move.Idle}};
            destroy = new boolean[]{false,false,false};
        } else if(getNumber() == Multi.Vulcan.value){
            this.sprite = Vulcan;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = false;
            Movements = new Move[][]{{Move.Frozen,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle, Move.Frozen,
                    Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle}};
            destroy = new boolean[]{false};
        } else if(getNumber() == Multi.ShooterLeft.value){
            this.sprite = ShooterLeft;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = false;
            Movements = new Move[][]{{Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,Move.Frozen,Move.Frozen,Move.Idle,Move.Idle}};
            destroy = new boolean[]{false};
        } else if(getNumber() == Multi.ShooterRight.value){
            this.sprite = ShooterRight;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = false;
            Movements = new Move[][]{{Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,Move.Frozen,Move.Frozen,Move.Idle,Move.Idle}};
            destroy = new boolean[]{false};
        } else if(getNumber() == Multi.Ratata.value){
            this.sprite = Ratata;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = false;
            Movements = new Move[][]{{Move.Idle,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.JustMove}};
            destroy = new boolean[]{false};
        } else if(getNumber() == Multi.JumpBot.value){
            this.sprite = JumpBot;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            shutDownNum = 2;
            right = true;
            canFly = false;
            Movements = new Move[][]{{Move.Frozen,Move.Idle,Move.Frozen,Move.LEFT,Move.Frozen,Move.Idle,Move.Frozen,Move.RIGHT},
                    {Move.Frozen,Move.Idle,Move.Frozen,Move.Frozen,Move.BigJump,Move.Frozen,Move.Frozen,Move.Frozen,Move.DOWN,Move.Frozen,Move.Idle}};
            destroy = new boolean[]{false,false};
        } else if(getNumber() == Multi.DarkPriest.value){
            this.sprite = DarkPriest;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = true;
            Movements = new Move[][]{{Move.Frozen,Move.Frozen,Move.DOWN,Move.Frozen,Move.Frozen,Move.UP,Move.Frozen,Move.Frozen,Move.Idle},
                    {Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle},
                    {Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,Move.Idle,Move.Frozen,Move.Frozen,Move.Idle}};
            destroy = new boolean[]{false,false,false};
        } else if(getNumber() == Multi.GiantSkull.value){
            this.sprite = GiantSkull;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = false;
            Movements = new Move[][]{{Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,Move.Frozen,Move.Frozen,
                    Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,Move.Frozen,Move.Frozen,Move.Idle,Move.Frozen,Move.Frozen,Move.Idle}};
            destroy = new boolean[]{false};
        } else if(getNumber() == Multi.HappySun.value){
            this.sprite = HappySun;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = true;
            Movements = new Move[][]{{Move.JustMoveUP,Move.JustMoveDOWN,Move.JustMoveUP,Move.JustMoveDOWN,Move.JustMoveUP,Move.JustMoveDOWN,Move.JustMoveUP,Move.JustMoveDOWN},
                    {Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle},
                    {Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle}};
            destroy = new boolean[]{false,false,false};
        } else if(getNumber() == Multi.AntiAir.value){
            this.sprite = AntiAir;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = false;
            Movements = new Move[][]{{Move.Idle,Move.NoHover},
                    {Move.Idle}};
            destroy = new boolean[]{false,false};
        } else if(getNumber() == Multi.TheMachine.value){
            this.sprite = TheMachine;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = true;
            Movements = new Move[][]{{Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,
            Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,
            Move.Idle,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,Move.Idle,
            Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,Move.Idle,Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,Move.Idle,Move.Frozen,Move.Frozen,Move.Frozen,Move.Frozen,Move.Idle,
            Move.Idle,Move.Frozen,Move.Frozen,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Idle,Move.Frozen,Move.Frozen,Move.Idle,
            Move.Stop}};
            destroy = new boolean[]{false};
        } else if(getNumber() == Multi.Eye.value){
            this.sprite = Eye;
            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = true;
            Movements = new Move[][]{{Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle}};
            destroy = new boolean[]{false};
        } else if(getNumber() == Multi.EyeR.value){
            this.sprite = mirror4DArray(Eye);

            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = true;
            Movements = new Move[][]{{Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle}};
            destroy = new boolean[]{false};
        } else if(getNumber() == Multi.Nail.value){
            this.sprite = Nail;

            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = true;
            Movements = new Move[][]{{Move.Idle},
                    {Move.Idle,Move.Idle},
                    {Move.Idle,Move.Idle},
                    {Move.Idle,Move.Idle},
                    {Move.Idle,Move.Idle}};
            destroy = new boolean[]{false,false,false,false,false};
        } else if(getNumber() == Multi.TheOuter.value){
            this.sprite = TheOuter;

            spriteHeight = sprite[0][0].length;
            spriteWidth = sprite[0][0][0].length;

            right = true;
            canFly = true;
            immune = true;
            Movements = new Move[][]{{Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,Move.Frozen,Move.Idle,
                    Move.Frozen,Move.Idle,Move.Frozen,Move.Stop}};
            destroy = new boolean[]{true};
        }
    }

    private void generateSprite(FieldGen FieldGen) {
        int startX;
        int startY;
        if(spriteWidth > 1){
            startX = locX - spriteWidth / 2;
        } else {
            startX = locX;
        }
        if(spriteHeight > 1){
            startY = locY - spriteHeight / 2;
        } else {
            startY = locY;
        }
        for (int i = 0; i < spriteHeight; i++) {
            for (int j = 0; j < spriteWidth; j++) {
                int what = sprite[animationType][whichSprite][i][j];
                int x = startX + j;
                int y = startY + i;
                if(what != -1){
                    if(what < 2200) {
                        checkCol(x, y, currentFrame, FieldGen);
                        if(what > 2000 && what < 2200){
                            AttackBlock AT;
                            if(immune){
                                AT = new AttackBlock(what, !right, currentFrame, y, x, true);
                            } else {
                                AT = new AttackBlock(what, !right, currentFrame, y, x);
                            }
                            AttackBlocks.addItem(AT);

                        }
                        setFromMulti(currentFrame,y,x,FieldGen,what);
                    } else {
                        int check = getFromMulti(currentFrame,y,x,FieldGen);
                        if(check == 0 || check > 4){
                            setFromMulti(currentFrame,y,x,FieldGen,what);
                        }
                    }

                }
            }
        }
    }

    private void removeSprite(FieldGen FieldGen) {
        int startX;
        int startY;
        if(spriteWidth > 1){
            startX = locX - spriteWidth / 2;
        } else {
            startX = locX;
        }
        if(spriteHeight > 1){
            startY = locY - spriteHeight / 2;
        } else {
            startY = locY;
        }


        for (int i = 0; i < spriteHeight; i++) {
            for (int j = 0; j < spriteWidth; j++) {
                int what = sprite[animationType][whichSprite][i][j];
                int x = startX + j;
                int y = startY + i;
                if(what != -1){
                    int check = getFromMulti(currentFrame,y,x,FieldGen);
                    if(check != 1 && check != 2){
                        setFromMulti(currentFrame,y,x,FieldGen,0);
                    }

                }
            }
        }
    }

    public void doSprite(FieldGen FieldGen) {
        if(isOnline()) {
            Move Movement = Movements[animationType][whichMovement];
            if (Movement != Move.Frozen && Movement != Move.Stop) {
                removeSprite(FieldGen);
                if (!canFly && !inJump) {
                    moveSprite(FieldGen, Move.DOWN);
                } else {
                    inJump = false;
                }
                if(Movement == Move.BigJump){
                    moveSprite(FieldGen, Move.UP);
                    moveSprite(FieldGen, Move.UP);
                    moveSprite(FieldGen, Move.UP);
                } else {
                    moveSprite(FieldGen, Movement);
                }
                if (Movement == Move.UP) {
                    inJump = true;
                }
                whichSprite++;
                whichMovement++;
                if (whichSprite == sprite[animationType].length) {
                    Random random = new Random();
                    int next = 0;
                    int rand = random.nextInt(4);
                    if (rand == 3) {
                        next = random.nextInt(sprite.length);
                    }

                    if(Movement == Move.NoHover){
                        if(!hover){
                            next = 0;
                        } else {
                            next = 1;
                        }
                    }

                    whichSprite = 0;
                    whichMovement = 0;
                    if (next != animationType) {
                        switchAnimation(FieldGen, next);
                    }
                }
                generateSprite(FieldGen);
            } else {
                removeSprite(FieldGen);
                if (!canFly && !inJump) {
                    moveSprite(FieldGen, Move.DOWN);
                } else {
                    inJump = false;
                }
                if(Movement != Move.Stop) {
                    whichMovement++;
                }
                generateSprite(FieldGen);
            }
        }
    }

    private boolean isOnline() {
        if(shutDownNum == 1 && !Lock1){
            return false;
        } else if(shutDownNum == 2 && !Lock2){
            return false;
        } else if(shutDownNum == 3 && !Lock3){
            return false;
        } else if(shutDownNum == 4 && !Lock4){
            return false;
        } else if(shutDownNum == 5 && !Lock5){
            return false;
        }
        return true;
    }

    public boolean isImmune() {
        return immune;
    }

    private void moveSprite(FieldGen FieldGen, Move Movement) {
        if (Movement != Move.Idle) {
            int startX;
            int startY;
            if(spriteWidth > 1){
                startX = locX - spriteWidth / 2;
            } else {
                startX = locX;
            }
            if(spriteHeight > 1){
                startY = locY - spriteHeight / 2;
            } else {
                startY = locY;
            }
            int endWidth = spriteWidth - 1;
            int endHeight = spriteHeight - 1;
            int x = 0;
            int y = 0;
            if (Movement == Move.DOWN) {
                y = 1;
            } else if (Movement == Move.JustMove) {
                if (right) {
                    x = 1;
                } else {
                    x = -1;
                }
            } else if (Movement == Move.JustMoveUP) {
                if (right) {
                    x = 1;
                    y = -1;
                } else {
                    x = -1;
                    y = -1;
                }
            } else if (Movement == Move.JustMoveDOWN) {
                if (right) {
                    x = 1;
                    y = 1;
                } else {
                    x = -1;
                    y = 1;
                }
            } else if (Movement == Move.UP) {
                y = -1;
            } else if (Movement == Move.RIGHT) {
                x = 1;
            } else if (Movement == Move.LEFT) {
                x = -1;
            }
            if (startX + x > -1 && startX + endWidth + x < mapSize && startY + y > -1 && startY + endHeight + y < mapSize) {
                boolean move = true;
                int check;
                if (x != 0) {
                    for (int i = 0; i < spriteHeight; i++) {
                        if (x == -1) {
                            check = getFromMulti(currentFrame,startY+i,startX+x,FieldGen);
                        } else {
                            check = getFromMulti(currentFrame,startY+i,startX+x+endWidth,FieldGen);
                        }
                        if(move){
                            move = moveThrough(check);
                        }
                    }
                } else if (y != 0) {
                    for (int i = 0; i < spriteWidth; i++) {
                        if (y == -1) {
                            check = getFromMulti(currentFrame,startY+y,startX+i,FieldGen);
                        } else {
                            check = getFromMulti(currentFrame,startY+y+endHeight,startX+i,FieldGen);
                        }
                        if(move){
                            move = moveThrough(check);
                        }
                    }
                }
                if (move) {
                    locX += x;
                    locY += y;
                } else if (y == 0) {
                    right = !right;
                    sprite = mirror4DArray(sprite);
                }

            } else if (startX + x == -1 || startX + endWidth + x == mapSize) {
                right = !right;
                sprite = mirror4DArray(sprite);
            }


        }
    }

    private void checkCol(int x, int y, int z, FieldGen FieldGen) {
        int check = getFromMulti(z,y,x,FieldGen);
        if (check > 0 && check < 4) {
            PlayerDeath(y,x);
        } else if(check > 9 && check < 20){
            Enemies.removeSpecific(z, y, x);
        }
    }

    private void switchAnimation(FieldGen FieldGen, int newAnimation) {
        int newHeight = sprite[newAnimation][0].length;
        int newWidth = sprite[newAnimation][0][0].length;

        int startX;
        int startY;
        if(newWidth > 1){
            startX = locX - newWidth / 2;
        } else {
            startX = locX;
        }
        if(newHeight > 1){
            startY = locY - newHeight / 2;
        } else {
            startY = locY;
        }

        if(startX > 0 && startX + newWidth < mapSize+1 && startY > 0 && startY + newHeight < mapSize+1){
            if(destroy[newAnimation]){
                spriteHeight = newHeight;
                spriteWidth = newWidth;
                animationType = newAnimation;
                whichSprite = 0;
                whichMovement = 0;
            } else {
                int[][] checkThis;
                if(currentMulti) {
                    checkThis = FieldGen.getExtraMaps()[currentFrame];
                } else {
                    checkThis = FieldGen.getMap();
                }
                boolean move = true;
                for(int i = 0; i < newHeight; i++){
                    for(int j = 0; j < newWidth; j++){
                        int check = checkThis[startY+i][startX+j];
                        if(move){
                            move = moveThrough(check);
                        }
                    }
                }
                if(move){
                    spriteHeight = newHeight;
                    spriteWidth = newWidth;
                    animationType = newAnimation;
                    whichSprite = 0;
                    whichMovement = 0;
                }
            }
        }
    }


    private boolean moveThrough(int check){
        return (noObject(check) && noWall(check)) || check == 19 || check == 20;
    }


}
