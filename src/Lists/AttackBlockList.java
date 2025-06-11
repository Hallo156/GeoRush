package Lists;

import MoveAbleObject.AttackBlock;
import MoveAbleObject.Button;
import MoveAbleObject.Projectile;
import gameGen.FieldGen;

import java.util.ArrayList;

import static MoveAbleObject.Player.playerDeath;
import static gameGen.FieldGen.*;
import static gameGen.Load.Enemies;
import static gameGen.OtherFunctions.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class AttackBlockList {

    private ArrayList<AttackBlock> list;

    public void addItem(AttackBlock AttackBlock) {
        list.add(AttackBlock);
    }

    public void removeItem(AttackBlock AttackBlock) {
        list.remove(AttackBlock);
    }

    public AttackBlockList() {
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

    private void summon(){
        for(AttackBlock AttackBlock: list){
            AttackBlock.summonAttack();
        }
    }

    private void summonOther(){
        for(AttackBlock AttackBlock: list){
            if(AttackBlock.isImmune()) {
                AttackBlock.summonAttack();
            }
        }
    }

    public void doBlocks(){
        summon();
        checkIfRemoved();
    }

    public void doOtherBlocks(){
        summonOther();
        checkIfRemoved();
    }

}
