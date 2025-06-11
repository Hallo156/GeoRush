package Lists;

import MoveAbleObject.Move;
import MoveAbleObject.Player;
import gameGen.FieldGen;

import java.util.ArrayList;

import static AnimationStuff.AnimationS.CurrentMode;
import static MoveAbleObject.Player.playerDeath;
import static gameGen.Load.*;
import static gameGen.OtherFunctions.setFromMulti;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class PlayerList {

    private ArrayList<Player> list;
    private boolean goalReached = false;

    public void addItem(Player player) {
        list.add(player);
    }

    public void removeItem(Player player) {
        list.remove(player);
    }

    public PlayerList() {
        list = new ArrayList<>();
    }

    public int[] getActiveLoc(){
        int[] s = new int[0];
        for(Player player:list){
            if(player.getNumber() == 1){
                s = new int[]{player.getCurrentFrame(), player.getLocY(), player.getLocX()};
            }
        }
        return s;
    }

    public void moveActive(FieldGen FieldGen, Move move) {
        for (Player player : list) {
            if (player.isActive() && !goalReached) {
                player.movement(FieldGen, move);
            } else {
                setFromMulti(player.getCurrentFrame(), player.getLocY(), player.getLocX(), FieldGen,2);
            }
            if (playerDeath) {
                playerDeath = false;
                break;
            }
        }
        goalReached = false;
    }

    public void movePlayer(FieldGen FieldGen) {
        for (Player player : list) {
            player.movement(FieldGen, Move.DOWN);
            if (playerDeath) {
                playerDeath = false;
                break;
            }
        }
    }

    public boolean isNotGoal(int X, int Y, int z) {
        for (Player player : list) {
            if (player.isGoal() && player.getLocX() == X && player.getLocY() == Y && player.getCurrentFrame() == z) {
                return false;
            }
        }
        return true;
    }

    public void switchActiveRoll(FieldGen FieldGen, int way) {
        int current = 0;
        for (int i = 0; i < list.size(); i++) {
            if (list.get(i).isActive()) {
                current = i;
                Player Play = list.get(current);
                Play.setActive(false);
                Play.setNumber(2);
                setFromMulti(Play.getCurrentFrame(), Play.getLocY(), Play.getLocX(), FieldGen, Play.getNumber());
                break;
            }
        }
        boolean switching = true;
        while (switching) {
            if (current + way < 0) {
                current = list.size() - 1;
            } else if (current + way > list.size() - 1) {
                current = 0;
            } else {
                current += way;
            }
            Player Play = list.get(current);
            if (!Play.isGoal()) {
                Play.setActive(true);
                Play.setNumber(1);
                setFromMulti(Play.getCurrentFrame(), Play.getLocY(), Play.getLocX(), FieldGen, Play.getNumber());
                switching = false;
            }
        }
    }

    public void switchActiveNum(FieldGen FieldGen, int which) {
        if (which < list.size() && !list.get(which).isGoal()) {
            for (Player player : list) {
                if (player.isActive()) {
                    player.setActive(false);
                    player.setNumber(2);
                    setFromMulti(player.getCurrentFrame(), player.getLocY(), player.getLocX(), FieldGen, player.getNumber());
                }
            }
            Player Play = list.get(which);
            list.get(which).setActive(true);
            list.get(which).setNumber(1);
            setFromMulti(Play.getCurrentFrame(), Play.getLocY(), Play.getLocX(), FieldGen, Play.getNumber());
        }
    }

    public void allGoal(FieldGen FieldGen) {
        boolean isTrue = true;
        for (Player player : list) {
            if (!player.isGoal()) {
                isTrue = false;
                switchActiveRoll(FieldGen, 1);
                goalReached = true;
                break;
            }
        }
        animation = isTrue;
        if (isTrue) {
            LvLClear++;
            rightPanel.levelClearedMessage();
            if(CurrentMode.wasLast()){
                Finish = true;
                rightPanel.levelClearedMessage();
            }
        }

    }

    public void removeAll() {
        while (!list.isEmpty()) {
            list.remove(0);
        }
    }
}
