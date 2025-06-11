package Lists;

import MoveAbleObject.MultiEnemy;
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

public class MultiEnemyList {

    private ArrayList<MultiEnemy> list;

    public void addItem(MultiEnemy MultiEnemy) {
        list.add(MultiEnemy);
    }

    public void removeItem(MultiEnemy MultiEnemy) {
        list.remove(MultiEnemy);
    }

    public MultiEnemyList() {
        list = new ArrayList<>();
    }

    public void moveMultiEnemy(FieldGen FieldGen){
        for(int i = list.size()-1; i > -1; i--){
            if(!list.get(i).isImmune()) {
                list.get(i).doSprite(FieldGen);
                if (playerDeath) {
                    playerDeath = false;
                    break;
                }
            }
        }
    }

    public void moveOther(FieldGen FieldGen){
        for(int i = list.size()-1; i > -1; i--){
            if(list.get(i).isImmune()) {
                list.get(i).doSprite(FieldGen);
                if (playerDeath) {
                    playerDeath = false;
                    break;
                }
            }
        }
    }

    public void removeAll(){
        while(!list.isEmpty()){
            list.remove(0);
        }
    }

}
