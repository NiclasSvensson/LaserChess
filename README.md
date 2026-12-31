# Laser Chess

A turn-based board game for 2 or 4 players, written in C++. Turn the mirrors, fire your turrets and destroy everyone else's. The game comes in two versions with the same rules:

- **2D**: pixel graphics, made with [SFML 3](https://www.sfml-dev.org/)
- **3D**: made with [raylib](https://www.raylib.com/)

You choose the version when you compile.

# Install dependencies

The commands are for Ubuntu 26.04. Both versions need a C++17 compiler and CMake 3.16 or later:

```console
sudo apt install g++ make cmake
```

**For the 2D version**, install SFML. It has to be version 3; older Ubuntu releases only have version 2.

```console
sudo apt install libsfml-dev
```

**For the 3D version**, install the packages raylib needs to open a window. raylib itself is downloaded the first time you build, so you need an internet connection then.

```console
sudo apt install libgl-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

# Build and run

Run these commands in the project folder.

2D version:

```console
cmake -S . -B build2d -DGAME=2D
cmake --build build2d -j
./build2d/app
```

3D version:

```console
cmake -S . -B build3d -DGAME=3D
cmake --build build3d -j
./build3d/app
```

Without `-DGAME` you get the 2D version. After changing the code, only the last two commands are needed. If you move the project folder, delete the build folders and build again.

# How to play

On your turn, do one of these:

- **Click a mirror** to turn it 90 degrees clockwise.
- **Click one of your own turrets** to fire its laser.

A laser goes straight through a mirror tile along the line of the arrows. From the other two sides, it turns and leaves in the direction of the arrows.

- A turret that is hit breaks, no matter whose it is.
- A laser that hits a broken turret bounces back and breaks the turret that fired it.
- With 2 players, a laser that leaves the board at the side comes back in through a portal on the opposite side. With 4 players, there are turrets there instead.
- You are out when all your turrets are broken or your time runs out. The last player left wins.

Board size, time and number of players are set in the menu. There you can also let the computer play everybody except red: easy, medium or hard. If it says "not trained", the network for that number of players is missing from `assets/ai`.

In the 3D version, drag with the right mouse button to turn the camera and scroll to zoom.

# Project structure

| Folder | Contents |
|---|---|
| `src/core` | The rules, shared by both versions |
| `src/ai` | The computer player, shared by both versions |
| `src/2d` | The 2D version |
| `src/3d` | The 3D version |
| `assets/sprites` | Images for the 2D version |
| `assets/models` | 3D models for the 3D version |
| `assets/ai` | Trained networks for the computer player |
| `training` | Trains the computer player, see [training/README.md](training/README.md) |
| `tools` | Script that generates the 3D models of the board: `python3 tools/make_models.py` |

# Credits

The explosion animation in the 2D version is created by Oliver Remund in Piskel and can be found [here](https://www.piskelapp.com/p/agxzfnBpc2tlbC1hcHByEwsSBlBpc2tlbBiAgMDa6NjhCgw/view).
