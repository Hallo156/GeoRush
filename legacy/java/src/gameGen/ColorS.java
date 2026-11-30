package gameGen;

import java.awt.*;
import java.util.Random;

import static AnimationStuff.AnimationS.CurrentMode;
import static FrameGen.RightPanel.deathsBefore;
import static MoveAbleObject.Player.special;
import static gameGen.FieldGen.*;
import static gameGen.Load.Deaths;
import static gameGen.OtherFunctions.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */


public class ColorS {

    private boolean backColor = false;
    private int highColor = 0;

    private static boolean reverse = false;
    private static int reverse2 = 5;

    static Color DarkRed, EnemyTrail, DarkerRed, HighBlue, PlayerTrail;
    static Color ET1, ET2, ET3;
    static Color DarkGreyy;
    static Color Grey1, Grey2, Grey3, Grey4, Grey5, Key1, Key2, Key3, Key4, Key5;
    static Color Portal1, Portal2, Portal3, Portal4, Portal5;
    static Color Button1, Button2, Button3, Button4, Button5, Door1, Door2, Door3, Door4, Door5;
    static Color RainBow;
    static Color RainBow2;
    static Color EndBow;

    public static Random rand = new Random();

    public static void loadColor() {
        DarkRed = new Color(125, 0, 0);
        EnemyTrail = new Color(255, 200, 200);
        ET1 = new Color(255, 200 - 50, 200 - 50);
        ET2 = new Color(255, 200 - 100, 200 - 100);
        ET3 = new Color(255, 200 - 150, 200 - 150);
        DarkerRed = new Color(75, 0, 0);
        HighBlue = new Color(50, 200, 255);
        PlayerTrail = new Color(220, 255, 255);
        DarkGreyy = new Color(30, 30, 30);
        Grey1 = new Color(50, 50, 50);
        Grey2 = new Color(75, 75, 75);
        Grey3 = new Color(100, 100, 100);
        Grey4 = new Color(125, 125, 125);
        Grey5 = new Color(150, 150, 150);
        Key1 = new Color(Grey1.getRGB());
        Key2 = new Color(Grey2.getRGB());
        Key3 = new Color(Grey3.getRGB());
        Key4 = new Color(Grey4.getRGB());
        Key5 = new Color(Grey5.getRGB());

        Door1 = new Color(0, 250, 50);
        Door2 = new Color(0, 200, 100);
        Door3 = new Color(0, 150, 150);
        Door4 = new Color(0, 100, 200);
        Door5 = new Color(0, 50, 250);
        Button1 = new Color(Door1.getRGB());
        Button2 = new Color(Door2.getRGB());
        Button3 = new Color(Door3.getRGB());
        Button4 = new Color(Door4.getRGB());
        Button5 = new Color(Door5.getRGB());
        RainBow = new Color(0, 0, 0);
        RainBow2 = new Color(RainBow.getRGB());
        EndBow = new Color(0, 0, 0);

        Portal1 = new Color(150, 0, 150);
        Portal2 = new Color(175, 50, 0);
        Portal3 = new Color(50, 0, 125);
        Portal4 = new Color(0, 125, 50);
        Portal5 = new Color(125, 75, 0);
    }

    public static void changeColors() {
        if (reverse) {
            Portal1 = Portal1.darker();
            Portal2 = Portal2.darker();
            Portal3 = Portal3.darker();
            Portal4 = Portal4.darker();
            Portal5 = Portal5.darker();
            Key1 = new Color(Grey1.getRGB());
            Key2 = new Color(Grey2.getRGB());
            Key3 = new Color(Grey3.getRGB());
            Key4 = new Color(Grey4.getRGB());
            Key5 = new Color(Grey5.getRGB());
            Button1 = new Color(Door1.getRGB());
            Button2 = new Color(Door2.getRGB());
            Button3 = new Color(Door3.getRGB());
            Button4 = new Color(Door4.getRGB());
            Button5 = new Color(Door5.getRGB());
            reverse = !reverse;
        } else {
            Portal1 = Portal1.brighter();
            Portal2 = Portal2.brighter();
            Portal3 = Portal3.brighter();
            Portal4 = Portal4.brighter();
            Portal5 = Portal5.brighter();
            Key1 = Color.WHITE;
            Key2 = Color.WHITE;
            Key3 = Color.WHITE;
            Key4 = Color.WHITE;
            Key5 = Color.WHITE;
            Button1 = Color.WHITE;
            Button2 = Color.WHITE;
            Button3 = Color.WHITE;
            Button4 = Color.WHITE;
            Button5 = Color.WHITE;
            RainBow = new Color(rand.nextInt(255), rand.nextInt(255), rand.nextInt(255));
            RainBow2 = new Color(RainBow.getRGB());
            reverse = !reverse;
        }
        int extra = reverse2 * 50;
        if (reverse2 > 0) {

            Door1 = new Color(extra, 250, 50);
            Door2 = new Color(extra, 200, 100);
            Door3 = new Color(extra, 150, 150);
            Door4 = new Color(extra, 100, 200);
            Door5 = new Color(extra, 50, 250);
            reverse2--;
        } else {
            Door1 = new Color(-extra, 250, 50);
            Door2 = new Color(-extra, 200, 100);
            Door3 = new Color(-extra, 150, 150);
            Door4 = new Color(-extra, 100, 200);
            Door5 = new Color(-extra, 50, 250);
            reverse2--;
            if (reverse2 == -5) {
                reverse2 = 5;
            }
        }

    }

