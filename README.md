# Madhorse Unreal Gameplay Showcase

I built this C++ gameplay plugin for my Unreal portfolio. Press attack again halfway through a swing and the component saves that press. When the swing ends, it checks stamina and tells the character Blueprint whether to start the next one. The repo has a small UE 5.7 project to build the plugin. To see the combo on screen, you'll need your own character, animations and level.

## Where the second press goes

The [queued-combo test](Plugins/MadhorseGameplay/Source/MadhorseGameplay/Private/Tests/MHComboSequenceTests.cpp) fits the idea into a few lines. The first attack starts at 10.0 seconds, another press comes in at 10.1, and the first attack ends at 10.4. That's when the combo index moves from 0 to 1. There's room for one press in the buffer, so tapping a third time during that first swing won't queue another attack.

[MHComboSequence.cpp](Plugins/MadhorseGameplay/Source/MadhorseGameplay/Private/Combat/MHComboSequence.cpp) takes the time as an argument; the test can call it without spawning a character. The [combat component](Plugins/MadhorseGameplay/Source/MadhorseGameplay/Private/Combat/MHCombatComponent.cpp) handles stamina and damage and sends the events that Blueprint uses.

If you're wiring this up, play the montage section on **On Attack Started**. **Request Attack** returning true might just mean the press was buffered. Put the [melee window notify](Plugins/MadhorseGameplay/Source/MadhorseGameplay/Private/Combat/MHCombatAnimNotifies.cpp) on the frames that should hit and the finish notify at the end of the attack. If the montage gets interrupted, call **Cancel Attack** instead. The [Blueprint guide](Docs/BLUEPRINT_INTEGRATION.md) has the node names and also covers block, dodge and the HUD.

A few details that matter in a character project:

- The melee trace looks for Pawn collision. A dodge spends stamina and briefly ignores damage; your Blueprint supplies the movement and animation. There's no network replication.
- The [enemy controller](Plugins/MadhorseGameplay/Source/MadhorseGameplay/Private/AI/MHEnemyAIController.cpp) uses sight to update the Blackboard. You supply the Behavior Tree. By default it can target any valid actor except its own pawn, so override `IsHostileTarget` if two enemies are on the same team.
- The [HUD widget](Plugins/MadhorseGameplay/Source/MadhorseGameplay/Private/UI/MHCombatStatusWidget.cpp) listens to the owning pawn. After a respawn, call `BindToCombatComponent` with the new pawn's component or the bars won't follow it.

## Build and run the tests on Windows

Install Unreal Engine 5.7 and Visual Studio 2022 with the **Desktop development with C++** and **Game development with C++** workloads, plus a Windows 10 or 11 SDK. Open [MadhorseUnrealShowcase.uproject](MadhorseUnrealShowcase.uproject) and let the editor build the modules. The project only loads the engine plugins it enables explicitly, including Enhanced Input.

If you're building from PowerShell, start in the repo root and point `$ue` at your engine install. The first command after the paths builds the Editor target; the second builds the game:

```powershell
$ue = 'C:\Program Files\Epic Games\UE_5.7'
$project = Join-Path $PWD 'MadhorseUnrealShowcase.uproject'
& "$ue\Engine\Build\BatchFiles\Build.bat" MadhorseShowcaseEditor Win64 Development $project -WaitMutex
& "$ue\Engine\Build\BatchFiles\Build.bat" MadhorseShowcase Win64 Development $project -WaitMutex
```

Once the Editor target is built, run the gameplay tests in the same PowerShell window:

```powershell
& "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -unattended -nop4 -NullRHI -NoSound -NoSplash '-ExecCmds=Automation RunTests Madhorse.Gameplay' '-TestExit=Automation Test Queue Empty'
```

Look for **9 tests performed**: eight cover the combo and one checks that pressing block again doesn't cancel an existing block. The Windows run on 15 September 2026 passed all nine on UE 5.7 and built both targets. More coverage for stamina, damage and `CancelAttack`, along with a small demo map and video, is still on the list.

Filippo Franchini, junior Unreal Engine developer (C++ and Blueprints) · [Portfolio](https://filippo-franchini-portfolio.pages.dev/) · [Madhorse Studio](https://www.madhorse.studio)

All rights reserved. You're welcome to read the code; using it in another project requires my written permission. See [LICENSE](LICENSE).
