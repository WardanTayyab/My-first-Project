🚀 Space Shooter Game (C++ / SFML)

A simple 2D Space Shooter game built in C++ using the SFML (Simple and
Fast Multimedia Library). The player controls a spaceship, shoots
enemies, and tries to achieve the highest score.


🎮 Features

-   Player movement and shooting
-   Enemy spawning system
-   Score and high score tracking
-   Sound effects and background music
-   Game over system
-   Save & load high score from file


🛠️ Technologies Used

-   C++
-   SFML (Graphics, Audio, Window)
-   File handling (for high score saving)



📂 Project Structure

SpaceShooter/ │── Spaceshooter.cpp │── highscore.txt │── assets/ │ ├──
player.png │ ├── enemy.png │ ├── bullet.png │ ├── background.png │ ├──
font.ttf │ ├── music.ogg │ ├── hit.wav │ └── gameover.wav


⚙️ Installation Guide

1.  Install SFML

Windows: Download from https://www.sfml-dev.org/download.php Extract and
add the bin folder to PATH

Linux: sudo apt update sudo apt install libsfml-dev

macOS: brew install sfml


2.  Compile the Project

Linux/macOS: g++ Spaceshooter.cpp -o game -lsfml-graphics -lsfml-window
-lsfml-system -lsfml-audio

Windows: g++ Spaceshooter.cpp -o game.exe -IC:
-LC:-lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio


3.  Run the Game

Linux/macOS: ./game

Windows: game.exe


🎯 How to Play

-   Move: Arrow Keys / WASD
-   Shoot: Spacebar
-   Objective: Destroy enemies and survive as long as possible


💾 High Score System

High score is saved in: highscore.txt


📌 Future Improvements

-   Add power-ups
-   Add boss enemies
-   Improve graphics and animations
-   Add pause menu
-   Add multiplayer mode

