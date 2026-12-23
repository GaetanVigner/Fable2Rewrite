# The Bowerstone route

The route every Fable II A/B and verify runs: a new game from the title screen, the boy, the intro, then a walk in
Bowerstone replayed from `bowerstone-walk.rec` (recorded from 215 s). Input is timed on the title's presented frames
(at most 50 ms a frame), so the route does not depend on the frame rate.

```
--any360_input_replay=<this folder>/bowerstone-walk.rec --any360_input_record_from=215
--any360_input_script=42:a/200,46:a/200,54:left/200,57:a/200,58:left/200,59:left/200,60:left/200,60.5:a/200,61:left/200,62:left/200,63:left/200,63.5:a/200,64:left/200,65:left/200,66:a/200,67:left/200,68:left/200,69:left/200,69.5:a/200,70:left/200,71:left/200,72:left/200,72.5:a/200,73:left/200,78:a/200,92:a/200,110:a/200
--any360_input_frame_cap_ms=50
```

The menu, when it loads at the usual time (screenshots every 3 s on 2 cores, 2026-12-23): the title screen from 33 s,
A at 42 s; the main menu at 45 s, A at 46 s (New Game); the two children from 48 s, left at 54 s (the boy), A at
57 s; loading from 60 s, the intro from 66 s.

The presses from 58 to 73 s repeat the menu for a load that comes up to about 15 s late (on 2 cores 5 of 20 launches
stayed on the main menu without them). Each A follows lefts, so in the menu it advances one screen, and on the
children it takes the boy. When the menu came on time they fall in the loading screen and the intro, where left and
A change nothing. The presses at 66, 78, 92 and 110 s are the route's own, unchanged.
