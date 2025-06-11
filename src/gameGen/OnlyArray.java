package gameGen;

import MoveAbleObject.Multi;

import static gameGen.OtherFunctions.loadArray;
import static gameGen.OtherFunctions.saveArray;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class OnlyArray {

    static int[] Empty,Start,JumpMechanic,JumpHigh,Key,FallDeath,DodgeKey,FirstSight,TheKeyHeist,PingPong,TelePforter,GlidingPforter,OurPforter,
            ThereIsAnother,DownWeGo,FlyingWithFriends,EndOfTheBeginning,RushRush,TheFall,TheHearts,Run;

    static int[] ButtonsAndDoors,FriendInNeed,Saviour,BeamingAway,OhNoRats,NowItJumps,ANewHope,ButWhatIfNo,CanYouSurvive,Extra3;

    static int[][] MoreThanOne,WhatAKey,OhNoHesHot,Extra1,Extra2,ThePriestsAreComing,NowWithThree,AndThatsItFolks;

    public static int[][][][] Vulcan,ShooterLeft,ShooterRight,Ratata,JumpBot,DarkPriest,GiantSkull,HappySun,AntiAir,TheMachine,Eye,Nail,TheOuter;

    public static int[] Win,Death,LvL,GG;
    public static int[] ZeroSmoll,OneSmoll,TwoSmoll,ThreeSmoll,FourSmoll,FiveSmoll,SixSmoll,SevenSmoll,EightSmoll,NineSmoll;
    static int[] ZeroSolo,OneSolo,TwoSolo,ThreeSolo,FourSolo,FiveSolo,SixSolo,SevenSolo,EightSolo,NineSolo;
    static int[] Zero,One,Two,Three,Four,Five,Six,Seven,Eight,Nine,Ten,Eleven,Twelve,Thirteen,Fourteen,Fifteen,Sixteen,Seventeen,Eighteen,Nineteen,Twenty;
    public static int[][] DeathsA,LvLsA;
    public static int[][][][] MultiTest;

    public static String[] NamesNormal = {"Null", "Start","JumpMechanic","JumpHigh","Key","FallDeath","DodgeKey","FirstSight","TheKeyHeist","PingPong","TelePforter","GlidingPforter","OurPforter",
            "ThereIsAnother","DownWeGo","FlyingWithFriends","EndOfTheBeginning","RushRush","TheFall","TheHearts","Run"};

    public static String[] NamesChallenge = {"Null","ButtonsAndDoors","FriendInNeed","Saviour","BeamingAway","OhNoRats","NowItJumps","MoreThanOne","WhatAKey","OhNoHesHot","ANewHope","ButWhatIfNo",
            "ThePriestsAreComing","CanYouSurvive","NowWithThree","AndThatsItFolks"};


    public void LoadArrayAll() {

        //Levels

        ButtonsAndDoors = (int[]) loadArray("data/Level/ButtonsAndDoors.ser");
        FriendInNeed = (int[]) loadArray("data/Level/FriendInNeed.ser");
        Saviour = (int[]) loadArray("data/Level/Saviour.ser");
        BeamingAway = (int[]) loadArray("data/Level/BeamingAway.ser");
        OhNoRats = (int[]) loadArray("data/Level/OhNoRats.ser");
        NowItJumps = (int[]) loadArray("data/Level/NowItJumps.ser");
        ANewHope = (int[]) loadArray("data/Level/ANewHope.ser");
        MoreThanOne = (int[][]) loadArray("data/Level/MoreThanOne.ser");
        WhatAKey = (int[][]) loadArray("data/Level/WhatAKey.ser");
        OhNoHesHot = (int[][]) loadArray("data/Level/OhNoHesHot.ser");
        ButWhatIfNo = (int[]) loadArray("data/Level/ButWhatIfNo.ser");
        CanYouSurvive = (int[]) loadArray("data/Level/CanYouSurvive.ser");
        ThePriestsAreComing = (int[][]) loadArray("data/Level/ThePriestsAreComing.ser");
        NowWithThree = (int[][]) loadArray("data/Level/NowWithThree.ser");
        AndThatsItFolks = (int[][]) loadArray("data/Level/AndThatsItFolks.ser");
        Extra1 = (int[][]) loadArray("data/Level/Extra1.ser");
        Extra2 = (int[][]) loadArray("data/Level/Extra2.ser");
        Extra3 = (int[]) loadArray("data/Level/Extra3.ser");
        Empty = (int[]) loadArray("data/Level/Empty.ser");
        Start = (int[]) loadArray("data/Level/Start.ser");
        JumpMechanic = (int[]) loadArray("data/Level/JumpMechanic.ser");
        JumpHigh = (int[]) loadArray("data/Level/JumpHigh.ser");
        Key = (int[]) loadArray("data/Level/Key.ser");
        FallDeath = (int[]) loadArray("data/Level/FallDeath.ser");
        DodgeKey = (int[]) loadArray("data/Level/DodgeKey.ser");
        FirstSight = (int[]) loadArray("data/Level/FirstSight.ser");
        TheKeyHeist = (int[]) loadArray("data/Level/TheKeyHeist.ser");
        PingPong = (int[]) loadArray("data/Level/PingPong.ser");
        TelePforter = (int[]) loadArray("data/Level/TelePforter.ser");
        GlidingPforter = (int[]) loadArray("data/Level/GlidingPforter.ser");
        OurPforter = (int[]) loadArray("data/Level/OurPforter.ser");
        ThereIsAnother = (int[]) loadArray("data/Level/ThereIsAnother.ser");
        DownWeGo = (int[]) loadArray("data/Level/DownWeGo.ser");
        FlyingWithFriends = (int[]) loadArray("data/Level/FlyingWithFriends.ser");
        EndOfTheBeginning = (int[]) loadArray("data/Level/EndOfTheBeginning.ser");
        RushRush = (int[]) loadArray("data/Level/RushRush.ser");
        TheFall = (int[]) loadArray("data/Level/TheFall.ser");
        TheHearts = (int[]) loadArray("data/Level/TheHearts.ser");
        Run = (int[]) loadArray("data/Level/Run.ser");

        //Multi

        Vulcan = (int[][][][]) loadArray("data/Multi/Vulcan.ser");
        ShooterLeft = (int[][][][]) loadArray("data/Multi/ShooterLeft.ser");
        ShooterRight = (int[][][][]) loadArray("data/Multi/ShooterRight.ser");
        Ratata = (int[][][][]) loadArray("data/Multi/Ratata.ser");
        JumpBot = (int[][][][]) loadArray("data/Multi/JumpBot.ser");
        DarkPriest = (int[][][][]) loadArray("data/Multi/DarkPriest.ser");
        GiantSkull = (int[][][][]) loadArray("data/Multi/GiantSkull.ser");
        HappySun = (int[][][][]) loadArray("data/Multi/HappySun.ser");
        AntiAir = (int[][][][]) loadArray("data/Multi/AntiAir.ser");
        TheMachine = (int[][][][]) loadArray("data/Multi/TheMachine.ser");
        Eye = (int[][][][]) loadArray("data/Multi/Eye.ser");
        Nail = (int[][][][]) loadArray("data/Multi/Nail.ser");
        TheOuter = (int[][][][]) loadArray("data/Multi/TheOuter.ser");
        MultiTest = (int[][][][]) loadArray("data/Other/MultiTest.ser");

        //Numbers

        Win = (int[]) loadArray("data/Other/Win.ser");
        Death = (int[]) loadArray("data/Other/Death.ser");
        LvL = (int[]) loadArray("data/Other/LvL.ser");
        GG = (int[]) loadArray("data/Other/GG.ser");
        ZeroSmoll = (int[]) loadArray("data/Other/ZeroSmoll.ser");
        OneSmoll = (int[]) loadArray("data/Other/OneSmoll.ser");
        TwoSmoll = (int[]) loadArray("data/Other/TwoSmoll.ser");
        ThreeSmoll = (int[]) loadArray("data/Other/ThreeSmoll.ser");
        FourSmoll = (int[]) loadArray("data/Other/FourSmoll.ser");
        FiveSmoll = (int[]) loadArray("data/Other/FiveSmoll.ser");
        FiveSmoll = (int[]) loadArray("data/Other/FiveSmoll.ser");
        SixSmoll = (int[]) loadArray("data/Other/SixSmoll.ser");
        SevenSmoll = (int[]) loadArray("data/Other/SevenSmoll.ser");
        EightSmoll = (int[]) loadArray("data/Other/EightSmoll.ser");
        NineSmoll = (int[]) loadArray("data/Other/NineSmoll.ser");
        ZeroSolo = (int[]) loadArray("data/Other/ZeroSolo.ser");
        OneSolo = (int[]) loadArray("data/Other/OneSolo.ser");
        TwoSolo = (int[]) loadArray("data/Other/TwoSolo.ser");
        ThreeSolo = (int[]) loadArray("data/Other/ThreeSolo.ser");
        FourSolo = (int[]) loadArray("data/Other/FourSolo.ser");
        FiveSolo = (int[]) loadArray("data/Other/FiveSolo.ser");
        SixSolo = (int[]) loadArray("data/Other/SixSolo.ser");
        SevenSolo = (int[]) loadArray("data/Other/SevenSolo.ser");
        EightSolo = (int[]) loadArray("data/Other/EightSolo.ser");
        NineSolo = (int[]) loadArray("data/Other/NineSolo.ser");


        Zero = Load.TwoArrayTo1DArray(ZeroSolo, ZeroSolo);
        One = Load.TwoArrayTo1DArray(ZeroSolo, OneSolo);
        Two = Load.TwoArrayTo1DArray(ZeroSolo, TwoSolo);
        Three = Load.TwoArrayTo1DArray(ZeroSolo, ThreeSolo);
        Four = Load.TwoArrayTo1DArray(ZeroSolo, FourSolo);
        Five = Load.TwoArrayTo1DArray(ZeroSolo, FiveSolo);
        Six = Load.TwoArrayTo1DArray(ZeroSolo, SixSolo);
        Seven = Load.TwoArrayTo1DArray(ZeroSolo, SevenSolo);
        Eight = Load.TwoArrayTo1DArray(ZeroSolo, EightSolo);
        Nine = Load.TwoArrayTo1DArray(ZeroSolo, NineSolo);
        Ten = Load.TwoArrayTo1DArray(OneSolo, ZeroSolo);

        Eleven = Load.TwoArrayTo1DArray(OneSolo, OneSolo);
        Twelve = Load.TwoArrayTo1DArray(OneSolo, TwoSolo);
        Thirteen = Load.TwoArrayTo1DArray(OneSolo, ThreeSolo);
        Fourteen = Load.TwoArrayTo1DArray(OneSolo, FourSolo);
        Fifteen = Load.TwoArrayTo1DArray(OneSolo, FiveSolo);
        Sixteen = Load.TwoArrayTo1DArray(OneSolo, SixSolo);
        Seventeen = Load.TwoArrayTo1DArray(OneSolo, SevenSolo);
        Eighteen = Load.TwoArrayTo1DArray(OneSolo, EightSolo);
        Nineteen = Load.TwoArrayTo1DArray(OneSolo, NineSolo);
        Twenty = Load.TwoArrayTo1DArray(TwoSolo, ZeroSolo);
    }
    public void SavingThis(){

        //saveArray(ThePriestsAreComing, "output/ThePriestsAreComing.ser");
    }
}
