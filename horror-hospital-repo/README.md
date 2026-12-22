# Horror Hospital

A third-person survival horror game made in Unreal Engine 5 with C++ and Blueprints. It was my final project for CMPT 1267 (Computer Game Development I) at Douglas College, and it was picked as the best in the class.

![Main menu](screenshots/01-main-menu.jpg)

## The story

It's the end of a long shift and you just want to go home. The power is out, the exit is locked, and someone has taken the three fuses from the door panel. Your lantern is the only light you have, and you aren't alone in the building.

Find the three fuses, get the power back on and escape before the lantern dies.

![The night starts in the operating room](screenshots/02-opening.jpg)

## How it plays

- **The lantern is your timer.** You start with 30 seconds of light, and each fuse adds 30 more. The bar on the HUD goes out one piece at a time, 10 seconds per piece.
- **Walking is quiet, sprinting isn't.** You move twice as fast when you sprint, but the noise carries.
- **The hunt starts at the door.** The hospital is empty until you reach the exit and find the panel has no fuses. After that the fuses appear, the monsters wake up and the music changes.

![Each fuse adds 30 seconds of light](screenshots/03-fuse-pickup.jpg)

## What's hunting you

### Manny

Manny is a mannequin. She freezes while your lantern is on her and walks toward you as soon as you look away. When the lantern runs out she starts running, and one hit kills you.

To decide if she is lit, the game checks three things ten times a second: whether she is in range, whether she is inside the cone you're facing, and whether anything is in the way. The last check uses three line traces, to her head, chest and legs, so a trolley at knee height can't hide her.

![Manny stays still while the light is on her](screenshots/04-manny.jpg)

### Whisper

Whisper can't see, but it can hear. It uses AI Perception with hearing as its only sense, plus a Behavior Tree and Blackboard. When you sprint nearby, it turns to face the sound, roars, then rushes to where the noise came from.

![Whisper on the right, with Manny in the doorway](screenshots/05-whisper.jpg)

## Menus

| Settings | Pause |
| --- | --- |
| ![Settings](screenshots/06-settings.jpg) | ![Pause menu](screenshots/07-pause-menu.jpg) |
| **Escaped** | **Died** |
| ![You escaped](screenshots/08-you-escaped.jpg) | ![You died](screenshots/09-you-died.jpg) |

Your best escape time, number of escapes and number of deaths are saved between sessions and shown on the main menu.

## The code

The gameplay is in C++, and Blueprints handle the meshes, animations, sounds and menu layouts on top of it. These are the classes I wrote for the game:

| Class | What it does |
| --- | --- |
| `FinalProject_ManjotCharacter` | The player: movement, lantern, story flow, voice lines, menus and saving |
| `ZombieChaser` | Manny: chasing, the light check, freezing and attacks |
| `HunterZombie` | Whisper: roar, attack and breathing |
| `HunterAIController` | Whisper's hearing, which feeds the Behavior Tree |
| `BTTask_HunterRoar` | Behavior Tree task that makes Whisper roar before it runs |
| `Relic` | The fuses |
| `ExitZone` | The exit door |
| `HealthComponent` | Health, damage and death |
| `EscapeSaveGame` | Best time, escapes and deaths |
| `LanternBarWidget`, `PickupToastWidget`, `SubtitleWidget` | HUD pieces |

`FinalProject_ManjotCharacter` started from Unreal's third-person template.

## About this repo

This repo has my C++ source and screenshots, not the full Unreal project, so it won't build on its own. The hospital level, character models, animations and sounds include assets from other creators, and I can't share those files here.

## Asset credits

- Hospital environment: Horror Hospital by Higher Fusion Studio (Fab)
- Whisper character: Whisper by Leks (Fab)
- Some character animations: Mixamo
