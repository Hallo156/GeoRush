import FrameGen.FrameGet;
import FrameGen.LeftPanel;
import FrameGen.RightPanel;

import java.awt.*;
import java.awt.event.ComponentAdapter;
import java.awt.event.ComponentEvent;

import static gameGen.Load.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */


public class Main {



    public static void main(String[] args) {
        DoLoad();
        FrameGet Title = new FrameGet("GeoRush",600,400);

        leftPanel = new LeftPanel();
        rightPanel = new RightPanel();

        Title.setLayout(new BorderLayout());
        Title.add(leftPanel, BorderLayout.WEST);
        Title.add(rightPanel, BorderLayout.CENTER);

        Title.addComponentListener(new ComponentAdapter() {
            @Override
            public void componentResized(ComponentEvent e) {
                int width = Title.getWidth();
                int height = Title.getHeight();
                int fontSize = Math.max(12, height / 30);
                int leftPanelWidth = width / 4;
                leftPanel.setPreferredSize(new Dimension(leftPanelWidth, height));
                leftPanel.revalidate();
                rightPanel.sizeChange(width, height, fontSize);
            }
        });
        Title.setVisible(true);
    }
}