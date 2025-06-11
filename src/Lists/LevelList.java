package Lists;

import FrameGen.GameFrame;
import MoveAbleObject.Move;
import gameGen.FieldGen;

import java.awt.*;
import java.util.ArrayList;
import java.util.List;

import static gameGen.Load.Frames;
import static gameGen.OtherFunctions.currentMulti;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class LevelList {
    private final List<FieldGen> itemListe;
    protected int currentItem = 0;

    public LevelList() {
        itemListe = new ArrayList<>();
    }

    public void addItem(FieldGen item) {
        itemListe.add(item);
    }

    public void removeItem(FieldGen item) {
        itemListe.remove(item);
    }

    public void setCurrentItem(int currentItem) {
        this.currentItem = currentItem;
    }

    public int getCurrentItem() {
        return currentItem;
    }

    public void setMap(int[][] Map) {
            itemListe.get(currentItem).setTempMap(Map);
    }

    public void setMap(int[][][] Map) {
        itemListe.get(currentItem).setTempMap(Map);
    }

    public void show() {
        itemListe.get(currentItem).showMap();
    }

    public void setFrameVis(){
        itemListe.get(currentItem).setGameFrameVis(true);
    }

    public int getMap(int MapNum, int pos) {
        return itemListe.get(MapNum).getSaveMapS(pos);
    }

    public int getExtraMap(int MapNum, int frame, int pos) {
        return itemListe.get(MapNum).getExtraSaveMapS(frame,pos);
    }

    public int[][][] getFullExtraMap() {
        return itemListe.get(currentItem).getExtraMaps();
    }

    public boolean isMulti(int mapNum){
        return itemListe.get(mapNum).isMultiLevel();
    }

    public boolean isMulti(){
        return itemListe.get(currentItem).isMultiLevel();
    }

    public int maxFrames(int mapNum){
        return itemListe.get(mapNum).getMaxMaps();
    }

    public int maxFrames(){
        return itemListe.get(currentItem).getMaxMaps();
    }

    public int[][] getCurrentMap() {
        return itemListe.get(currentItem).getMap();
    }

    public void Switch(int Type, boolean exact) {
        itemListe.get(currentItem).switchPlayer(Type, exact);
    }

    public void setUpFrame(GameFrame gameFrame) {
        for (FieldGen item : itemListe) {
            item.setFrame(gameFrame);
        }
    }

    public void afterAni(boolean before) {
        if (before) {
            for (FieldGen item : itemListe) {
                item.switchMap(true);
            }
        } else {
            if (currentMulti) {
                int sizeY = Frames.checkHeight(itemListe.get(currentItem).getMaxMaps(),itemListe.get(currentItem).getFrameLoc());
                int sizeX = Frames.checkWidth(itemListe.get(currentItem).getMaxMaps(),itemListe.get(currentItem).getFrameLoc());
                itemListe.get(currentItem).setGameFrameVis(false);
                for (int i = 0; i < itemListe.get(currentItem).getMaxMaps(); i++) {
                    Dimension FD = itemListe.get(currentItem).getFrameLoc(i);
                    GameFrame F = new GameFrame(itemListe.get(currentItem).getOneExtraMap(i));
                    F.setPlannedHeight(sizeY, sizeX);
                    F.setLocationS(FD.width,FD.height);
                    Frames.addItem(F);
                }
            } else {
                itemListe.get(currentItem).setGameFrameVis(true);
            }
            itemListe.get(currentItem).switchMap(false);
        }
    }

    public void resetMap(){
        itemListe.get(currentItem).switchMap(false);
    }

    public void move(Move move) {
        itemListe.get(currentItem).moveActive(move);
    }

    public boolean wasLast() {
        if(currentItem == itemListe.size()-1){
            return true;
        }
        return false;
    }
}
