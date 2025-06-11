package Thread;

import javax.sound.sampled.*;
import java.io.File;
import java.io.IOException;

public class MusicPlayer {

    private static final int SKIP_SECONDS = 1;
    private Clip clip;
    private long clipLength;
    private long currentFrame;

    /**
     *
     * @author Hi156
     *
     * Version: 1.0
     *
     */

    public MusicPlayer(String filename) {
        this.currentFrame = 0;
        initialize(filename);
    }

    public void switchMusic(String filename){
        stop();
        this.currentFrame = 0;
        initialize(filename);
        play();
    }

    private void initialize(String filename) {
        try {
            File audioFile = new File(filename);
            AudioInputStream audioInputStream = AudioSystem.getAudioInputStream(audioFile);
            AudioFormat format = audioInputStream.getFormat();
            DataLine.Info info = new DataLine.Info(Clip.class, format);

            if (!AudioSystem.isLineSupported(info)) {
                System.err.println("Unsupported audio format: " + format);
                return;
            }

            clip = (Clip) AudioSystem.getLine(info);
            clip.open(audioInputStream);
            audioInputStream.close();

        } catch (UnsupportedAudioFileException | IOException | LineUnavailableException e) {
            e.printStackTrace();
        }
    }

    public void play() {
        if (clip != null) {
            clip.setMicrosecondPosition(currentFrame);
            clip.start();
            clip.loop(Clip.LOOP_CONTINUOUSLY);
        }
    }

    public void setVolume(float otherVolume) {
        float volume = otherVolume/ 100;
        if(volume == 1){
            volume = 0.99f;
        } else if(volume == 0){
            volume = 0.01f;
        }
        if (volume < 0.0f || volume > 1.0f) {
            throw new IllegalArgumentException("Volume not valid: " + volume);
        }
        FloatControl gainControl = (FloatControl) clip.getControl(FloatControl.Type.MASTER_GAIN);
        float dB = (float) (Math.log(volume) / Math.log(10.0) * 20.0);
        gainControl.setValue(dB);
    }

    public void skipForward() {
        if (clip != null) {
            long skip = SKIP_SECONDS * 1000000;
            long newPosition = clip.getMicrosecondPosition() + skip;
            if (newPosition >= clipLength) {
                newPosition = clipLength - 1;
            }
            currentFrame = newPosition;
            clip.setMicrosecondPosition(currentFrame);
        }
    }

    public void stop() {
        if (clip != null) {
            clip.stop();
        }
    }
}
