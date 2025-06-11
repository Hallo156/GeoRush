package FrameGen;

import javax.imageio.ImageIO;
import javax.swing.*;
import java.awt.*;
import java.io.File;
import java.io.IOException;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class FrameGet extends JFrame {

    public FrameGet(String title, int width, int height) throws HeadlessException {
        super(title);
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setSize(width, height);
        setLayout(new BorderLayout());
        try {
            setIconImage(ImageIO.read(new File("data/img/GeoRush.png")));
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

}
