package FrameGen;

import javax.swing.*;
import java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import static FrameGen.RightPanel.fontA;
import static FrameGen.RightPanel.fontB;
import static gameGen.Load.rightPanel;

/**
 *
 * @author Hi156
 *
 * Version: 1.0
 *
 */

public class LeftPanel extends JPanel {
    final JButton gameButton;
    final JButton optionsButton;
    final JButton aboutButton;
    final JButton exitButton;

    public LeftPanel() {
        // Setze das Layout auf GridBagLayout
        setLayout(new GridBagLayout());
        setBackground(Color.black);
        setPreferredSize(new Dimension(200, 800));

        // Erstelle eine GridBagConstraints-Instanz für die Layout-Konfiguration
        GridBagConstraints gbc = new GridBagConstraints();
        gbc.fill = GridBagConstraints.HORIZONTAL;
        gbc.insets = new Insets(10, 10, 10, 10); // Abstand zwischen den Buttons
        gbc.weightx = 1.0; // Gewicht für horizontale Verteilung
        gbc.anchor = GridBagConstraints.NORTH; // Verankere die Komponenten oben

        // Erstelle und füge die Buttons hinzu
        gameButton = new JButton("Game!");
        optionsButton = new JButton("Options");
        aboutButton = new JButton("About");
        exitButton = new JButton("Exit");

        // Stelle sicher, dass alle Buttons die gleiche Größe haben
        Dimension buttonSize = new Dimension(150, 50);
        gameButton.setPreferredSize(buttonSize);
        optionsButton.setPreferredSize(buttonSize);
        aboutButton.setPreferredSize(buttonSize);
        exitButton.setPreferredSize(new Dimension(150, 100));

        // Füge die Buttons zum Panel hinzu
        gbc.gridx = 0;
        gbc.gridy = 0;
        add(gameButton, gbc);

        gbc.gridy = 1;
        add(optionsButton, gbc);

        gbc.gridy = 2;
        add(aboutButton, gbc);

        // Optional: Wenn du möchtest, dass der letzte Button immer am unteren Rand des Panels bleibt,
        // kannst du zusätzlich `weighty` und `anchor` anpassen

        gbc.gridy = 4;
        gbc.gridheight = 1;
        gbc.weighty = 1.0; // Verfügbaren vertikalen Raum nutzen
        gbc.anchor = GridBagConstraints.SOUTH; // Verankere den Button am unteren Rand
        add(exitButton, gbc);



        doBackground(gameButton,true,true);
        doBackground(optionsButton,true,true);
        doBackground(aboutButton,true,true);
        doBackground(exitButton,true,true);




        gameButton.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                rightPanel.checkIfOpen(0);
            }
        });

        optionsButton.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                rightPanel.checkIfOpen(1);
            }
        });

        aboutButton.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                rightPanel.checkIfOpen(2);
            }
        });

        exitButton.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                System.exit(0);
            }
        });
    }

    public static void doBackground(JPanel JJ, boolean black, boolean border){
        if(black){
            JJ.setBackground(Color.black);
            JJ.setForeground(Color.white);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.white));
            }
        } else {
            JJ.setBackground(Color.white);
            JJ.setForeground(Color.black);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.black));
            }
        }
        JJ.setFont(fontB);
        JJ.setFocusable(false);
    }

    public static void doBackground(JButton JJ, boolean black, boolean border){
        if(black){
            JJ.setBackground(Color.black);
            JJ.setForeground(Color.white);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.white));
            }
        } else {
            JJ.setBackground(Color.white);
            JJ.setForeground(Color.black);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.black));
            }
        }
        JJ.setFont(fontB);
        JJ.setFocusable(false);
    }

    public static void doBackground(JSlider JJ, boolean black, boolean border){
        if(black){
            JJ.setBackground(Color.black);
            JJ.setForeground(Color.white);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.white));
            }
        } else {
            JJ.setBackground(Color.white);
            JJ.setForeground(Color.black);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.black));
            }
        }
        JJ.setFont(fontB);
        JJ.setFocusable(false);
    }
    public static void doBackground(JLabel JJ, boolean black, boolean border){
        if(black){
            JJ.setBackground(Color.black);
            JJ.setForeground(Color.white);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.white));
            }
        } else {
            JJ.setBackground(Color.white);
            JJ.setForeground(Color.black);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.black));
            }
        }
        JJ.setFont(fontA);
        JJ.setFocusable(false);
    }

    public static void doBackground(JTextArea JJ, boolean black, boolean border){
        if(black){
            JJ.setBackground(Color.black);
            JJ.setForeground(Color.white);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.white));
            }
        } else {
            JJ.setBackground(Color.white);
            JJ.setForeground(Color.black);
            if(border) {
                JJ.setBorder(BorderFactory.createLineBorder(Color.black));
            }
        }
        JJ.setFont(fontB);
        JJ.setFocusable(false);
    }
}
