package Lists;

import MoveAbleObject.Projectile;
import gameGen.FieldGen;

import java.util.ArrayList;

import static MoveAbleObject.Player.playerDeath;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class ProjectileList {


    private ArrayList<Projectile> list;

    public void addItem(Projectile Projectile) {
        list.add(Projectile);
    }

    public void removeItem(Projectile Projectile) {
        list.remove(Projectile);
    }

    public ProjectileList() {
        list = new ArrayList<>();
    }


    public void removeAll() {
        while (!list.isEmpty()) {
            list.remove(0);
        }
    }

    private void checkIfRemoved(){
        for(int i = list.size()-1; i > -1; i--){
            if(list.get(i).isRemoveNext()){
                list.remove(i);
            }
        }
    }

    private void move(FieldGen FieldGen){
        for(int i = list.size()-1; i > -1; i--){
            list.get(i).reMove(FieldGen);
            if(playerDeath){
                break;
            }
        }
        for(int i = list.size()-1; i > -1; i--){
            list.get(i).move(FieldGen);
            if(playerDeath){
                break;
            }
        }
    }

    private void moveOther(FieldGen FieldGen){
        for(int i = list.size()-1; i > -1; i--){
            if(list.get(i).isImmune()) {
                list.get(i).reMove(FieldGen);
                if (playerDeath) {
                    break;
                }
            }
        }
        for(int i = list.size()-1; i > -1; i--){
            if(list.get(i).isImmune()) {
                list.get(i).move(FieldGen);
                if (playerDeath) {
                    break;
                }
            }
        }
    }

    public void doProjectiles(FieldGen FieldGen){
        move(FieldGen);
        checkIfRemoved();
    }

    public void doOtherProjectiles(FieldGen FieldGen){
        moveOther(FieldGen);
        checkIfRemoved();
    }

}
