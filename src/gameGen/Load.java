package gameGen;


import FrameGen.*;
import Thread.*;
import Lists.*;
import MoveAbleObject.*;
import MoveAbleObject.Button;

import java.awt.*;
import java.io.File;
import java.io.IOException;

import static gameGen.OnlyArray.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class Load {

    public static boolean animation = true;

    public static boolean Finish = false;
    public static int LvLClear = 0;
    public static int Deaths = 0;
    public static double MoveUnits = 0;

    static int Switch = 0;

    public static LevelList NormalLevels = new LevelList();
    public static LevelList ChallengeLevels = new LevelList();
    public static LevelList ChallengeSLevels = new LevelList();
    public static LevelList Numbers = new LevelList();

    public static PlayerList Players = new PlayerList();
    public static EnemyList Enemies = new EnemyList();
    public static MultiEnemyList MultiEnemies = new MultiEnemyList();
    public static TeleportList Teleports = new TeleportList();
    public static FrameList Frames = new FrameList();
    public static ButtonList Buttons = new ButtonList();
    public static ProjectileList Projectiles = new ProjectileList();
    public static AttackBlockList AttackBlocks = new AttackBlockList();

    public static int mapSize = 24;
    public static LeftPanel leftPanel;
    public static RightPanel rightPanel;

    public static String Music1 = "data/music/Music1.wav";
    public static String Music2 = "data/music/Music2.wav";
    public static String Music3 = "data/music/Music3.wav";
    public static String Music4 = "data/music/Music4.wav";
    public static String Music5 = "data/music/Music5.wav";
    public static String words = "";
    public static Font hisToung;

    public static MusicPlayer musicPlayer = new MusicPlayer(Music1);

    static OnlyArray OA;
    public static ColorS CS;

    public static void DoLoad() {



        musicPlayer.setVolume(50);
        musicPlayer.play();



        Dimension[] D = new Dimension[11];
        for(int i = 0; i < D.length; i++){
            D[i] = new Dimension();
        }

        OA = new OnlyArray();
        CS = new ColorS();
        OA.SavingThis();
        OA.LoadArrayAll();
        ColorS.loadColor();

        gameGen.FieldGen LoadingAni = new FieldGen(Empty);
        NormalLevels.addItem(LoadingAni);
        ChallengeSLevels.addItem(LoadingAni);
        gameGen.FieldGen ZeroS = new FieldGen(Zero);
        Numbers.addItem(ZeroS);


        gameGen.FieldGen StartS = new FieldGen(Start);
        NormalLevels.addItem(StartS);
        gameGen.FieldGen OneS = new FieldGen(One);
        Numbers.addItem(OneS);


        gameGen.FieldGen JumpMechanicS = new FieldGen(JumpMechanic);
        NormalLevels.addItem(JumpMechanicS);
        gameGen.FieldGen TwoS = new FieldGen(Two);
        Numbers.addItem(TwoS);


        gameGen.FieldGen Extra1S = new FieldGen(Zero);
        Extra1S.setMultiLevel(Extra1);
        D[0].setSize(-1,-1);
        D[1].setSize(0,-1);
        D[2].setSize(1,-1);
        D[3].setSize(-1,0);
        D[4].setSize(0,0);
        D[5].setSize(1,0);
        D[6].setSize(-1,1);
        D[7].setSize(0,1);
        D[8].setSize(1,1);
        Extra1S.setFrameLoc(D);
        ChallengeSLevels.addItem(Extra1S);

        gameGen.FieldGen Extra2S = new FieldGen(Zero);
        Extra2S.setMultiLevel(Extra2);
        D[0].setSize(-2,-2);
        D[1].setSize(-1,-1);
        D[2].setSize(0,0);
        D[3].setSize(1,1);
        D[4].setSize(2,2);
        D[5].setSize(-2,1);
        D[6].setSize(-2,2);
        D[7].setSize(-1,2);
        D[8].setSize(1,-2);
        D[9].setSize(2,-2);
        D[10].setSize(2,-1);
        Extra2S.setFrameLoc(D);
        ChallengeSLevels.addItem(Extra2S);
        try {
            String fontPath = "data/Other/his-toung.ttf";
            File fontFile = new File(fontPath);
            hisToung = Font.createFont(Font.TRUETYPE_FONT, fontFile).deriveFont(24f);
            words = "O WK WMBWYF BWEVQOLR THJK XSQOKU";
        } catch (IOException | FontFormatException e) {
            e.printStackTrace();
        }

        gameGen.FieldGen Extra3S = new FieldGen(Extra3);
        ChallengeSLevels.addItem(Extra3S);




        gameGen.FieldGen JumpHighS = new FieldGen(JumpHigh);
        NormalLevels.addItem(JumpHighS);
        gameGen.FieldGen ThreeS = new FieldGen(Three);
        Numbers.addItem(ThreeS);

        gameGen.FieldGen KeyS = new FieldGen(Key);
        NormalLevels.addItem(KeyS);
        gameGen.FieldGen FourS = new FieldGen(Four);
        Numbers.addItem(FourS);

        gameGen.FieldGen FallDeathS = new FieldGen(FallDeath);
        NormalLevels.addItem(FallDeathS);
        gameGen.FieldGen FiveS = new FieldGen(Five);
        Numbers.addItem(FiveS);

        gameGen.FieldGen DodgeKeyS = new FieldGen(DodgeKey);
        NormalLevels.addItem(DodgeKeyS);
        gameGen.FieldGen SixS = new FieldGen(Six);
        Numbers.addItem(SixS);

        gameGen.FieldGen FirstSightS = new FieldGen(FirstSight);
        NormalLevels.addItem(FirstSightS);
        gameGen.FieldGen SevenS = new FieldGen(Seven);
        Numbers.addItem(SevenS);

        gameGen.FieldGen TheKeyHeistS = new FieldGen(TheKeyHeist);
        NormalLevels.addItem(TheKeyHeistS);
        gameGen.FieldGen EightS = new FieldGen(Eight);
        Numbers.addItem(EightS);

        gameGen.FieldGen PingPongS = new FieldGen(PingPong);
        NormalLevels.addItem(PingPongS);
        gameGen.FieldGen NineS = new FieldGen(Nine);
        Numbers.addItem(NineS);

        gameGen.FieldGen TelePforterS = new FieldGen(TelePforter);
        NormalLevels.addItem(TelePforterS);
        gameGen.FieldGen TenS = new FieldGen(Ten);
        Numbers.addItem(TenS);

        gameGen.FieldGen GlidingPforterS = new FieldGen(GlidingPforter);
        NormalLevels.addItem(GlidingPforterS);
        gameGen.FieldGen ElevenS = new FieldGen(Eleven);
        Numbers.addItem(ElevenS);

        gameGen.FieldGen OurPforterS = new FieldGen(OurPforter);
        NormalLevels.addItem(OurPforterS);
        gameGen.FieldGen TwelveS = new FieldGen(Twelve);
        Numbers.addItem(TwelveS);

        gameGen.FieldGen ThereIsAnotherS = new FieldGen(ThereIsAnother);
        NormalLevels.addItem(ThereIsAnotherS);
        gameGen.FieldGen ThirteenS = new FieldGen(Thirteen);
        Numbers.addItem(ThirteenS);

        gameGen.FieldGen DownWeGoS = new FieldGen(DownWeGo);
        NormalLevels.addItem(DownWeGoS);
        gameGen.FieldGen FourteenS = new FieldGen(Fourteen);
        Numbers.addItem(FourteenS);

        gameGen.FieldGen FlyingWithFriendsS = new FieldGen(FlyingWithFriends);
        NormalLevels.addItem(FlyingWithFriendsS);
        gameGen.FieldGen FiveteenS = new FieldGen(Fifteen);
        Numbers.addItem(FiveteenS);

        gameGen.FieldGen EndOfTheBeginningS = new FieldGen(EndOfTheBeginning);
        NormalLevels.addItem(EndOfTheBeginningS);
        gameGen.FieldGen SixteenS = new FieldGen(Sixteen);
        Numbers.addItem(SixteenS);

        gameGen.FieldGen RushRushS = new FieldGen(RushRush);
        NormalLevels.addItem(RushRushS);
        gameGen.FieldGen SeventeenS = new FieldGen(Seventeen);
        Numbers.addItem(SeventeenS);

        gameGen.FieldGen TheFallS = new FieldGen(TheFall);
        NormalLevels.addItem(TheFallS);
        gameGen.FieldGen EighteenS = new FieldGen(Eighteen);
        Numbers.addItem(EighteenS);

        gameGen.FieldGen TheHeartsS = new FieldGen(TheHearts);
        NormalLevels.addItem(TheHeartsS);
        gameGen.FieldGen NineteenS = new FieldGen(Nineteen);
        Numbers.addItem(NineteenS);

        gameGen.FieldGen RunS = new FieldGen(Run);
        NormalLevels.addItem(RunS);
        gameGen.FieldGen TwentyS = new FieldGen(Twenty);
        Numbers.addItem(TwentyS);

        ChallengeLevels.addItem(LoadingAni);

        gameGen.FieldGen ButtonsAndDoorsS = new FieldGen(ButtonsAndDoors);
        ChallengeLevels.addItem(ButtonsAndDoorsS);

        gameGen.FieldGen FriendInNeedS = new FieldGen(FriendInNeed);
        ChallengeLevels.addItem(FriendInNeedS);

        gameGen.FieldGen SaviourS = new FieldGen(Saviour);
        ChallengeLevels.addItem(SaviourS);

        gameGen.FieldGen BeamingAwayS = new FieldGen(BeamingAway);
        ChallengeLevels.addItem(BeamingAwayS);

        gameGen.FieldGen OhNoRatsS = new FieldGen(OhNoRats);
        ChallengeLevels.addItem(OhNoRatsS);

        gameGen.FieldGen NowItJumpsS = new FieldGen(NowItJumps);
        ChallengeLevels.addItem(NowItJumpsS);

        gameGen.FieldGen MoreThanOneS = new FieldGen(Zero);
        MoreThanOneS.setMultiLevel(MoreThanOne);
        D[0].setSize(0,0);
        D[1].setSize(0,1);
        MoreThanOneS.setFrameLoc(D);
        ChallengeLevels.addItem(MoreThanOneS);

        gameGen.FieldGen WhatAKeyS = new FieldGen(Zero);
        WhatAKeyS.setMultiLevel(WhatAKey);
        D[0].setSize(0,0);
        D[1].setSize(1,0);
        WhatAKeyS.setFrameLoc(D);
        ChallengeLevels.addItem(WhatAKeyS);

        gameGen.FieldGen OhNoHesHotS = new FieldGen(Zero);
        OhNoHesHotS.setMultiLevel(OhNoHesHot);
        D[0].setSize(-1,0);
        D[1].setSize(0,0);
        D[2].setSize(1,0);
        OhNoHesHotS.setFrameLoc(D);
        ChallengeLevels.addItem(OhNoHesHotS);

        gameGen.FieldGen ANewHopeS = new FieldGen(ANewHope);
        ChallengeLevels.addItem(ANewHopeS);

        gameGen.FieldGen ButWhatIfNoS = new FieldGen(ButWhatIfNo);
        ChallengeLevels.addItem(ButWhatIfNoS);

        gameGen.FieldGen ThePriestsAreComingS = new FieldGen(Zero);
        ThePriestsAreComingS.setMultiLevel(ThePriestsAreComing);
        D[0].setSize(-1,1);
        D[1].setSize(0,0);
        D[2].setSize(1,1);
        ThePriestsAreComingS.setFrameLoc(D);
        ChallengeLevels.addItem(ThePriestsAreComingS);

        gameGen.FieldGen CanYouSurviveS = new FieldGen(CanYouSurvive);
        ChallengeLevels.addItem(CanYouSurviveS);

        gameGen.FieldGen NowWithThreeS = new FieldGen(Zero);
        NowWithThreeS.setMultiLevel(NowWithThree);
        D[0].setSize(0,0);
        D[1].setSize(1,0);
        NowWithThreeS.setFrameLoc(D);
        ChallengeLevels.addItem(NowWithThreeS);

        gameGen.FieldGen AndThatsItFolksS = new FieldGen(Zero);
        AndThatsItFolksS.setMultiLevel(AndThatsItFolks);
        D[0].setSize(0,0);
        D[1].setSize(0,1);
        AndThatsItFolksS.setFrameLoc(D);
        ChallengeLevels.addItem(AndThatsItFolksS);


    }

    public static int[] TwoArrayTo1DArray(int[] First, int[] Second){
        int o = 1;
        int s1 = 0;
        int s2 = 0;
        int[] s = new int[mapSize * mapSize];
        for (int i = 0; i < s.length; i++) {
            if(o<2){
                s[i] = 99;
            } else if(o < 13){
                s[i] = First[s1];
                s1++;
            } else {
                s[i] = Second[s2];
                s2++;
            }
            o++;
            if(o == 24){
                o = 0;
            }
        }

        return s;
    }

    public static void Add1DTo3D(int[] From, int where, int[][][] to){
        int o = 0;
        for (int i = 0; i < mapSize; i++) {
            for (int j = 0; j < mapSize; j++) {
                if(From[o] != 0 && From[o] != 40) {
                    whatIsIt(From[o],j,i,where);
                }
                to[where][i][j] = From[o];
                o++;
            }
        }
    }

    public static int[][] ArrayToArray(int[] From) {
        int o = 0;
        int[][] s = new int[mapSize][mapSize];
        for (int i = 0; i < s.length; i++) {
            for (int j = 0; j < s.length; j++) {
                if(From[o] != 0 && From[o] != 40) {
                    whatIsIt(From[o],j,i,-1);
                }
                s[i][j] = From[o];
                o++;
            }
        }

        return s;


    }

    public static void whatIsIt(int what, int X, int Y, int Z){
        if(what < -1) {
            MultiEnemy ME = new MultiEnemy(what);
            ME.setLocXYZ(X, Y, Z);
            MultiEnemies.addItem(ME);
        } else {
            switch (what) {
                case 1:
                    Player P = new Player(true, what);
                    P.setLocXYZ(X, Y, Z);
                    Players.addItem(P);
                    break;
                case 2:
                    Player P2 = new Player(false, what);
                    P2.setLocXYZ(X, Y, Z);
                    Players.addItem(P2);
                    break;
                case 10, 15:
                    Enemy E = new Enemy(what);
                    E.setLocXYZ(X, Y, Z);
                    Enemies.addItem(E);
                    break;
                case 11, 16:
                    Enemy E2 = new Enemy(what);
                    E2.setLocXYZ(X, Y, Z);
                    E2.setRight(false);
                    Enemies.addItem(E2);
                    break;
                case 30, 31, 32, 33, 34:
                    Teleport T = new Teleport(what);
                    T.setLocXYZ(X, Y, Z);
                    Teleports.addItem(T);
                    break;
                case 80, 81, 82, 83, 84, 85, 86, 87, 88, 89:
                    Button B = new Button(what);
                    B.setLocXYZ(X, Y, Z);
                    Buttons.addItem(B);
                    break;
                default:

                    break;
            }
        }
    }

    public static int[][][][] mirror4DArray(int[][][][] array) {
        int d1 = array.length;

        int[][][][] mirroredArray = new int[d1][][][];

        for (int i = 0; i < d1; i++) {
            int d2 = array[i].length;
            mirroredArray[i] = new int[d2][][];

            for (int j = 0; j < d2; j++) {
                int d3 = array[i][j].length;
                mirroredArray[i][j] = new int[d3][];

                for (int k = 0; k < d3; k++) {
                    int d4 = array[i][j][k].length;
                    mirroredArray[i][j][k] = new int[d4];

                    for (int l = 0; l < d4; l++) {
                        mirroredArray[i][j][k][l] = array[i][j][k][d4 - 1 - l];
                    }
                }
            }
        }
        return mirroredArray;
    }

}
