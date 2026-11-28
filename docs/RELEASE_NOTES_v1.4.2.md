# Azahar VR 1.4.2

Passthrough works on the Steam Frame again, and a game's sky can show your room. **Layer Depth** goes deeper, and DS and GBA games play in side-by-side 3D in Azahar's window.

## Passthrough and See-Through Sky (New)

- Fixed: **Background** > **Passthrough** showed a black screen on the Steam Frame.
- **Background** has a new choice, **Chroma Key**, with **Key Color**: **Green**, **Blue** or **Magenta**, the colour Virtual Desktop or OBS removes to show your room.
- **See-Through Sky**, per game: where the game draws only its sky, your room shows instead, so its world sits in your room. Needs **Passthrough** or **Chroma Key**.
- 3DS games: in **Settings** > **Graphics**, in the normal screens and the Immersive Modes. It works in games that draw their sky behind everything else.
- DS, GBA and Game Boy games: under **Layer Depth**, in place of the backmost layer.

## Layer Depth

- Goes up to 6, from 3.
- GBA sprites sit at the depth of their own layer, as on the DS.
- No more thin black lines between tiles that move apart, in GBA and DS games.
- **3D Depth**, for DS games under **Layer Depth**: 0 to 100%. Lower it if 2D text floats above the world, as in Dragon Quest IX.

## Azahar's Window

- A **2D** / **SBS** / **SBS Full** button next to **VR** switches side-by-side 3D. DS, GBA and Game Boy games show their **Layer Depth** in it, which turns on if it was off.

## In-Game Menu

- **Menu Pauses Game**, in **Settings** > **General**: turn it off and the game keeps running under the menu, so you see changes as you make them.
- Steam Frame: while the menu is open, point at it and hold a grip to move it, or grip a screen to move the screens as in a game.

## Download

- `azaharframe-1.4.2-linux-arm64.tar.gz`: Azahar for Frame, for `install.sh` and Frametanium.
- `azaharframe-1.4.2-framedrop-linux-arm64.zip` and `azaharframe.framedrop.json`: the same, for FrameDrop.
- `azahar-vr-1.4.2-windows-x86_64.zip`: Azahar VR for Windows.
- `azahar-vr-1.4.2-linux-x86_64.tar.gz`: Azahar VR for Linux (untested).

## Install

**Frame:** download the tarball and run `steam-frame/install.sh` from the repository with it as the argument. You can also [install it with FrameDrop](https://framedropvr.com/install?manifest=https%3A%2F%2Fgithub.com%2Fsimplysanatori%2FAzaharVR%2Freleases%2Fdownload%2Fv1.4.2%2Fazaharframe.framedrop.json).

**Windows:** unzip `azahar-vr-1.4.2-windows-x86_64.zip`, start SteamVR, then run `azahar.exe`.

## Reporting Problems

Use **Report a Problem**: in the in-game menu under **Settings** > **General** > **Help**, or under **Help** in Azahar's window. You can also open an issue with what you did, what you expected and what happened, and attach your log:
- Frame: `user/log/azahar_log.txt` from `~/.local/share/AzaharFrame`.
- Windows: `log\azahar_log.txt` from `%APPDATA%\AzaharVR`.

Logs hold the paths of your games, which include your user name. Read them first.
