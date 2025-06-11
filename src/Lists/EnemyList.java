package Lists;

import MoveAbleObject.Enemy;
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

public class EnemyList {

    private ArrayList<Enemy> list;

    public void addItem(Enemy Enemy) {
        list.add(Enemy);
    }

    public void removeItem(Enemy Enemy) {
        list.remove(Enemy);
    }

    public EnemyList() {
        list = new ArrayList<>();
    }

    public void moveEnemy(FieldGen FieldGen){
        for(int i = list.size()-1; i > -1; i--){
            list.get(i).movement(FieldGen);
            if(playerDeath){
                playerDeath = false;
                break;
            }
        }
    }

    public void removeAll(){
        while(!list.isEmpty()){
            list.remove(0);
        }
    }

    public void removeSpecific(int z, int y, int x){
        for(Enemy Enemy: list){
            if(Enemy.getCurrentFrame() == z && Enemy.getLocY() == y && Enemy.getLocX() == x){
                list.remove(Enemy);
                break;
            }
        }
    }

}
