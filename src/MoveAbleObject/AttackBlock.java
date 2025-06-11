package MoveAbleObject;

import static gameGen.ColorS.rand;
import static gameGen.Load.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class AttackBlock extends MoveAble{

    private boolean RemoveNext =  false;
    private boolean reverse= false;
    private boolean immune= false;


    public AttackBlock(int number,boolean reverse,int z,int y, int x) {
        super(number);
        this.reverse = reverse;
        locX = x;
        locY = y;
        currentFrame = z;
    }

    public AttackBlock(int number,boolean reverse,int z,int y, int x,boolean immune) {
        super(number);
        this.reverse = reverse;
        locX = x;
        locY = y;
        currentFrame = z;
        this.immune = immune;
    }

    public boolean isImmune() {
        return immune;
    }

    //WARNING! MULTI NORMALLY FACES RIGHT!

    public void summonAttack(){
        int num = getNumber();

        Projectile P;
        Projectile P2;
        Projectile P3;
        Projectile P4;
        Projectile P5;
        Projectile P6;
        Projectile P7;
        Projectile P8;

        if(immune){
            //SIMPLE CANON
            if(num == Attack.Right.value){
                P = new Projectile(Move.RIGHT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                Projectiles.addItem(P);
            } else if(num == Attack.Left.value){
                P = new Projectile(Move.LEFT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                Projectiles.addItem(P);
            } else if(num == Attack.Up.value){
                P = new Projectile(Move.UP,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                Projectiles.addItem(P);
            } else if(num == Attack.Down.value){
                P = new Projectile(Move.DOWN,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                Projectiles.addItem(P);
            } else if(num == Attack.UpRight.value){
                P = new Projectile(Move.UPRIGHT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                Projectiles.addItem(P);
            } else if(num == Attack.UpLeft.value){
                P = new Projectile(Move.UPLEFT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                Projectiles.addItem(P);
            } else if(num == Attack.DownRight.value){
                P = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                Projectiles.addItem(P);
            } else if(num == Attack.DownLeft.value){
                P = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                Projectiles.addItem(P);
            }
            //ABSTRACT CANNON
            else if(num == Attack.DownAUp.value){
                P = new Projectile(Move.DOWN,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                P2 = new Projectile(Move.UP,currentFrame,locY,locX,reverse,4);
                P2.setImmune(true);
                Projectiles.addItem(P);Projectiles.addItem(P2);
            } else if(num == Attack.LeftARight.value){
                P = new Projectile(Move.LEFT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                P2 = new Projectile(Move.RIGHT,currentFrame,locY,locX,reverse,4);
                P2.setImmune(true);
                Projectiles.addItem(P);Projectiles.addItem(P2);
            } else if(num == Attack.UpLeftADownLeft.value){
                P = new Projectile(Move.UPLEFT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                P2 = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,4);
                P2.setImmune(true);
                Projectiles.addItem(P);Projectiles.addItem(P2);
            } else if(num == Attack.UpRightADownRight.value){
                P = new Projectile(Move.UPRIGHT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                P2 = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,4);
                P2.setImmune(true);
                Projectiles.addItem(P);Projectiles.addItem(P2);
            } else if(num == Attack.UpLeftALeftADownLeft.value){
                P = new Projectile(Move.UPLEFT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                P2 = new Projectile(Move.LEFT,currentFrame,locY,locX,reverse,4);
                P2.setImmune(true);
                P3 = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,4);
                P3.setImmune(true);
                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.UpRightARightADownRight.value){
                P = new Projectile(Move.UPRIGHT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                P2 = new Projectile(Move.RIGHT,currentFrame,locY,locX,reverse,4);
                P2.setImmune(true);
                P3 = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,4);
                P3.setImmune(true);
                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.DownLeftADownADownRight.value){
                P = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,4);
                P.setImmune(true);
                P2 = new Projectile(Move.DOWN,currentFrame,locY,locX,reverse,4);
                P2.setImmune(true);
                P3 = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,4);
                P3.setImmune(true);
                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.AllAround.value){
                P = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,5);
                P.setImmune(true);
                P2 = new Projectile(Move.DOWN,currentFrame,locY,locX,reverse,5);
                P2.setImmune(true);
                P3 = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,5);
                P3.setImmune(true);
                P4 = new Projectile(Move.UPLEFT,currentFrame,locY,locX,reverse,5);
                P4.setImmune(true);
                P5 = new Projectile(Move.UP,currentFrame,locY,locX,reverse,5);
                P5.setImmune(true);
                P6 = new Projectile(Move.UPRIGHT,currentFrame,locY,locX,reverse,5);
                P6.setImmune(true);
                P7 = new Projectile(Move.LEFT,currentFrame,locY,locX,reverse,5);
                P7.setImmune(true);
                P8 = new Projectile(Move.RIGHT,currentFrame,locY,locX,reverse,5);
                P8.setImmune(true);
                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
                Projectiles.addItem(P4);Projectiles.addItem(P5);Projectiles.addItem(P6);
                Projectiles.addItem(P7);Projectiles.addItem(P8);
            }
            //ABSTRACT WEAPONS
            //RAY FROM HEAVEN
            else if(num == Attack.SmallBeam.value){
                P = new Projectile(Move.DOWN,currentFrame,0,rand.nextInt(mapSize),reverse,6);
                P.setImmune(true);

                Projectiles.addItem(P);
            } else if(num == Attack.ThreeBeam.value){
                P = new Projectile(Move.DOWN,currentFrame,0,rand.nextInt(mapSize),reverse,6);
                P.setImmune(true);
                P2 = new Projectile(Move.DOWN,currentFrame,0,rand.nextInt(mapSize),reverse,6);
                P2.setImmune(true);
                P3 = new Projectile(Move.DOWN,currentFrame,0,rand.nextInt(mapSize),reverse,6);
                P3.setImmune(true);

                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.WideBeam.value){
                int rando = rand.nextInt(1,mapSize-1);
                P = new Projectile(Move.DOWN,currentFrame,0,rando,reverse,6);
                P.setImmune(true);
                P2 = new Projectile(Move.DOWN,currentFrame,0,rando-1,reverse,6);
                P2.setImmune(true);
                P3 = new Projectile(Move.DOWN,currentFrame,0,rando+1,reverse,6);
                P3.setImmune(true);

                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.SmallBox.value){
                int z = Players.getActiveLoc()[0];
                int y = Players.getActiveLoc()[1];
                int x = Players.getActiveLoc()[2];
                P = new Projectile(Move.SmallBox,z,y,x,reverse,6);
                P.setImmune(true);
                Projectiles.addItem(P);
            } else if(num == Attack.MediumBox.value){
                int z = Players.getActiveLoc()[0];
                int y = Players.getActiveLoc()[1]+ rand.nextInt(-1,2);
                int x = Players.getActiveLoc()[2]+ rand.nextInt(-1,2);
                P = new Projectile(Move.MediumBox,z,y,x,reverse,8);
                P.setImmune(true);
                Projectiles.addItem(P);
            } else if(num == Attack.LargeBox.value){
                int z = Players.getActiveLoc()[0];
                int y = Players.getActiveLoc()[1]+ rand.nextInt(-2,3);
                int x = Players.getActiveLoc()[2]+ rand.nextInt(-2,3);
                P = new Projectile(Move.LargeBox,z,y,x,reverse,10);
                P.setImmune(true);
                Projectiles.addItem(P);
            }  else if(num == Attack.RainDown.value){
                P = new Projectile(Move.Rain,currentFrame,locY,locX,reverse,10);
                P.setImmune(true);
                Projectiles.addItem(P);
            }
        } else {
            //SIMPLE CANON
            if(num == Attack.Right.value){
                P = new Projectile(Move.RIGHT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);
            } else if(num == Attack.Left.value){
                P = new Projectile(Move.LEFT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);
            } else if(num == Attack.Up.value){
                P = new Projectile(Move.UP,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);
            } else if(num == Attack.Down.value){
                P = new Projectile(Move.DOWN,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);
            } else if(num == Attack.UpRight.value){
                P = new Projectile(Move.UPRIGHT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);
            } else if(num == Attack.UpLeft.value){
                P = new Projectile(Move.UPLEFT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);
            } else if(num == Attack.DownRight.value){
                P = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);
            } else if(num == Attack.DownLeft.value){
                P = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);
            }
            //ABSTRACT CANNON
            else if(num == Attack.DownAUp.value){
                P = new Projectile(Move.DOWN,currentFrame,locY,locX,reverse,4);
                P2 = new Projectile(Move.UP,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);Projectiles.addItem(P2);
            } else if(num == Attack.LeftARight.value){
                P = new Projectile(Move.LEFT,currentFrame,locY,locX,reverse,4);
                P2 = new Projectile(Move.RIGHT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);Projectiles.addItem(P2);
            } else if(num == Attack.UpLeftADownLeft.value){
                P = new Projectile(Move.UPLEFT,currentFrame,locY,locX,reverse,4);
                P2 = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);Projectiles.addItem(P2);
            } else if(num == Attack.UpRightADownRight.value){
                P = new Projectile(Move.UPRIGHT,currentFrame,locY,locX,reverse,4);
                P2 = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);Projectiles.addItem(P2);
            } else if(num == Attack.UpLeftALeftADownLeft.value){
                P = new Projectile(Move.UPLEFT,currentFrame,locY,locX,reverse,4);
                P2 = new Projectile(Move.LEFT,currentFrame,locY,locX,reverse,4);
                P3 = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.UpRightARightADownRight.value){
                P = new Projectile(Move.UPRIGHT,currentFrame,locY,locX,reverse,4);
                P2 = new Projectile(Move.RIGHT,currentFrame,locY,locX,reverse,4);
                P3 = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.DownLeftADownADownRight.value){
                P = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,4);
                P2 = new Projectile(Move.DOWN,currentFrame,locY,locX,reverse,4);
                P3 = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,4);
                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.AllAround.value){
                P = new Projectile(Move.DOWNLEFT,currentFrame,locY,locX,reverse,5);
                P2 = new Projectile(Move.DOWN,currentFrame,locY,locX,reverse,5);
                P3 = new Projectile(Move.DOWNRIGHT,currentFrame,locY,locX,reverse,5);
                P4 = new Projectile(Move.UPLEFT,currentFrame,locY,locX,reverse,5);
                P5 = new Projectile(Move.UP,currentFrame,locY,locX,reverse,5);
                P6 = new Projectile(Move.UPRIGHT,currentFrame,locY,locX,reverse,5);
                P7 = new Projectile(Move.LEFT,currentFrame,locY,locX,reverse,5);
                P8 = new Projectile(Move.RIGHT,currentFrame,locY,locX,reverse,5);
                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
                Projectiles.addItem(P4);Projectiles.addItem(P5);Projectiles.addItem(P6);
                Projectiles.addItem(P7);Projectiles.addItem(P8);
            }
            //ABSTRACT WEAPONS
            //RAY FROM HEAVEN
            else if(num == Attack.SmallBeam.value){
                P = new Projectile(Move.DOWN,currentFrame,0,rand.nextInt(mapSize),reverse,6);

                Projectiles.addItem(P);
            } else if(num == Attack.ThreeBeam.value){
                P = new Projectile(Move.DOWN,currentFrame,0,rand.nextInt(mapSize),reverse,6);
                P2 = new Projectile(Move.DOWN,currentFrame,0,rand.nextInt(mapSize),reverse,6);
                P3 = new Projectile(Move.DOWN,currentFrame,0,rand.nextInt(mapSize),reverse,6);

                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.WideBeam.value){
                int rando = rand.nextInt(1,mapSize-1);
                P = new Projectile(Move.DOWN,currentFrame,0,rando,reverse,6);
                P2 = new Projectile(Move.DOWN,currentFrame,0,rando-1,reverse,6);
                P3 = new Projectile(Move.DOWN,currentFrame,0,rando+1,reverse,6);

                Projectiles.addItem(P);Projectiles.addItem(P2);Projectiles.addItem(P3);
            } else if(num == Attack.SmallBox.value){
                int z = Players.getActiveLoc()[0];
                int y = Players.getActiveLoc()[1];
                int x = Players.getActiveLoc()[2];
                P = new Projectile(Move.SmallBox,z,y,x,reverse,6);
                Projectiles.addItem(P);
            } else if(num == Attack.MediumBox.value){
                int z = Players.getActiveLoc()[0];
                int y = Players.getActiveLoc()[1]+ rand.nextInt(-1,2);
                int x = Players.getActiveLoc()[2]+ rand.nextInt(-1,2);
                P = new Projectile(Move.MediumBox,z,y,x,reverse,8);
                Projectiles.addItem(P);
            } else if(num == Attack.LargeBox.value){
                int z = Players.getActiveLoc()[0];
                int y = Players.getActiveLoc()[1]+ rand.nextInt(-2,3);
                int x = Players.getActiveLoc()[2]+ rand.nextInt(-2,3);
                P = new Projectile(Move.LargeBox,z,y,x,reverse,10);
                Projectiles.addItem(P);
            }  else if(num == Attack.RainDown.value){
                P = new Projectile(Move.Rain,currentFrame,locY,locX,reverse,10);
                Projectiles.addItem(P);
            }
        }



        RemoveNext = true;
    }

    public boolean isRemoveNext() {
        return RemoveNext;
    }
}
