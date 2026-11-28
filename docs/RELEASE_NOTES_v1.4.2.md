# Azahar VR 1.4.2

Passthrough now works correctly on the Steam Frame. Improved 3D **Layer Depth** with more customization, and quick, accessible side-by-side (SBS) 3D, Half and Full, for flat-screen windows. GBA games get widescreen patches and more Two Screens games.

## Passthrough and Chroma Key

- **Passthrough** now works correctly on the Steam Frame.
- You can now use **Chroma Key** as the **Background**, with **Key Color**: **Green**, **Blue** or **Magenta**.
- **See-Through Sky** (Very Experimental), with **Passthrough** or **Chroma Key**:
  - 3DS games: in **Settings** > **Graphics**.
  - DS and GBA games: under **Layer Depth**, which has to be at least 1.

## Layer Depth

- Goes up to 6, from 3.
- GBA sprites sit at the depth of their own layer, as on the DS.
- No more thin black lines between tiles that move apart, in GBA and DS games.
- **3D Depth**, for DS games under **Layer Depth**: 0 to 100%. Sets the stereoscopic 3D of 3D DS games on its own, without raising **Layer Depth**.
- **Depth Edges**: **Black** (as before), **Stretch**, **Crop** or **Overscan**, for the edges **Layer Depth** leaves at the sides.
- Fixed: DS games over 1x lost a background drawn from a screen capture, as in The Wizard of Oz, whose sky turned magenta.

## GBA

- GBA DS 1.6.5: Two Screens for more games, including DK: King of Swing, Mario Party Advance, Mario Pinball Land, Shantae Advance: Risky Revolution and WarioWare: Twisted!
- Widescreen patches: a game with a GBA DS widescreen patch plays at 16:9, 16:10 or 4:3, without Layer Depth. Put the patch beside the ROM.
- PokeDaisy updated, with more ROM hacks, including Too Many Types 2 and Heart and Soul. Its HUD now follows **Internal Resolution**.

## Flat Window

- **2D**, **SBS** and **SBS Full** are available next to the **VR** switch.
- 3DS games show their 3D in SBS mode, and DS and GBA games now show their **Layer Depth** too.

## VR Menu

- Movable VR menu on the Steam Frame.
- **Menu Pauses Game** can be turned off, in **Settings** > **General**, for live updates while the menu is open.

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