    public Color getColorS(int value) {
        if (TimeStop > 1) {
            if (value > 998 && value < 1004) {
                if(special && CurrentMode.getCurrentItem() == 3) {
                    if (value == 1000) {
                        return EnemyTrail;
                    } else if (value == 1001) {
                        return ET1;
                    } else if (value == 1002) {
                        return ET2;
                    } else if (value == 1003) {
                        return ET3;
                    }
                }
                return Color.WHITE;
            }
            if(special && CurrentMode.getCurrentItem() == 3) {
                if (value == 19 || value == 20) {
                    return DarkerRed;
                } if(value > 2000 && value < 2200){
                    return Color.yellow;
                }
            }
            switch (value){
                case 0:
                    return Color.WHITE;
                case 1:
                    return HighBlue;
                case 2:
                    return Color.BLUE;
                case 85:
                    if (!Lock1) {
                        return Color.WHITE;
                    }
                case 86:
                    if (!Lock2) {
                        return Color.WHITE;
                    }
                case 87:
                    if (!Lock3) {
                        return Color.WHITE;
                    }
                case 88:
                    if (!Lock4) {
                        return Color.WHITE;
                    }
                case 89:
                    if (!Lock5) {
                        return Color.WHITE;
                    }
                case 2201:
                    return Grey5;
                case 2202:
                    return Grey1;
                default:
                    return Color.BLACK;
            }
        } else {
            if (noWall(value)) {
                if (value == 0) {
                    return Color.WHITE;
                } else if (value == 999) {
                    return PlayerTrail;
                } else if (value == 1000 && Deaths - deathsBefore > 4) {
                    return EnemyTrail;
                } else if (value == 1001) {
                    return ET1;
                } else if (value == 1002) {
                    return ET2;
                } else if (value == 1003) {
                    return ET3;
                } else if (value > 0 && value < 3) {
                    if (value == 1) {
                        return HighBlue;
                    } else {
                        return Color.BLUE;
                    }
                } else if (value == 4) {
                    return RainBow;
                } else if ((value > 4 && value < 10)) {
                    if (value == 5) {
                        return Key1;
                    } else if (value == 6) {
                        return Key2;
                    } else if (value == 7) {
                        return Key3;
                    } else if (value == 8) {
                        return Key4;
                    } else {
                        return Key5;
                    }
                } else if ((value > 9 && value < 30)) {
                    if (value == 10 || value == 11) {
                        return Color.RED;
                    } else if (value == 15 || value == 16) {
                        return DarkRed;
                    } else if (value == 20 || value == 19) {
                        return DarkerRed;
                    }
                } else if (value > 29 && value < 35) {
                    if (value == 30) {
                        return Portal1;
                    } else if (value == 31) {
                        return Portal2;
                    } else if (value == 32) {
                        return Portal3;
                    } else if (value == 33) {
                        return Portal4;
                    } else {
                        return Portal5;
                    }
                } else if (value == 98) {
                    if (highColor > 255) {
                        backColor = true;
                        highColor = 255;
                    } else if (highColor < 0) {
                        backColor = false;
                        highColor = 0;
                    }
                    EndBow = new Color(highColor, highColor, highColor);
                    if (backColor) {
                        highColor -= 10;
                    } else {
                        highColor += 10;
                    }
                    return EndBow;
                } else if (value > 79 && value < 85) {
                    if (value == 80) {
                        return Button1;
                    } else if (value == 81) {
                        return Button2;
                    } else if (value == 82) {
                        return Button3;
                    } else if (value == 83) {
                        return Button4;
                    } else {
                        return Button5;
                    }
                } else if (value > 2000 && value < 2200) {
                    return Color.YELLOW;
                } else if (value == 9999 && !TimeStopAble) {
                    return RainBow2;
                } else {
                    return Color.WHITE;
                }
            } else if (value > 34 && value < 40) {
                if (value == 35) {
                    return Grey1;
                } else if (value == 36) {
                    return Grey2;
                } else if (value == 37) {
                    return Grey3;
                } else if (value == 38) {
                    return Grey4;
                } else {
                    return Grey5;
                }
            } else if (value > 40 && value < 80) {
                if (value == 41) {
                    return Grey5;
                } else if (value == 42) {
                    return Grey1;
                } else if (value == 43) {
                    return DarkGreyy;
                } else if (value == 44) {
                    return Color.ORANGE;
                } else if (value == 45) {
                    return Color.YELLOW;
                }

                //Future Colors WIth no effect

            } else if (value > 84 && value < 90) {
                if (value == 85) {
                    if (!Lock1) {
                        return Color.WHITE;
                    } else {
                        return Door1;
                    }
                } else if (value == 86) {
                    if (!Lock2) {
                        return Color.WHITE;
                    } else {
                        return Door2;
                    }
                } else if (value == 87) {
                    if (!Lock3) {
                        return Color.WHITE;
                    } else {
                        return Door3;
                    }
                } else if (value == 88) {
                    if (!Lock4) {
                        return Color.WHITE;
                    } else {
                        return Door4;
                    }
                } else {
                    if (!Lock5) {
                        return Color.WHITE;
                    } else {
                        return Door5;
                    }
                }
            } else {
                return Color.BLACK;
            }
        }
        return Color.BLACK;
    }

}
