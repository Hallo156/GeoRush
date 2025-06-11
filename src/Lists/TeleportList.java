package Lists;

import MoveAbleObject.Teleport;
import gameGen.FieldGen;

import java.util.ArrayList;

import static gameGen.OtherFunctions.setFromMulti;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class TeleportList {

    private ArrayList<Teleport> list;

    public void addItem(Teleport teleport) {
        list.add(teleport);
    }

    public void removeItem(Teleport teleport) {
        list.remove(teleport);
    }

    public TeleportList() {
        list = new ArrayList<>();
    }

    public int[] theOther(int number, int X, int Y){
        for(Teleport teleport: list){
            if(teleport.getNumber() == number && (teleport.getLocX() != X || teleport.getLocY() !=Y)){
                return new int[]{teleport.getLocX(), teleport.getLocY()};
            }
        }
        return null;
    }

    public int[] theOtherDim(int number, int X, int Y, int currentFrame){
        for(Teleport teleport: list){
            if(teleport.getNumber() == number && (teleport.getLocX() != X || teleport.getLocY() !=Y ||teleport.getCurrentFrame() != currentFrame)){
                return new int[]{teleport.getLocX(), teleport.getLocY(), teleport.getCurrentFrame()};
            }
        }
        return null;
    }

    public void generateTeleports(FieldGen FieldGen){
        for(Teleport teleport: list){
            setFromMulti(teleport.getCurrentFrame(),teleport.getLocY(), teleport.getLocX(),FieldGen, teleport.getNumber());
        }
    }

    public void removeAll(){
        while(!list.isEmpty()){
            list.remove(0);
        }
    }

}
