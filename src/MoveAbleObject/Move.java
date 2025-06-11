package MoveAbleObject;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public enum Move {
    Rain(20),
    Stop(19),
    NoHover(18),
    JustMoveDOWN(17),
    JustMoveUP(16),
    BigJump(15),
    LargeBox(14),
    MediumBox(13),
    SmallBox(12),
    UPLEFT(11),
    UPRIGHT(10),
    DOWNLEFT(9),
    DOWNRIGHT(8),
    JustMove(7),
    Hover(6),
    NextSwitch(5),
    ExactSwitch(4),
    UP(3),
    RIGHT(2),
    LEFT(1),
    DOWN(0),
    Idle(-1),
    Frozen(-2);

    public final int value;

    Move(int value) {
        this.value = value;
    }
}
