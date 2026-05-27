This repository contains a C implementation of a real-time multiplayer Tic-Tac-Toe server completed in February 2025.

The project implements the server side of a multiplayer game where each player runs as a separate process and communicates with the server through bidirectional IPC channels. The server manages the shared board state, validates player moves, detects wins or draws, and coordinates process termination.

## Features

- Real-time multiplayer game server
- Multiple player processes
- Process creation with `fork`
- Player execution with `execv`
- Bidirectional IPC using `socketpair`
- Concurrent message handling with `select`
- Shared game state management
- Move validation and board updates
- Winner and draw detection
- Child process reaping with `waitpid`
- Dynamic memory management

## Technologies

- C
- Unix/Linux system programming
- IPC
- `fork`, `execv`, `socketpair`, `select`, `waitpid`
