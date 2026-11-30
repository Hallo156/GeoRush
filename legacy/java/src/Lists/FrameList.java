package Lists;

import FrameGen.GameFrame;
import MoveAbleObject.Teleport;
import gameGen.FieldGen;

import java.awt.*;
import java.util.ArrayList;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class FrameList {

    private ArrayList<GameFrame> list;

    public void addItem(GameFrame gameFrame) {
        list.add(gameFrame);
    }

    public void removeItem(GameFrame gameFrame) {
        list.remove(gameFrame);
    }

    public FrameList() {
        list = new ArrayList<>();
    }

    public void removeAll(){
        while(!list.isEmpty()){
            list.get(0).dispose();
            list.remove(0);
        }
    }

    public int checkHeight(int maxMaps, Dimension[] D){
        int[] newS = new int[12];
        int heights = 1;
        for(int i = 0; i < maxMaps; i++){
            boolean newH = true;
            for(int j = 0; j <maxMaps; j++){
                if(newS[j] == D[i].height){
                    newH = false;
                    break;
                }
            }
            if(newH){
                newS[heights] = D[i].height;
                heights ++;
            }
        }
        return heights;
    }

    public int checkWidth(int maxMaps, Dimension[] D){
        int[] newS = new int[12];
        int widths = 1;
        for(int i = 0; i < maxMaps; i++){
            boolean newW = true;
            for(int j = 0; j <maxMaps; j++){
                if(newS[j] == D[i].width){
                    newW = false;
                    break;
                }
            }
            if(newW){
                newS[widths] = D[i].width;
                widths ++;
            }
        }
        return widths;
    }

    public void updateSpecific(int[][] map, int frame){
        if(!list.isEmpty()) {
            list.get(frame).updateArray(map);
        }
    }

    public void setTitles(String newTitle){
        for(Frame frame: list){
            frame.setTitle(newTitle);
        }
    }

}
