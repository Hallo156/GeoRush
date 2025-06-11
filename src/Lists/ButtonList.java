package Lists;

import MoveAbleObject.Button;
import gameGen.FieldGen;

import java.util.ArrayList;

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

public class ButtonList {

    private boolean Lock11 = true;
    private boolean Lock22 = true;
    private boolean Lock33 = true;
    private boolean Lock44 = true;
    private boolean Lock55 = true;

    private ArrayList<Button> list;

    public void addItem(Button Button) {
        list.add(Button);
    }

    public void removeItem(Button Button) {
        list.remove(Button);
    }

    public ButtonList() {
        list = new ArrayList<>();
    }

    public void generateButton(FieldGen FieldGen) {
        for (Button Button : list) {
            int num = Button.getNumber();
            if(num > 79 && num < 85) {
                setFromMulti(Button.getCurrentFrame(), Button.getLocY(), Button.getLocX(), FieldGen, num);
            } else if(num == 85 && Lock1){
                setFromMulti(Button.getCurrentFrame(), Button.getLocY(), Button.getLocX(), FieldGen, num);
            } else if(num == 86 && Lock2){
                setFromMulti(Button.getCurrentFrame(), Button.getLocY(), Button.getLocX(), FieldGen, num);
            } else if(num == 87 && Lock3){
                setFromMulti(Button.getCurrentFrame(), Button.getLocY(), Button.getLocX(), FieldGen, num);
            } else if(num == 88 && Lock4){
                setFromMulti(Button.getCurrentFrame(), Button.getLocY(), Button.getLocX(), FieldGen, num);
            } else if(num == 89 && Lock5){
                setFromMulti(Button.getCurrentFrame(), Button.getLocY(), Button.getLocX(), FieldGen, num);
            }
        }
    }

    public boolean checkIfClosed(int which) {
        if (85 == which && Lock1) {
            return false;
        } else if (86 == which && Lock2) {
            return false;
        } else if (87 == which && Lock3) {
            return false;
        } else if (88 == which && Lock4) {
            return false;
        } else if (89 == which && Lock5) {
            return false;
        }

        return true;
    }

    public void checkToOpen(FieldGen FieldGen) {
        for (Button Button : list) {
            int num = Button.getNumber();
            if (num < 85) {
                int check = getFromMulti(Button.getCurrentFrame(), Button.getLocY(), Button.getLocX(), FieldGen);
                if (check != 0 && check != num) {
                    if (num == 80) {
                        Lock1 = false;
                        Lock11 = false;
                    } else if (num == 81) {
                        Lock2 = false;
                        Lock22 = false;
                    } else if (num == 82) {
                        Lock3 = false;
                        Lock33 = false;
                    } else if (num == 83) {
                        Lock4 = false;
                        Lock44 = false;
                    } else if (num == 84) {
                        Lock5 = false;
                        Lock55 = false;
                    }
                } else {
                    if (num == 80) {
                        Lock1 = true;
                    } else if (num == 81) {
                        Lock2 = true;
                    } else if (num == 82) {
                        Lock3 = true;
                    } else if (num == 83) {
                        Lock4 = true;
                    } else if (num == 84) {
                        Lock5 = true;
                    }
                    if((num == 80 && Lock11) ||(num == 81 && Lock22) ||(num == 82 && Lock33) ||(num == 83 && Lock44) ||(num == 84 && Lock55)){

                    } else {
                        for (Button button : list) {
                            if (button.getNumber() == check + 5) {
                                int Check = getFromMulti(button.getCurrentFrame(), button.getLocY(), button.getLocX(), FieldGen);
                                if (Check == 1 || Check == 2) {
                                    PlayerDeath(button.getLocY(), button.getLocX());
                                } else if (Check > 9 && Check < 20) {
                                    Enemies.removeSpecific(button.getCurrentFrame(), button.getLocY(), button.getLocX());
                                } else if (Check != 0 && Check != button.getNumber() && Check != 999 && Check != 1000) {
                                    list.remove(button);
                                    return;
                                }
                            }
                        }
                        if (num == 80) {
                            Lock11 = true;
                        } else if (num == 81) {
                            Lock22 = true;
                        } else if (num == 82) {
                            Lock33 = true;
                        } else if (num == 83) {
                            Lock44 = true;
                        } else if (num == 84) {
                            Lock55 = true;
                        }
                    }
                }
            }
        }
    }


    public void removeAll() {
        while (!list.isEmpty()) {
            list.remove(0);
        }
    }

}
