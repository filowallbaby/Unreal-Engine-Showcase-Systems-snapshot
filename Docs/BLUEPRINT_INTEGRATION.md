# Blueprint Integration

Build the project before making the Blueprints below. The repo has no map, input assets, animations or Behavior Trees, so you need to make them in the host project or copy the plugin into a UE 5.7 project you already have.

Engine plugins are off by default in this project (`DisableEnginePluginsByDefault` in the .uproject). Enhanced Input is enabled there, so you can use Input Actions and Mapping Contexts for the controls below. Any other engine plugin you need has to be enabled in the Plugins window.

## Combat character

1. Add `MHCombatComponent` to a Character Blueprint.
2. Make a montage section for each attack in the combo.
3. Bind `On Attack Started` and play the section that matches `ComboIndex`.
4. Put a `Madhorse Melee Window` notify state over the frames where the attack should do damage.
5. Put a `Madhorse Attack Finished` notify at the end of each attack.
6. Send the attack press to `Request Attack`. With Enhanced Input use `Started`. `Triggered` fires every frame while the key is held, so the combo would keep chaining by itself.
7. Block press goes to `Start Blocking` and release to `Stop Blocking`. With Enhanced Input connect both `Completed` and `Canceled` to `Stop Blocking`, otherwise the block can stay on.
8. Send the dodge press to `Try Dodge`. The component takes the stamina and ignores damage for `DodgeDuration`. The dodge movement and animation go on `On Dodge Started` and `On Dodge Finished`.

The hit trace goes from the `weapon_base` socket to `weapon_tip` on the character's own mesh (`GetMesh()`). Sockets on a weapon mesh attached as a separate component are ignored. If one of the sockets is missing, or the owner isn't a Character, it traces straight forward from the actor instead. Socket names, `FallbackTraceLength` and `TraceRadius` can be changed on the component.

The trace only looks for the Pawn object type, so targets need Pawn collision with queries enabled. A target is hit at most once per attack, even if the montage has more than one melee window.

By default the component can damage any actor except its owner. Override `Can Damage Actor` in Blueprint for teams, invulnerability or friendly fire.

### Ending an attack

Suppose the player presses attack again halfway through the first swing. `Request Attack` returns true and `On Attack Queued` fires, but the first montage section should keep playing. When that attack finishes, the component checks stamina. If it can continue, `On Attack Started` gives you the next `ComboIndex`. Play the new section there; the first section is index 0.

Every attack that starts has to end in one of two ways:

- the montage ends normally and `Notify Attack Finished` gets called (the `Madhorse Attack Finished` notify already does this)
- the montage gets interrupted, for example by a hit reaction or another montage, and you call `Cancel Attack`

If neither happens the component stays in the attack: stamina stops regenerating and block and dodge get rejected. Damage is only checked between the begin and end of `Madhorse Melee Window`.

End each attack only once. The `Madhorse Attack Finished` notify already calls `Notify Attack Finished`, so don't call it again from the montage's On Completed or On Blend Out, or it ends the next attack too early. When the next attack starts, jump to its section or stop the old montage, so notifies left in the old attack can't fire during the new one.

## Behavior Tree AI

1. Make a Blackboard with `TargetActor` (Object), `LastKnownLocation` (Vector) and `HasTarget` (Bool).
2. Make a Behavior Tree that uses it.
3. Make a Blueprint child of `MHEnemyAIController` and set the Behavior Tree on it.
4. In the enemy Character Blueprint set `AI Controller Class` to that controller. `Auto Possess AI` has to match how the enemies get into the level, for example `Placed in World or Spawned` if you have both.
5. Override `Is Hostile Target` if you have teams or factions. By default the enemy targets every actor it sees except its own pawn, so other enemies are targets too.

When the enemy sees a target, the controller sets `TargetActor`, `LastKnownLocation` and `HasTarget`. When it loses sight it keeps the target for `ForgetTargetDelay` seconds and `HasTarget` stays true during that time as well. So `HasTarget` doesn't tell you if the enemy can see the target right now.

After the delay `TargetActor` is cleared and `HasTarget` goes back to false, but `LastKnownLocation` keeps its value. The controller only sets these keys and the focus and never moves the pawn, so chasing and searching have to be done in the Behavior Tree. For movement you also need a Nav Mesh Bounds Volume in the level.

## Combat HUD

1. Make a Widget Blueprint with `MHCombatStatusWidget` as parent class.
2. Implement `Health Changed`, `Stamina Changed`, `Attack Started` and `Death`.
3. Create the widget with the player controller as owner.
4. Add it to the viewport or player screen.

On construct the widget finds the combat component on the owning pawn, binds to it and calls `Health Changed` and `Stamina Changed` right away, so the bars start with the right values. It unbinds on destruct.

It doesn't follow the pawn by itself. After a respawn or possess, or if the widget was created before the player had a pawn, call `Bind To Combat Component` with the new pawn's component. Passing None just unbinds.
