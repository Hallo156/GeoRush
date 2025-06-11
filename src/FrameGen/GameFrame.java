package FrameGen;


import MoveAbleObject.Move;

import javax.imageio.ImageIO;
import javax.swing.*;
import java.awt.*;
import java.awt.event.*;
import java.io.File;
import java.io.IOException;

import static AnimationStuff.AnimationS.CurrentMode;
import static FrameGen.RightPanel.*;
import static gameGen.Load.*;
import static gameGen.OtherFunctions.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class GameFrame extends JFrame {
    private int[][] array;
    private final JPanel panel;
    private int sizeN;
    private int sizeX;
    private int sizeY;
    private int stackFrames = 1;
    private int stackFramesWidth = 1;
    private final int heightDif;
    private final int widthDif;
    Dimension screenSize = Toolkit.getDefaultToolkit().getScreenSize();

    public GameFrame(int[][] array) {

        setSize(100,100);
        this.array = array;

        setDefaultCloseOperation(JFrame.DISPOSE_ON_CLOSE);

        addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e) {
                if(challenge) {
                    Frames.removeAll();
                }
                runLoop = false;
                gameRunning = false;
                CurrentMode.setCurrentItem(0);
                Numbers.setCurrentItem(0);
                try {
                    Game.join();
                } catch (InterruptedException ex) {
                    throw new RuntimeException(ex);
                }
            }
        });

        try {
            setIconImage(ImageIO.read(new File("data/img/GeoRush.png")));
        } catch (IOException e) {
            e.printStackTrace();
        }

        panel = new JPanel() {
            @Override
            protected void paintComponent(Graphics g) {
                super.paintComponent(g);
                drawArray(g);
            }
        };

        add(panel);

        addKeyListener(new KeyAdapter() {
            @Override
            public void keyPressed(KeyEvent e) {
                if (!animation && !legacy && !deathAnimation) {

                    if (e.getKeyCode() == KeyEvent.VK_1) {
                        Movement(Move.ExactSwitch, 1);
                    } else if (e.getKeyCode() == KeyEvent.VK_2) {
                        Movement(Move.ExactSwitch, 2);
                    } else if (e.getKeyCode() == KeyEvent.VK_3) {
                        Movement(Move.ExactSwitch, 3);
                    } else if (e.getKeyCode() == KeyEvent.VK_4) {
                        Movement(Move.ExactSwitch, 4);
                    } else if (e.getKeyCode() == KeyEvent.VK_5) {
                        Movement(Move.ExactSwitch, 5);
                    } else if (e.getKeyCode() == KeyEvent.VK_6) {
                        Movement(Move.ExactSwitch, 6);
                    } else if (e.getKeyCode() == KeyEvent.VK_7) {
                        Movement(Move.ExactSwitch, 7);
                    } else if (e.getKeyCode() == KeyEvent.VK_8) {
                        Movement(Move.ExactSwitch, 8);
                    } else if (e.getKeyCode() == KeyEvent.VK_9) {
                        Movement(Move.ExactSwitch, 9);
                    } else if (e.getKeyCode() == KeyEvent.VK_C) {
                        Movement(Move.NextSwitch, 1);
                    } else if (e.getKeyCode() == KeyEvent.VK_X) {
                        Movement(Move.NextSwitch, 2);
                    } else if (e.getKeyCode() == KeyEvent.VK_A) {
                        Movement(Move.LEFT, -1);
                        musicPlayer.skipForward();
                    } else if (e.getKeyCode() == KeyEvent.VK_D) {
                        Movement(Move.RIGHT, -1);
                        musicPlayer.skipForward();
                    } else if (e.getKeyCode() == KeyEvent.VK_SHIFT) {
                        Movement(Move.Hover, -1);
                    }
                }
            }
        });

        addKeyListener(new KeyAdapter() {
            @Override
            public void keyPressed(KeyEvent e) {
                if (!animation && !deathAnimation) {
                    if (e.getKeyCode() == KeyEvent.VK_SPACE) {
                        Movement(Move.UP, -1);
                    }
                    if (!legacy) {
                        if (e.getKeyCode() == KeyEvent.VK_W) {
                            Movement(Move.UP, -1);
                        }
                    }
/*
                    if (e.getKeyCode() == KeyEvent.VK_P) {
                        if (CurrentMode.wasLast()) {
                            Finish = true;
                        }
                        animation = true;
                        rightPanel.levelClearedMessage();
                    }
                    if (e.getKeyCode() == KeyEvent.VK_E) {
                        Finish = true;
                        animation = true;
                        rightPanel.levelClearedMessage();
                    }*/
                    if (e.getKeyCode() == KeyEvent.VK_F) {
                        if(TimeStop < -999 && TimeStopAble){
                            TimeStop = 1000;
                        }
                    }
                }
            }
        });

        addMouseWheelListener(new MouseWheelListener() {
            @Override
            public void mouseWheelMoved(MouseWheelEvent e) {
                if (!animation && !deathAnimation) {
                    if (e.getWheelRotation() > 0) {
                        Movement(Move.LEFT, -1);
                        musicPlayer.skipForward();

                    } else {
                        Movement(Move.RIGHT, -1);
                        musicPlayer.skipForward();
                    }
                }
            }
        });

        setFocusable(true);
        setVisible(true);
        heightDif = getHeight() - getContentPane().getHeight();
        widthDif = getWidth() - getContentPane().getWidth();
        sizeN = (screenSize.height/3*2) - heightDif;
        sizeN = (sizeN / 24) * 24;
        sizeX = sizeN + widthDif;
        sizeY = sizeN + heightDif;



        setLocation(screenSize.width/2- sizeX /2,screenSize.height/2- sizeY /2);

        setTitle("GeoRush");
        setSize(sizeX, sizeY);
    }

    public void setPlannedHeight(int stackFrames, int stackFramesWidth){
        this.stackFrames = stackFrames;
        this.stackFramesWidth = stackFramesWidth;
        if(stackFrames == 1){
            sizeN = screenSize.height*2/4;
            sizeN = (sizeN / 24) * 24;
        } else if(stackFrames == 2) {
            sizeN = screenSize.height*2/5;
            sizeN = (sizeN / 24) * 24;
        } else {
            sizeN = screenSize.height/stackFrames;
            sizeN = (sizeN / 24) * 24;
        }
        sizeX = sizeN+widthDif-48;
        sizeY = sizeN+heightDif-48;
        setSize(sizeX, sizeY);
    }

    public void setLocationS(int screenUnitX, int screenUnitY){
        int locY;
        int locX;
        if(stackFrames == 2){
            locY = screenSize.height/2 - sizeY + screenUnitY* sizeY;
        } else {
            locY = screenSize.height/2 - sizeY /2 + screenUnitY* sizeY;
        }
        if(stackFramesWidth == 2){
            locX = screenSize.width/2 - sizeX + screenUnitX*sizeX;
        } else {
            locX = screenSize.width/2 - sizeX/2 + screenUnitX*sizeX;
        }

        locY -= 24;

        setLocation(locX,locY);
    }

    private void drawArray(Graphics g) {
        int rows = array.length;
        int cols = array[0].length;

        int panelHeight = getContentPane().getHeight();

        int cellSize = panelHeight / cols;

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                int value = array[i][j];
                g.setColor(CS.getColorS(value));
                g.fillRect(j * cellSize, i * cellSize, cellSize, cellSize);
                g.setColor(Color.BLACK);
                g.drawRect(j * cellSize, i * cellSize, cellSize, cellSize);
            }
        }
    }


    public void updateArray(int[][] newArray) {
        this.array = newArray;
        repaint();
    }




}
