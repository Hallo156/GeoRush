package FrameGen;

/** Trace stub: holds the array the game would draw, never opens a window. */
public class GameFrame {
    private int[][] array;
    private boolean visible = true;

    public GameFrame(int[][] array) {
        this.array = array;
    }

    public void updateArray(int[][] newArray) {
        this.array = newArray;
    }

    public int[][] getArray() {
        return array;
    }

    public void setVisible(boolean visible) {
        this.visible = visible;
    }

    public boolean isVisible() {
        return visible;
    }

    public void dispose() {
        visible = false;
    }

    public void setTitle(String title) {
    }

    public void setPlannedHeight(int stackFrames, int stackFramesWidth) {
    }

    public void setLocationS(int screenUnitX, int screenUnitY) {
    }
}
