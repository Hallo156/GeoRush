package FrameGen;


import javax.swing.*;
import javax.swing.event.*;
import javax.swing.plaf.basic.BasicSliderUI;
import java.awt.*;
import java.awt.event.*;
import java.net.URI;
import java.util.Random;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import Thread.GameThread;

import static AnimationStuff.AnimationS.CurrentMode;
import static FrameGen.LeftPanel.doBackground;
import static MoveAbleObject.Player.special;
import static gameGen.Load.*;
import static gameGen.OnlyArray.NamesChallenge;
import static gameGen.OnlyArray.NamesNormal;
import static gameGen.OtherFunctions.*;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class RightPanel extends JPanel {

    public static float Volume = 50;
    public static boolean legacy = false;
    public static boolean challenge = false;
    public static int deathsBefore = 0;
    private double moveUnitsBefore = 0;

    public static GameThread Game;

    private int buttonWidth = 150;
    public static Font fontA = new Font("Arial", Font.PLAIN, 24);
    public static Font fontB = new Font("Arial", Font.PLAIN, 12);

    private static JLabel titleLabel = null;
    private static JTextArea textArea = null;
    private final JScrollPane textField;
    private final JPanel buttonPanel;
    private final JPanel sliderPanel;
    private final JSlider slider = new JSlider();
    private static boolean OptionVis = false;
    private static boolean AboutVis = false;
    private static boolean StartVis = false;
    private static String Log = """
            Please select the mode you want to play.
                                
            Normal Mode:
            Has a variety of 20 Levels. For the first 15 Levels, every third one adds a new feature.\
            Recommended to get used to the controls. Controls can be switched in the options.

            Challenge Mode:
            Has 15 Levels. This mode is a more experimental one with its own variety of new features.
            Legacy settings may not be sufficient for Challenge Mode. Because of that an extra Button\
            is included.

            Once a mode was selected, log will be refreshed every completed Level.
            """;
    private static String About = """
            Hello World!
            This game, or at least the first 20 levels, was a semester projekt. The theme of the projekt was, \
            to make a game for something called a Lumenaer-Board. This L-Board contains 24 x 24 big RGB Pixels. \
            Additionally this L-Board only has two major inputs. A button and a wheel. Since I'm pretty new to \
            programming and am doing this for about a year, starting with my last game, the controls may not be \
            that smoothly. ^^

            About GeoRush:
            In this game you control blue colored 2D cubes. Your goal is to reach with each and every one of them \
            a goal. Those switch their color every tick. Once a cube touches a goal, it can not be killed by \
            enemies anymore, but can fall out of the world. On your journey you may encounter enemies, friends \
            and many other things. To survive, just remember:

            Don't touch anything red or fall out of the world!
                            
                            
                            
            Credits:
                            
            Sounds used for the music by Looplicator:
            https://www.looplicator.com (Clickable)
                            
            Other things by me Hi156 Gamenautica.
                            
            """;
    private static String LegacyKeys = """
            Legacy control selected:

            Press SPACE to jump.
            Hold or spam SPACE to hover.
            Use MOUSE-WHEEL to move left or right.
            Use MOUSE-WHEEL while holding SPACE to switch character.
            In Challenge Mode: Press F to use ability once collected.
            """;
    private static String RecommendKeys = """
            Recommended control selected:

            Press SPACE or W to jump.
            Press SHIFT to hover. (Or use SPACE and W)
            Press F to use ability. (Once collected)
            Hold SPACE or W and press any key to hover only for one movement.
            Use MOUSE-WHEEL or A/D to move left or right.
            Use 1,2,3... or X/C to switch character.
            """;
    static boolean[] who = {StartVis, OptionVis, AboutVis};

    public RightPanel() {
        setLayout(new BorderLayout());
        doBackground(this, true, false);

        buttonPanel = new JPanel();
        buttonPanel.setLayout(new FlowLayout());
        doBackground(buttonPanel, true, false);

        titleLabel = new JLabel();
        titleLabel.setHorizontalAlignment(SwingConstants.CENTER);
        doBackground(titleLabel, true, false);

        textArea = new JTextArea();
        textArea.setLineWrap(true);
        textArea.setWrapStyleWord(true);
        textArea.setEditable(false);

        doBackground(textArea, true, true);
        textField = new JScrollPane(textArea);
        textField.setVisible(false);

        JPanel center = new JPanel();
        center.setLayout(new BorderLayout());


        sliderPanel = new JPanel();
        sliderPanel.setLayout(new BorderLayout());
        doBackground(sliderPanel, true, false);


        center.add(textField, BorderLayout.CENTER);
        center.add(buttonPanel, BorderLayout.SOUTH);
        doBackground(center, true, false);

        add(titleLabel, BorderLayout.NORTH);
        add(center, BorderLayout.CENTER);
        add(sliderPanel, BorderLayout.SOUTH);


    }

    public void checkIfOpen(int which) {
        boolean found = false;
        for (int i = 0; i < who.length; i++) {
            if (who[i] && i == which) {
                disableAllPanel();
                who[i] = false;
                found = true;
            } else {
                who[i] = false;
            }
        }
        if (!found) {
            disableAllPanel();
            who[which] = true;
            if (who[0]) {
                showStartPanel();
            } else if (who[1]) {
                showOptionsPanel();
            } else if (who[2]) {
                showAboutPanel();
            }
        }
    }

    public void disableAllPanel() {
        clearPanel();
        OptionVis = false;
        StartVis = false;
        AboutVis = false;
    }

    public void showStartPanel() {
        titleLabel.setText("Please select the mode.");
        textArea.setText(Log);
        textField.setVisible(true);

        JButton normalButton = new JButton("Normal");
        JButton challengeButton = new JButton("Challenge");
        normalButton.setPreferredSize(new Dimension(buttonWidth, buttonWidth / 3));
        challengeButton.setPreferredSize(new Dimension(buttonWidth, buttonWidth / 3));
        doBackground(normalButton, true, true);
        doBackground(challengeButton, true, true);
        normalButton.setFont(fontA);
        challengeButton.setFont(fontA);

        buttonPanel.add(normalButton);
        buttonPanel.add(challengeButton);

        normalButton.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                if (gameRunning) {
                    Log += "Game is already running!\n";
                    textArea.setText(Log);
                    textArea.setCaretPosition(textArea.getDocument().getLength());
                } else {
                    runLoop = true;
                    challenge = false;
                    Game = new GameThread();
                    Game.start();
                    gameRunning = true;

                    Log += "\nNext Level: " + NamesNormal[1];
                    Log += "\n\n";
                    textArea.setText(Log);
                }
            }
        });
        challengeButton.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                if (gameRunning) {
                    Log += "Game is already running!\n";
                    textArea.setText(Log);
                    textArea.setCaretPosition(textArea.getDocument().getLength());
                } else {
                    runLoop = true;
                    challenge = true;
                    Game = new GameThread();
                    Game.start();
                    gameRunning = true;

                    Log += "\nNext Level: " + NamesChallenge[1];
                    Log += "\n\n";
                    textArea.setText(Log);
                }
            }
        });

        revalidate();
        repaint();
    }

    private void showOptionsPanel() {
        titleLabel.setText("Options");
        textField.setVisible(true);

        JButton legacyControl = new JButton("Legacy");
        JButton recommendedControl = new JButton("Recommended");
        legacyControl.setPreferredSize(new Dimension(buttonWidth, buttonWidth / 3));
        recommendedControl.setPreferredSize(new Dimension(buttonWidth, buttonWidth / 3));
        if (legacy) {
            textArea.setText(LegacyKeys);
            doBackground(legacyControl, false, true);
            doBackground(recommendedControl, true, true);
        } else {
            textArea.setText(RecommendKeys);
            doBackground(legacyControl, true, true);
            doBackground(recommendedControl, false, true);
        }
        legacyControl.setFont(fontA);
        recommendedControl.setFont(fontA);


        // Add all buttons to the panel
        buttonPanel.add(legacyControl);
        buttonPanel.add(recommendedControl);

        JLabel sliderLabel = new JLabel("Volume: " + Volume);
        slider.setValue((int) Volume);
        slider.setUI(new BasicSliderUI(slider) {
            @Override
            public void paintTrack(Graphics g) {
                g.setColor(Color.GRAY);
                g.fillRect(trackRect.x, trackRect.y + (trackRect.height / 2) - 2, trackRect.width, 4);
            }

            @Override
            public void paintThumb(Graphics g) {
                g.setColor(Color.WHITE);
                g.fillRect(thumbRect.x, thumbRect.y, thumbRect.width - 5, thumbRect.height);
                g.setColor(Color.GRAY);
                g.drawRect(thumbRect.x, thumbRect.y, thumbRect.width - 5, thumbRect.height);
            }
        });
        doBackground(slider, true, false);
        doBackground(sliderLabel, true, false);
        sliderLabel.setFont(fontB);
        sliderPanel.add(sliderLabel, BorderLayout.NORTH);
        sliderPanel.add(slider, BorderLayout.CENTER);

        slider.addChangeListener(new ChangeListener() {
            @Override
            public void stateChanged(ChangeEvent e) {
                Volume = slider.getValue();
                sliderLabel.setText("Volume: " + Volume);
                musicPlayer.setVolume(Volume);
            }
        });

        legacyControl.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                legacy = true;
                doBackground(legacyControl, false, true);
                doBackground(recommendedControl, true, true);
                legacyControl.setFont(fontA);
                recommendedControl.setFont(fontA);
                textArea.setText(LegacyKeys);
            }
        });

        recommendedControl.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                legacy = false;
                doBackground(legacyControl, true, true);
                doBackground(recommendedControl, false, true);
                legacyControl.setFont(fontA);
                recommendedControl.setFont(fontA);
                textArea.setText(RecommendKeys);
            }
        });

        revalidate();
        repaint();
    }

    public void showAboutPanel() {
        titleLabel.setText("About");
        textField.setVisible(true);
        textArea.setText(About);

        textArea.addMouseListener(new MouseAdapter() {
            @Override
            public void mouseClicked(MouseEvent e) {
                int pos = textArea.viewToModel2D(e.getPoint());
                try {
                    String text = textArea.getText(0, textArea.getDocument().getLength());
                    Pattern pattern = Pattern.compile("https?://[\\w\\-\\.]+[\\w\\-\\.\\/?=]*");
                    Matcher matcher = pattern.matcher(text);
                    while (matcher.find()) {
                        String url = matcher.group();
                        int start = matcher.start();
                        int end = matcher.end();
                        if (pos >= start && pos <= end) {
                            // Link wurde geklickt
                            Desktop.getDesktop().browse(new URI(url));
                            return;
                        }
                    }
                } catch (Exception ex) {
                    ex.printStackTrace();
                }
            }
        });

        revalidate();
        repaint();
    }

    public void clearPanel() {
        titleLabel.setText("");
        textField.setVisible(false);
        buttonPanel.removeAll();
        sliderPanel.removeAll();
        revalidate();
        repaint();
    }

    public void redo() {
        if (who[0]) {
            showStartPanel();
        } else if (who[1]) {
            showOptionsPanel();
        } else if (who[2]) {
            showAboutPanel();
        }
        leftPanel.gameButton.setFont(fontB);
        leftPanel.optionsButton.setFont(fontB);
        leftPanel.aboutButton.setFont(fontB);
        leftPanel.exitButton.setFont(fontA);
    }

    public void sizeChange(int width, int height, int fontSize) {
        buttonWidth = width / 3;
        rightPanel.clearPanel();
        Font font = new Font("Arial", Font.PLAIN, fontSize * 2);
        fontA = font;
        font = new Font("Arial", Font.PLAIN, fontSize);
        fontB = font;
        slider.setPreferredSize(new Dimension(width, height / 10));
        titleLabel.setFont(fontA);
        textArea.setFont(fontB);
        redo();

    }

    public void levelClearedMessage() {
        if (who[0]) {
            int currentDeaths = Deaths - deathsBefore;
            double currentMovement = MoveUnits - moveUnitsBefore;
            Log += "\n";
            if (challenge) {
                Log += "Challenge\n";
            } else {
                Log += "Normal\n";
            }
            Log += "Level " + CurrentMode.getCurrentItem() + " cleared!\n";
            Log += "Deaths during Level: " + currentDeaths + "\n";
            Log += "Movement ticks during Level: " + currentMovement + "\n";
            Log += "\n";
            if (Finish) {
                if (challenge) {
                    Log += """
                            Congratulations!\s
                            You have beaten GeoRush on Challenge Mode!
                            """;
                } else {
                    Log += """
                            Congratulations!\s
                            You have beaten GeoRush on Normal Mode!
                            """;
                }
            }
            Log += "Total Levels cleared: " + (LvLClear) + "\n";
            Log += "Total Deaths: " + Deaths + "\n";
            Log += "Total Movement ticks: " + MoveUnits + "\n";
            Log += "\n";
            if(!CurrentMode.wasLast()) {
                if (challenge) {
                    Log += "Next Level: " + NamesChallenge[CurrentMode.getCurrentItem() + 1];
                } else {
                    Log += "Next Level: " + NamesNormal[CurrentMode.getCurrentItem() + 1];
                }
            }
            Log += "\n\n";
            textArea.setCaretPosition(textArea.getDocument().getLength());
            if (Finish) {
                if (special) {
                    special = false;
                    Log = """
                            01000011 01101111 01101110 01100111 01110010 01100001 01110100 01110101\
                            01101100 01100001 01110100 01101001 01101111 01101110 01110011 00100000\
                            01101111 01101110 00100000 01100010 01100101 01100001 01110100 01101001\
                            01101110 01100111 00100000 01101111 01101110 01100101 00100000 01101111\
                            01100110 00100000 01101101 01111001 00100000 01100001 01110110 01100001\
                            01110100 01100001 01110010 01110011 00101110 00100000 01000010 01110101\
                            01110100 00100000 01110100 01101000 01101001 01110011 00100000 01110111\
                            01100001 01110011 00100000 01101111 01101110 01101100 01111001 00100000\
                            01110100 01101000 01100101 00100000 01100010 01100101 01100111 01101001\
                            01101110 01101110 01101001 01101110 01100111 00100000 01101111 01100110\
                            00100000 01100001 00100000 01101100 01101111 01101110 01100111 00100000\
                            01101010 01101111 01110101 01110010 01101110 01100101 01111001 00101110\
                            00100000 00100000 01000101 01110110 01100101 01101110 00100000 01110100\
                            01101000 01101111 01110101 01100111 01101000 00100000 01001001 00100000\
                            01101101 01100001 01111001 00100000 01110011 01110100 01101001 01101100\
                            01101100 00100000 01110011 01101100 01110101 01101101 01100010 01100101\
                            01110010 00100000 01101001 01101110 00100000 01100101 01110100 01100101\
                            01110010 01101110 01100001 01101100 00100000 01100100 01100001 01110010\
                            01101011 01101110 01100101 01110011 01110011 00101100 00100000 01001001\
                            00100000 01100001 01101101 00100000 01110011 01110101 01110010 01100101\
                            00100000 01110111 01100101 00100000 01110111 01101001 01101100 01101100\
                            00100000 01101101 01100101 01100101 01110100 00100000 01100101 01110110\
                            01100101 01101110 01110100 01110101 01100001 01101100 01101100 01111001\
                            00101110 00100000 00100000 01000010 01110101 01110100 00100000 01110101\
                            01101110 01110100 01101001 01101100 00100000 01110100 01101000 01100101\
                            01101110 00101100 00100000 01100110 01100001 01110010 01100101 01110111\
                            01100101 01101100 01101100 00100000 01110000 01101100 01100001 01111001\
                            01100101 01110010 00101110
                                                        
                            """;

                } else {
                    if (challenge) {
                        Log += """
                                I don't know what to say, except thank you.\s
                                Thank you for playing this little game of mine. Im sure \
                                it cause some stress, getting through all those levels. \
                                But even then, I hope you had fun. Because I did.

                                """;
                    } else {
                        Log += """
                                Good Job on beating the Normal Mode!\s
                                Now that you have played through the easy Mode, which was intended to be played \
                                on a big screen with nearly no inputs. How about trying the Challenge Mode?

                                """;
                    }
                }
            }
            textArea.setText(Log);
        }
        deathsBefore = Deaths;
        moveUnitsBefore = MoveUnits;
    }

    public static void randomizeStrings() {

        Log = shuffleString(Log);
        LegacyKeys = shuffleString(LegacyKeys);
        RecommendKeys = shuffleString(RecommendKeys);
        About = shuffleString(About);

        if (who[0]) {
            textArea.setText(Log);
        } else if (who[1]) {
            if (legacy) {
                textArea.setText(LegacyKeys);
            } else {
                textArea.setText(RecommendKeys);
            }
        } else if (who[2]) {
            textArea.setText(About);
        }
        if (CurrentMode.getCurrentItem() == 3) {
            titleLabel.setText(words);
            titleLabel.setFont(hisToung);
        }
    }

    private static String shuffleString(String input) {
        char[] characters = input.toCharArray();

        Random random = new Random();

        for (int i = characters.length - 1; i > 0; i--) {
            int j = random.nextInt(i + 1);

            char temp = characters[i];
            characters[i] = characters[j];
            characters[j] = temp;
        }

        return new String(characters);
    }

}
