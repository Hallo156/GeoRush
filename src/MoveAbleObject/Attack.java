package MoveAbleObject;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public enum Attack {
    Right(2001),
    Left(2002),
    Up(2003),
    Down(2004),
    UpRight(2005),
    UpLeft(2006),
    DownRight(2007),
    DownLeft(2008),
    DownAUp(2009),
    LeftARight(2010),
    UpLeftADownLeft(2011),
    UpRightADownRight(2012),
    UpLeftALeftADownLeft(2013),
    UpRightARightADownRight(2014),
    DownLeftADownADownRight(2015),
    AllAround(2018),
    SmallBeam(2048),
    ThreeBeam(2049),
    WideBeam(2050),
    SmallBox(2051),
    MediumBox(2052),
    LargeBox(2053),
    RainDown(2054);


    public final int value;

    Attack(int value) {
        this.value = value;
    }
}
