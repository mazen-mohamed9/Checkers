# Checkers Game (C++ & Qt)

A desktop Checkers game developed in **C++** with a **Qt GUI** as a **Data Structures** course project at **Egypt University of Informatics (EUI)**. The project implements the core game logic using custom data structures (`LinkedList`, `Stack`, and `Queue`), alongside bonus features including an AI opponent and file-based game saving and match logging.

---

## Key Features

- **Core Game Engine:** Full board, piece, move, and move-generation logic (`Core/` and `game/`).
- **Custom Data Structures:** Template-based implementations of `LinkedList`, `Stack`, and `Queue` (`data_structures/`).
- **Qt Graphical User Interface:** Interactive board widget, styled UI, and multiple board/piece visual themes (`gui/` and `assets/`).
- **Bonus Features:**
  - **AI Player:** Automated opponent implemented in `bonus/AIPlayer.cpp`.
  - **File Management:** Save/load game state and match logging (`checkers_save.txt` and `match_log.txt`) via `bonus/FileManager.cpp`.
- **Unit Testing:** Standalone test suite for the core logic (`Core/test_checkers.cpp`).
- **Documentation & Media:** Includes a UML diagram (`UML.png`), project report (`Forever_Leafs_Checkers_Report.pdf`), and demo video (`DemoVideo.mp4`).

---

## Project Structure

```text
Checkers/
├── assets/                          # Board, piece themes, and cursor images
├── bonus/
│   ├── AIPlayer.hpp / AIPlayer.cpp  # AI opponent logic
│   └── FileManager.hpp / FileManager.cpp  # Save/load & match log handling
├── build/
│   ├── obj/                         # Compiled object files
│   ├── checkers_save.txt            # Saved game state
│   ├── match_log.txt                # Match log file
│   └── main.exe                     # Built executable (Windows)
├── Core/
│   ├── Board.hpp / Board.cpp        # Board representation
│   ├── Move.hpp / Move.cpp          # Move representation
│   ├── MoveGenerator.hpp / .cpp     # Valid move generation
│   ├── Piece.hpp / Piece.cpp        # Piece representation
│   ├── Types.hpp                    # Shared types and enums
│   ├── test_checkers.cpp            # Core logic tests
│   └── test_checkers.exe            # Compiled core test executable
├── data_structures/
│   ├── LinkedList.hpp               # Custom Linked List
│   ├── Queue.hpp                    # Custom Queue
│   └── Stack.hpp                    # Custom Stack
├── game/
│   └── Game.hpp / Game.cpp          # Game controller & flow
├── gui/
│   ├── BoardWidget.hpp / .cpp       # Interactive board widget
│   ├── MainWindow.hpp / Mainwindow.cpp  # Main application window
│   └── StyleConfig.hpp              # UI styling configuration
├── DemoVideo.mp4                    # Gameplay demonstration video
├── Forever_Leafs_Checkers_Report.pdf  # Project report
├── UML.png                          # UML class diagram
├── main.cpp                         # Application entry point
└── main.exe                         # Compiled executable (Windows)
