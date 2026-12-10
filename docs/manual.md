# The Fractolian Companion

*A guided tour of a fractal oscillator, for the curious musician*

Written for Fractolian 2.7.1, a 24 HP oscillator module for VCV Rack 2.

---

## Contents

1. [A Word Before We Begin](#a-word-before-we-begin)
2. [Making a Sound in Two Minutes](#making-a-sound-in-two-minutes)
3. [What Is a Fractal, and Why Would It Sing?](#what-is-a-fractal-and-why-would-it-sing)
4. [A Map of the Panel](#a-map-of-the-panel)
5. [The Four Sources: A, B, C and D](#the-four-sources-a-b-c-and-d)
6. [The Fourteen Formulas](#the-fourteen-formulas)
7. [The XY Pad and the Art of Blending](#the-xy-pad-and-the-art-of-blending)
8. [The Two Windows: SOURCE and OUTPUT](#the-two-windows-source-and-output)
9. [ZOOM, POSITION and Their Slews](#zoom-position-and-their-slews)
10. [ROUGH and SMOOTH](#rough-and-smooth)
11. [MORPH X and MORPH Y](#morph-x-and-morph-y)
12. [TUNE, OCTAVE, GLIDE and LEVEL](#tune-octave-glide-and-level)
13. [Control Voltage, or Letting Other Modules Turn the Knobs](#control-voltage-or-letting-other-modules-turn-the-knobs)
14. [Many Voices at Once](#many-voices-at-once)
15. [Presets: STORE, the Preset Picker and RECALL](#presets-store-the-preset-picker-and-recall)
16. [The Right-Click Menu](#the-right-click-menu)
17. [On Thrift: Keeping the CPU Happy](#on-thrift-keeping-the-cpu-happy)
18. [When Things Seem Wrong](#when-things-seem-wrong)
19. [A Short Reference Card](#a-short-reference-card)

---

## A Word Before We Begin

There is a particular pleasure in taking a thing apart to see how it works, and an even greater one in discovering that the thing is simpler inside than it looked from outside. I hope this guide gives you a little of both.

Fractolian is an oscillator. That is to say, it produces a repeating wave, and a repeating wave, played fast enough, is heard as a musical note. So far there is nothing unusual here; VCV Rack is full of oscillators, and the humble sine wave has been doing honest work since long before any of us arrived.

What makes Fractolian different is *where its waves come from*. Rather than drawing a tidy sine, a ramp or a square, it grows its waves from fractals: shapes built by applying one simple rule over and over again, at smaller and smaller scales, until the result is rich with detail. It grows four such waves at once, lets you blend between them on a pad, and then lets you take a magnifying glass to the blend and play only the part you like.

You do not need to understand any mathematics to use it. Turn things and listen; that is always the best first lesson. But if you *are* the sort of person who likes to know why a thing sounds the way it does (and since you are reading a manual, I suspect you are), I will explain as we go, and I promise to keep the equations in their cages.

## Making a Sound in Two Minutes

Before the explanations, a sound. It is a poor guide who makes you sit through a lecture before letting you touch anything.

1. Add Fractolian to your patch from the module browser.
2. Connect the **OUT** jack, at the bottom right, to an audio output module (or to a mixer feeding one). You will hear a steady note: middle C, which musicians call C4, at about 261.6 Hz.
3. Connect a pitch cable, from a MIDI-to-CV module or a sequencer, to the **V/OCT** jack under the **TUNE** knob. Now the note follows your keyboard or sequence.
4. Drag the orange ring around the **XY pad** at the top left. The tone changes character as you move toward each corner.
5. Turn **ZOOM** up a little and then sweep **POSITION**. You are now listening to a magnified piece of the wave, and moving the magnifying glass along it.
6. Click the circular-arrow button beside any of the letters **A**, **B**, **C** or **D**. That corner grows an entirely new wave.

That is the whole instrument in miniature. Everything that follows is detail, and the detail is where the fun is.

## What Is a Fractal, and Why Would It Sing?

The word *fractal* was coined in 1975 by the mathematician Benoit Mandelbrot, from the Latin *fractus*, meaning broken. He needed a name for a family of shapes that mathematicians had been encountering, and generally regarding with suspicion, for about a century: shapes that stay rough no matter how closely you look at them.

Consider a coastline. From an aeroplane it is a wiggly line. Walk along the beach and every bay turns out to have smaller bays inside it; crouch down and every rock has its own little inlets and headlands. A smooth curve, by contrast, looks straighter and straighter the more you magnify it; that is, in essence, what the word *smooth* means. A fractal never straightens out. Each magnification reveals a fresh supply of wiggles, often looking much like the wiggles you started with.

The marvellous thing is how *little* it takes to make one. Here is a recipe you could follow with a pencil:

> Draw a straight line. Find its midpoint and nudge it up or down by a random amount. You now have two shorter lines. Find *their* midpoints and nudge each, but by a smaller amount. Repeat, with smaller nudges each time, until you are tired.

The result looks remarkably like the silhouette of a mountain range. And the single number that decides how much smaller each new nudge should be, which is to say how quickly the detail fades as the scale shrinks, decides whether you get gentle rolling hills or jagged alpine peaks.

Now, a wave is just a shape traced out over time, and a sound is just a wave repeated quickly. If we take one of these fractal mountain ranges, join its two ends so that it can repeat seamlessly, and play it a few hundred times per second, we hear a note. The large-scale shape of the mountain decides the fundamental character of the tone; the small-scale wiggles become its upper harmonics, the fizz and grain and brightness. A fractal, being detailed at every scale, is rich in harmonics at every scale. That is why it sings, and why it sings so differently from a sine wave, which has no detail at all.

Fractolian does exactly this, with one important courtesy: it is careful about the very finest wiggles. Detail that is too fine to be played at a given pitch would fold back as a harsh, inharmonic whine called *aliasing*. So Fractolian keeps several versions of every wave, each with progressively less fine detail, and plays the one suited to the note. High notes get the simpler versions; low notes get the full mountain range. You will not normally notice this happening, which is exactly as it should be.

## A Map of the Panel

It helps to have the lay of the land before setting out. Fractolian's 24 HP panel divides naturally into a left side and a right side, with a strip along the bottom.

**Left side, top to bottom**

- A strip of three buttons: **Center**, **Auto lvl** and **A/B**.
- The **XY pad**, a square with a corner labelled for each of A, B, C and D, each showing a percentage.
- Four **source rows**, one each for **A**, **B**, **C** and **D**. Each row has a randomize button, a trigger jack, a seed number and a formula picker.
- The **MORPH X** and **MORPH Y** knobs, side by side.

**Right side, top to bottom**

- The **SOURCE** window, showing the wave the four sources make together, and the piece of it you are hearing.
- The **OUTPUT** window, showing the actual signal leaving the module.
- A row of four knobs: **ZOOM** (with its small **SLEW** knob), **POSITION** (with its small **SLEW** knob), **ROUGH** and **SMOOTH**.
- A row of four more: **TUNE**, **OCTAVE**, **GLIDE** and **LEVEL**.

**Bottom strip, left to right**

- **STORE**, the **preset picker**, and **RECALL**.
- Two tiny lights: yellow and red.
- A voice count, such as **1 ch**, and the **OUT** jack.

Every large knob has the same little family beneath it: a number display showing its current value, a small knob (the *attenuverter*, of which more later) and a jack labelled **CV**, or **V/OCT** in the case of TUNE.

A few habits apply all over the panel, and are worth learning once:

- **Click any number display** to type an exact value.
- **Hold Shift while dragging** a knob, the pad or the SOURCE window for very fine control.
- **Hover over anything** and Rack will show a tooltip with its full name and precise value.
- **Undo** (Ctrl+Z, or Cmd+Z on a Mac) works on the pad, the knobs, seed changes, formula choices and preset selection.

## The Four Sources: A, B, C and D

At the heart of Fractolian are four independent wave-growers, called A, B, C and D. Each has its own row beneath the pad, and each row, reading left to right, contains:

- **The letter** itself, in that source's colour.
- **The randomize button** (the circular arrow). Click it and that source grows a brand-new wave, with a new seed and, normally, a new formula too.
- **A trigger jack.** Send it a trigger or gate from another module and it does exactly what the button does. A gate that stays high counts only once; it must fall and rise again to trigger another.
- **The seed number.**
- **The formula picker**, showing a short name such as *Harm.* or *Julia*.

### Seeds, or how to be random on purpose

Every fractal recipe above contains the word *random*: nudge the midpoint by a random amount. But a computer, being a machine of strict habits, cannot truly be random. What it can do is follow a long and very scrambled sequence of numbers that *looks* random to anyone who does not know the trick. The **seed** is the number that says where in that sequence to start.

This sounds like a limitation, and it is actually a gift. The same seed with the same formula always grows exactly the same wave, on any computer, today or ten years from now. A seed is therefore a sort of name for a wave. If you find one you love, note its seed, and it is yours forever. And because there are nearly ten million seeds for each of fourteen formulas, you are unlikely to run out.

You can change a seed in several ways:

- **Click the randomize button**, or trigger its jack, for a fresh random seed. It is always different from the one before. Unless you have switched it off in the right-click menu, the button also picks a different formula for that source at the same time, so each press is a genuine surprise. (See [Randomize also picks a formula](#randomize-also-picks-a-formula).)
- **Drag up or down** on the seed number to step through neighbouring seeds one at a time. Hold **Shift** to step by 100. Neighbouring seeds are not similar waves, by the way; seed 1000 and seed 1001 are as unrelated as two strangers who happen to live next door.
- **Hover over the seed and press the Up or Down arrow keys** to step, again with **Shift** for steps of 100.
- **Click the seed without dragging** to type an exact number. New seeds run from 1 to 9,999,999, which is seven digits.

If you open an old patch that used a longer seed from an earlier version, it is kept and plays exactly as before. It is merely shown in slightly smaller figures, so that it fits.

Seeds belong to the whole module, not to individual voices: when Fractolian plays a chord, every note is made from the same four waves.

### What happens when you change one

Growing a wave takes a little computation. Not much, but more than can be done in the brief instant between one audio sample and the next. So Fractolian grows new waves in the background, off to one side, while the old ones carry on playing. When the new wave is ready, it fades in over about 15 milliseconds, quickly enough to feel instant and smoothly enough not to click. While this preparation is going on, the small **yellow light** at the bottom of the panel glows.

## The Fourteen Formulas

Click the formula picker on any source row to choose how that source grows its wave. The picker shows a short name; the menu shows the full one. Each source can use a different formula, and much of Fractolian's character comes from setting two very different formulas against each other on the pad.

A new Fractolian starts with **Harmonic** on A, **Tent** on B, **Julia** on C and **Mandelbrot** on D.

Here is the family, with a little history, since every one of these ideas has a story.

**Midpoint** (*Mid.*) is the pencil recipe from earlier: start with a single peak, then repeatedly split every line at its midpoint and nudge the new point, with each round of nudges smaller than the last. It is the oldest trick in computer landscape-making, and it gives craggy, organic waves with a strong sense of a single rise and fall. It is also the formula with which Fractolian's earliest ancestor began.

**Smooth fBm** (*fBm*) stands for *fractional Brownian motion*, a mathematical idea Mandelbrot and John Van Ness described in 1968. Fractolian's version starts from a simple, round fundamental and then lays smooth random undulations on top, each layer twice as busy as the one before and quieter by a set proportion. Think of a long ocean swell with smaller waves riding on it, and ripples on those. The results are warm and flowing.

**Ridged fBm** (*Ridged*) is the same recipe with one twist: every layer of undulation is folded over on itself, so that its smooth tops become sharp creases. Landscape artists use this to make mountain ridges, hence the name. In sound it gives a harder, more nasal and buzzing edge.

**Harmonic** (*Harm.*) is a fractal built from music's own building blocks. On top of the fundamental it adds cosine waves at 2, 4, 8, 16, 32 and 64 times the frequency (each an octave above the last), each starting at a randomly chosen point in its cycle and each quieter than the one below. Because everything is an octave of everything else, it tends to sound the most conventionally *musical* of them all, like an organ with unusual stops pulled.

**Tent** builds the same octave tower as Harmonic but from triangle shapes rather than smooth cosines. A triangle carries its own little family of harmonics, so the result is brighter and more reedy.

**Takagi** is a curious and rather beautiful object. In 1903 the Japanese mathematician Teiji Takagi described a curve made by stacking triangle waves, each twice as fast and half as tall as the last, all aligned to start together. The result is continuous everywhere yet has a sharp corner at every point, which was a startling thing to show at the time. It is sometimes called the *blancmange curve*, after the wobbly pudding it resembles. Here the triangles share one random alignment, which keeps the stack orderly, and ROUGH decides how much shorter each one is than the last. The result is a distinctly glassy, stepped brightness.

**Fibonacci** (*Fibo.*) takes its harmonics not from doubling but from the famous sequence that Leonardo of Pisa, called Fibonacci, popularized in 1202: 2, 3, 5, 8, 13, 21, 34, 55, in which each number is the sum of the two before it. Unlike octaves, these numbers do not all agree with one another musically, so the tone has a faintly bell-like, slightly *off* quality that some people find irresistible.

**Brownian** (*Brown.*) is named for Robert Brown, a botanist who in 1827 watched pollen grains in water through a microscope and saw them jiggling about for no apparent reason. It took Albert Einstein, in 1905, to explain that the grains were being jostled by invisible water molecules. Fractolian's Brownian source takes a random walk (one step up or down, then another, then another, two thousand times over), tilts it so that it ends where it began, and adds it to the fundamental. It is the noisiest and most restless of the formulas, full of grit.

**Julia** reaches into the complex plane, the strange two-dimensional number system where Gaston Julia did his celebrated work in 1918, decades before anyone could draw the shapes he was describing. A Julia set is the boundary between the starting points that, under a simple repeated squaring rule, fly off toward infinity and those that stay politely at home. Fractolian traces a circle through that territory and, at each point along it, measures how quickly the rule runs away. The tally becomes the wave. Where the circle passes near the boundary, things get intricate. The seed picks which of four classic Julia shapes to explore, and where the circle goes.

**Mandelbrot** (*Mandel.*) is Julia's more famous cousin. The Mandelbrot set, which Mandelbrot's computer pictures made world-famous around 1980, is in a sense a map of *all* the Julia sets at once. Here the circle is traced across the edge of its great heart-shaped body, where the most elaborate filigree lives. These two complex-plane formulas tend to give some of the most surprising, vocal and electronic timbres of the family.

Whatever the formula, Fractolian tidies the result before using it: each wave is centred so that it has no lopsided offset, and scaled so that all of them play at about the same loudness. You can therefore blend a meek formula with a wild one without the wild one shouting over its neighbour.

Four more formulas joined the family in version 2.6.0. They come at the end of the list, so patches made before then keep exactly the formulas, and the sound, they always had.

**Weierstrass** (*Weier.*) honours Karl Weierstrass, who in 1872 presented to the Berlin Academy a function that was continuous everywhere and yet had no definite slope *anywhere*: a curve made entirely of corners, too crinkled to draw a tangent to at any point. Mathematicians of the day were scandalized; one of them famously turned away "in fear and horror" from such monsters. Weierstrass built his curve by stacking cosine waves whose frequencies multiply by a fixed number each time. Fractolian multiplies by three, laying harmonics at 3, 9, 27, 81 and so on times the fundamental, each at a random phase and each quieter than the last. Since three is odd, only odd harmonics appear, and odd harmonics are what give a clarinet its hollow, woody quality. Expect something hollow and bright, rather like a reed in a cathedral.

**Koch snowflake** (*Koch*) is the shape Helge von Koch described in 1904: start with a triangle, raise a smaller triangle on the middle third of every side, then do the same to every new side, and so on forever. The result has an infinitely long edge enclosing a perfectly finite area, which is the kind of thing that keeps mathematicians cheerful on long evenings. To turn a snowflake into a sound, Fractolian imagines a point walking once around its outline and listens only to how far left or right it is at each moment. The seed decides how large each bump is and whether it points outward (usually) or inward (occasionally), and ROUGH decides how pronounced the bumps are overall. The tone tends to be round at heart with a crisp, crystalline fringe.

**Burning Ship** (*Ship*) is a close relative of the Mandelbrot set, discovered by Michael Michelitsch and Otto Rössler in 1992. It uses the same squaring rule with one small act of vandalism: before each squaring, any negative parts of the number are made positive. That tiny change turns the Mandelbrot set's elegant curves into something that looks, astonishingly, like a burning galleon with its masts and rigging ablaze. As with Julia and Mandelbrot, Fractolian traces a circle across the shape and measures how quickly each point escapes. Because some circles would cross nothing but empty sea, the seed tries six circles and keeps the busiest one, so no seed comes out dull. Its timbres are among the harshest and most metallic in the module.

**Cantor staircase** (*Cantor*) is built on the set Georg Cantor described in 1883: take a line, remove its middle third, remove the middle third of each remaining piece, and continue forever, leaving a dust of points. The *staircase* (sometimes called the devil's staircase) is a curve that climbs only on that dust and lies perfectly flat everywhere else. It manages to rise from bottom to top while being level almost everywhere, which sounds like a contradiction but is not. Fractolian subtracts the staircase's overall slope, leaving a wave made of flat plateaus joined by sudden little climbs, and the seed tilts how much each level of the staircase contributes. The result is stepped, gritty and faintly digital, like a sample played back with too few bits, but with a fractal logic to its steps.

## The XY Pad and the Art of Blending

Four waves are all very well, but we have only one output. The XY pad decides how much of each to use.

Picture the pad as a small square field with a source standing in each corner: **A at the top left, B at the top right, C at the bottom left and D at the bottom right**. The orange ring is you, standing somewhere in the field. The closer you stand to a corner, the more of that corner's wave you hear. Stand exactly in a corner and you hear that source alone; stand in the very centre and you hear all four in equal measure, 25% each. The percentages printed in the corners of the pad tell you the current mixture at a glance.

(If you enjoy precise statements: horizontal position blends left against right, vertical position blends top against bottom, and the two are combined by multiplication, so the four percentages always add up to 100%. The technical name for this is *bilinear interpolation*; the friendly name is *blending*.)

To move around the pad:

- **Click anywhere** on it to jump there, then **drag**.
- **Hold Shift and drag** for very fine movement. Shift-clicking does not jump, so you can make delicate adjustments from where you already are.
- Click **Center**, above the pad, to return to the exact middle.

You will notice two markers on the pad. The **orange ring** is where the knobs have put you. The small **cyan dot**, with its faint crosshairs, is where you actually *are*, once any control voltage has had its say. Without CV the two sit together. With an LFO patched into MORPH X, say, you will see the cyan dot wander while the ring stays where you left it. The pad's corner percentages follow the cyan dot, since that is what you are hearing.

Blending is not quite the same as playing two notes at once. The four waves are added *as shapes* before they are played, so the result is a single new wave, not a chord. Move between a smooth formula and a rough one and you hear one tone gradually growing rougher, rather than two tones fading across each other.

## The Two Windows: SOURCE and OUTPUT

At the top right are two small screens, stacked one above the other.

**SOURCE**, on top, shows the blended wave: one complete cycle of whatever mixture of A, B, C and D the pad currently describes. Over it lies a lightly shaded band with orange edges. That band is the **window**: the part of the wave you are actually listening to. With ZOOM at 1x the window covers everything; zoom in, and it narrows. The figure at the top right of SOURCE, such as **1.00x**, is the current zoom.

You can **click or drag in the SOURCE window** to move the window. It is the same as turning the POSITION knob, but rather more intuitive, since you can see what you are aiming at. **Shift-drag** for fine adjustment.

**OUTPUT**, below, is an oscilloscope showing the real signal leaving the module, after everything (zoom, smoothing, level and any control voltage) has done its work. It always shows **CH 1**, the first voice. Its scale changes by itself among **±1 V**, **±2 V** and **±5 V** so that the trace stays a sensible size, and the current scale is shown at the top right. It draws even when OUT is unpatched, as long as the module is on screen, so that you can see what you would hear.

How often these two windows redraw is a matter of taste and economy; see [Waveshape preview](#waveshape-preview) in the menu section.

## ZOOM, POSITION and Their Slews

Here is where Fractolian becomes something more than a wave blender.

Recall that a fractal reveals new detail when you magnify it. **ZOOM** is the magnifying glass. At **1x** (fully anticlockwise) you play the whole blended wave. Turn it up and you play a smaller and smaller piece of it, stretched out to fill an entire cycle: at **2x** you play half the wave, at **8x** an eighth, and so on up to **64x**. Since a fractal is detailed at every scale, the zoomed-in piece is not just a blown-up blur. It is a new wave in its own right, often with a completely different character from the whole.

**POSITION** decides *where* the magnifying glass sits, from the very beginning of the wave (0) to the very end (1). It wraps around, so a window near the end can overlap the start. At 1x POSITION has nothing to choose between, since the window already covers everything. The more you zoom, the more POSITION matters.

The combination is, to my mind, the most rewarding thing on the panel. Zoom in to 8x or 16x and slowly sweep POSITION, and you will hear the tone travel through a whole landscape of timbres, each one hidden in a different valley of the same fractal. It is very like flying low over the mountain range we drew at the start.

The number display under ZOOM shows the magnification (for example **4.000x**); under POSITION it shows a value from **0.00000** to **1.00000**.

### The two SLEW knobs

Beside ZOOM and POSITION sit two small knobs, each labelled **SLEW**. They control how *unhurried* those two controls are. When you turn ZOOM or POSITION (by hand or by CV), the sound does not leap to the new setting but travels there, and the SLEW knob says how long the journey takes.

- **Zoom SLEW** runs from 0 to 1000 ms, starting at 35 ms.
- **Position SLEW** runs from 0 to 5000 ms (five seconds), starting at 80 ms.

Short slews keep the controls lively and responsive. Long slews turn even a sudden knob twist or a stepped sequencer into a slow, gliding morph. Hover over a slew knob to see its exact value.

### How the window moves: Scan, Bend and Crossfade

How, exactly, should the window travel from one position to another? There are three answers, chosen from **Position motion** in the right-click menu. Each sounds quite different, and none is *correct*; they are three instruments for three purposes.

- **Bend** (the default) treats the wave as a tape and the window as a playback head being dragged along it. As in the old days of tape, dragging the head quickly makes the pitch sag a little, rather the way a record slows when you put your finger on it. Fractolian also limits how quickly the window may move when the wave is changing sharply, which keeps big moves smooth rather than smeared. Small, slow moves sound almost exactly like Scan; large, quick ones have a pleasantly physical swoop.
- **Scan** simply glides the window to its new position at the rate the Position SLEW knob sets, with the pitch held perfectly steady. It is the purest and most predictable of the three, and the best for precise modulation.
- **Crossfade** does not travel at all. It *jumps*: it brings up the new window while fading out the old one, over the Position SLEW time (at least 12 ms). The places in between are never heard. Use this when you want to step between distinct timbres, for instance from a sequencer, without the sweep.

Your choice is saved with the patch and with each preset.

### Auto lvl and A/B

The strip above the pad holds two switches that concern the zoom.

**Auto lvl** (automatic level) is **on** by default. Zooming in on a fractal can change its loudness considerably. A tiny piece of a gentle slope may be very quiet; a tiny piece of a cliff may be enormous. With Auto lvl on, Fractolian measures each region of the wave in advance and adjusts the volume as you zoom, so the result stays at a steady, usable level. It eases in over the first doubling of zoom and has no effect at all at 1x. Turn it off if you would rather hear the honest, unadjusted loudness of each region: dramatic, though sometimes very quiet and sometimes very loud.

**A/B** is a comparison switch, in the tradition of the A/B buttons found on studio equipment. When it is **lit** (the default), you hear the zoom and position exactly as set. When it is **dark**, Fractolian temporarily ignores ZOOM and POSITION and plays the whole, unzoomed wave instead, so you can hear just what your zooming has done. Switch back and forth while listening. Despite the similar letters, it has nothing to do with sources A and B; *A* and *B* here simply mean *this* and *that*.

## ROUGH and SMOOTH

These two knobs sound like opposites, and in a way they are, but they work at very different stages and are worth understanding separately.

### ROUGH

**ROUGH** (roughness, 0 to 1, starting at 0.68) reaches all the way back into the recipe that grows the waves. You will remember that each fractal is built in layers, each finer than the last, and that one number decides how strong each finer layer is compared with the one before. ROUGH is that number.

- Near **0**, the finer layers vanish and every formula collapses toward a simple, rounded tone: mostly the fundamental. (Most of the formulas are built on a gentle cosine for exactly this reason, so that they keep a clear pitch even with no roughness at all.)
- Near **1**, the fine layers are nearly as strong as the coarse ones, and the waves become jagged, buzzy and full of high harmonics.

Because ROUGH changes the recipe, changing it means growing all four waves again. That happens in the background, as with a new seed (watch for the yellow light), and the new waves fade in smoothly. For the same reason ROUGH is shared by all voices and is best moved slowly. It is a wonderful thing to sweep gently by hand or with a slow LFO; it is not built for audio-rate modulation.

### SMOOTH

**SMOOTH** (smoothing, 0 to 100%, starting at 25%) acts at the very end, on the finished sound. It is a gentle low-pass filter: it softens the highest harmonics, as a cloth over a loudspeaker would. What makes it unusual is that it **follows the note**. On a high note it sits higher; on a low note it sits lower, so a given setting sounds equally soft across the whole keyboard rather than muffling the bass and ignoring the treble.

At **0%** the filter is out of the circuit entirely. Over the first fifth of the knob it fades in. From there up to **100%** it closes steadily, until at the very top it is filtering right down at the note's own fundamental, leaving a soft, almost flute-like tone.

So ROUGH chooses how much fine detail the fractal has *in the first place*, and SMOOTH chooses how much of whatever detail there is *gets through*. A rough wave lightly smoothed and a smooth wave left unfiltered can both sound mellow, but in quite different ways. Try them both.

## MORPH X and MORPH Y

The two coloured knobs at the bottom of the left side are simply the XY pad's position in knob form. **MORPH X** moves you left and right (0 at the left edge, 1 at the right); **MORPH Y** moves you top to bottom (0 at the top, 1 at the bottom). Moving the pad turns these knobs, and turning these knobs moves the pad's ring.

Why have both? Because knobs come with CV jacks and attenuverters, and the pad does not. The knobs are where you patch modulation into the blend. Two slow LFOs at slightly different speeds, one into each, will send the cyan dot wandering in lazy loops around the pad, and the timbre with it.

## TUNE, OCTAVE, GLIDE and LEVEL

The lower right row holds the controls that every oscillator needs, though each has a small Fractolian twist.

**TUNE** sets the pitch, from 12 semitones below C to 12 above. Its number display does something helpful: rather than showing the knob's setting, it shows the **actual frequency of the first voice**, in hertz, including the effect of OCTAVE and of anything patched into V/OCT. You can therefore watch a sequence play out in numbers. If you would rather enter a pitch in semitones, right-click the TUNE knob and type it there. With TUNE centred and OCTAVE at 4, Fractolian plays C4, 261.6 Hz.

The jack beneath TUNE is labelled **V/OCT**. It follows the Eurorack and VCV standard of one volt per octave, with 0 V meaning C4. Its attenuverter starts at **100%**, which is correct tracking. Lower it to compress the pitch range, or turn it negative to play your keyboard upside down, which is better as an experiment than as a habit.

**OCTAVE** shifts the pitch in whole octaves, from 0 to 8, starting at 4. Its CV input adds one octave per volt (times its attenuverter), always rounded to a whole octave, so it is ideal for octave-jumping sequences.

**GLIDE**, sometimes called portamento, makes the pitch slide between notes rather than stepping. It runs from 0 (instant) to 5 seconds, starting at 20 ms, which is just enough to round off the edges without sounding like a slide. The knob is laid out so that most of its travel covers the short, useful times. It affects only pitch; the shape controls have their own smoothing.

**LEVEL** sets the output volume, from −60 dB (nearly silent) to −3 dB (loud), starting at **−18 dB**. At high levels a gentle soft limiter rounds off the very loudest peaks rather than letting them clip harshly. Since Fractolian scales all its waves to similar loudness, you will seldom need to touch LEVEL to balance one tone against another.

## Control Voltage, or Letting Other Modules Turn the Knobs

Every large knob has a **CV jack** and a small **attenuverter** knob beside it. The jack accepts a voltage from another module; the attenuverter says how much, and in which direction, that voltage should turn the knob.

The word *attenuverter* is a portmanteau of *attenuator* and *inverter*, and it does both jobs. At its centre (0%) it lets nothing through. Turned clockwise to **+100%** it passes the voltage at full strength; turned anticlockwise to **−100%** it passes it at full strength but upside down, so that a rising voltage turns the knob *down*. Anywhere between gives you a proportion. Every attenuverter except V/OCT's starts at 0%, so patching a cable does nothing until you turn its attenuverter up. This is deliberate: nothing in your sound changes by surprise.

Fractolian follows the usual VCV convention for how far a voltage turns a knob: **at 100%, a 10 volt change sweeps the knob through its entire travel**. In practice this means:

- A standard **±5 V LFO**, with the knob set to its centre, sweeps the control **from one end to the other**.
- A **0 to 10 V** envelope or LFO, with the knob turned fully down, sweeps it from bottom to top.
- Smaller voltages, or a lower attenuverter, give proportionally gentler movement.

The control always stays within its range; extra voltage simply holds it at the end stop.

The jacks and what they control:

| Jack under | What 10 V at 100% does |
|---|---|
| MORPH X, MORPH Y | Sweeps across the whole pad, edge to edge |
| ZOOM | Sweeps the whole zoom range, 1x to 64x |
| POSITION | Sweeps the whole wave, start to end |
| ROUGH | Sweeps roughness 0 to 1 (shared by all voices; best moved slowly) |
| SMOOTH | Sweeps smoothing 0 to 100% |
| TUNE (V/OCT) | 1 V per octave: 10 V is ten octaves |
| OCTAVE | 1 V per octave, rounded to whole octaves |
| GLIDE | Sweeps glide from zero to its longest |
| LEVEL | Sweeps level from −60 dB to −3 dB |

The trigger jacks in the A to D source rows are different: they are not CV at all but simple triggers. Each rising edge does exactly what that row's randomize button does.

*For owners of older patches:* before version 2.5.4, most of these inputs moved twice as far per volt, so an LFO tended to slam the knob into its end stops. Version 2.5.4 brought them in line with the VCV standard above. Pitch and octave were never affected.

## Many Voices at Once

Fractolian is polyphonic: it can play up to **16 voices** at once, all leaving through the single **OUT** jack on one polyphonic cable.

Ordinarily you need do nothing to arrange this. Fractolian looks at its CV inputs, and if any of them carries a polyphonic cable (a cable carrying several voltages at once, as from a polyphonic MIDI-to-CV module), it plays as many voices as the busiest cable has channels. Patch a six-channel pitch cable into V/OCT and you have a six-voice synthesizer. The figure beside the OUT jack, such as **1 ch** or **6 ch**, tells you how many voices are playing.

Each voice takes its own value from each polyphonic input, so every note can have its own pitch, its own place on the pad, its own zoom and position, and so on. A monophonic cable, on the other hand, applies equally to every voice.

Two things are shared by all voices, because they belong to the waves themselves rather than to the playing of them: **the four seeds and formulas, and ROUGH**. Every voice draws from the same four fractals; each simply looks at them in its own way.

If you want a fixed number of voices regardless of what is patched (for instance to play a single pitch as a thick unison with separate modulation on each voice), choose it from **Output voices** in the right-click menu.

## Presets: STORE, the Preset Picker and RECALL

Fractolian has its own memory of **16 presets**, kept inside the module and saved with your patch. Each preset holds a complete tone: all four seeds and formulas, every knob and attenuverter, ZOOM and POSITION and their slews, Auto lvl, the A/B switch, and the Position motion. In short, everything that makes the sound what it is.

The three controls along the bottom left work together:

- The **preset picker**, in the middle, shows the selected preset's number and name, such as **01 · Empty**, **02 · Saved tone** or **03 · Glass bells**. Click it to choose a different preset, or to give the selected one a name (type in the box at the top of the menu and press Enter). Names may be up to 48 characters.
- **STORE**, on the left, saves the sound you are hearing now into the selected preset, replacing whatever was there.
- **RECALL**, on the right, brings the selected preset back. Recalling an empty preset does nothing at all, so there is no harm in trying.

Choosing a preset in the picker does not, by itself, change the sound. It only chooses which drawer STORE and RECALL will open. This means you can select a preset, keep playing with the knobs, and decide later whether to store over it or recall from it.

The picker's menu also offers **Export all tones…** and **Import tone file…**. Exporting writes all 16 presets, their names and the sound you are playing now to a small file, which you can keep as a library or send to a friend. Importing a file replaces all 16 presets, and the sound you are playing, with those in the file. Tone files leave out the engine quality and preview settings (described next), because how much computer power to spend is a decision for whoever is listening, not for the sound.

Two related Rack features are worth knowing:

- **Initialize** (from the module's right-click menu, or Ctrl+I / Cmd+I) returns the *playing* sound to Fractolian's factory starting point, but deliberately **keeps all 16 presets, their names and the selected slot**. You need never fear losing your library to a stray keypress.
- **Randomize** (Ctrl+R / Cmd+R) presses all four randomize buttons at once: **new seeds, and normally new formulas, for all four sources**. It is a quick way to hear four fresh waves. It leaves the knobs exactly where they are, because a randomized LEVEL or OCTAVE is seldom anyone's idea of fun.

Rack's own preset system (the **Preset** submenu at the top of the right-click menu) also works, and saves everything, including all 16 internal presets.

## The Right-Click Menu

Right-click on an empty part of the panel and, below Rack's usual entries, you will find Fractolian's own. In order:

**Preset controls.** A box for naming the selected preset; **Store current tone in selected preset**; **Recall selected preset** (greyed out if that preset is empty); **Select preset…**; **Export all tones…**; and **Import tone file…**. These are the same as the panel controls described above, gathered in one place.

**Patches from older versions.** Two helpers for the change of name described under [Opening patches made before 2.7.0](#opening-patches-made-before-270): **Fix a patch made before 2.7.0…** and **Make a copy for 2.6.4 or earlier…**.

**Position motion.** **Scan**, **Bend** or **Crossfade**, as described in [How the window moves](#how-the-window-moves-scan-bend-and-crossfade). Bend is the default.

**Output voices.** **Automatic from connected poly CV** (the default) or a fixed count from **1 voice** to **16 voices**.

**Engine quality.** Two choices of sound quality against computer effort. The submenu's title tells you **Full** or **Lower CPU** at a glance.

- **Oversampling: 2x or Off.** *Oversampling* means working out the sound at twice the sample rate internally and then filtering it down, which cleans away the last traces of aliasing in very bright, high-pitched or heavily zoomed sounds. It is the better choice when you can afford it. **Off** uses about 40% less CPU and, for most notes and most sounds, is very hard to tell apart. **New Fractolians start with oversampling Off.**
- **Moving controls: Follow on every sample, or Glide between updates.** Normally Fractolian recalculates its window on every sample while ZOOM or POSITION is moving. **Glide between updates** recalculates every few samples and glides smoothly between, which saves **20 to 40% of CPU while zoom or position are moving**. It makes no difference at all to a sound whose controls are still. Only extremely fast, audio-rate modulation of zoom or position with the slews turned right down would reveal the difference, as a faint extra shimmer. Follow on every sample is the default.

<a id="waveshape-preview"></a>**Waveshape preview: 30 fps or 7 fps.** How many times per second the SOURCE and OUTPUT windows redraw. **30 fps** is smoothest; **7 fps** is lighter on your graphics, and is the default for new modules. This affects only the pictures, never the sound.

Engine quality and waveshape preview are saved with each patch, so a patch made with oversampling on will open with oversampling on.

<a id="randomize-also-picks-a-formula"></a>**Randomize also picks a formula.** A tick box, **on** by default. When it is on, each randomize button, its trigger jack and Rack's Randomize all choose a new formula (always a different one) along with the new seed. Turn it off if you have settled on your formulas and only want fresh seeds within them. It is saved with the patch.

**Reminders.** The menu ends with a few one-line reminders of the panel's habits, in case you forget them between sessions.

## On Thrift: Keeping the CPU Happy

Fractolian does a good deal of arithmetic on every sample, and a patch with many voices, or many Fractolians, can ask a lot of a computer. If Rack's CPU meter starts to climb, or you hear crackles, here is what helps, roughly in order of usefulness:

1. **Leave oversampling Off.** This is the default for new modules and saves about 40%. If you load an older patch that has it on, you will find the switch under Engine quality.
2. **Choose Glide between updates** if you modulate ZOOM or POSITION. This saves 20 to 40% while they move.
3. **Play only the voices you need.** Every voice does its own full share of the work, so eight voices cost several times what one does. If a polyphonic cable carries 16 channels but you only play four notes, set the voice count on your MIDI-to-CV module (or in **Output voices**) to match.
4. **Send ZOOM and POSITION modulation monophonically when you can.** When all voices share the same window, Fractolian can do some of the window arithmetic once for all of them. Separate polyphonic CV on ZOOM or POSITION obliges it to do that work for each voice separately.
5. **Let still things be still.** A voice whose controls are not moving does markedly less work than one whose controls are, so a slow LFO costs much less than a fast one.
6. **Do not sweep ROUGH quickly.** Each change of ROUGH means growing four new waves in the background. It is done off the audio thread, so it will not crackle, but it is wasted effort if you are only passing through.
7. **Keep the preview at 7 fps.** This eases the load on your graphics rather than on the audio, but on a busy screen every bit helps.
8. **Unplug what you are not using.** With nothing patched into OUT, Fractolian makes no sound and does almost no work. While it is on screen, it computes a single voice just to keep the OUTPUT window alive.

## When Things Seem Wrong

**I hear nothing.** Check that OUT is patched and that LEVEL is not turned right down. If the red light at the bottom of the panel is on, Fractolian could not prepare its waves; try a different seed or ROUGH setting.

**Turning a CV attenuverter does nothing.** Is a cable actually patched into the jack beside it? And is that cable carrying a changing voltage? An attenuverter scales whatever arrives, and nothing scaled is still nothing.

**My LFO only seems to do anything at one end of the knob.** Centre the knob and use a ±5 V LFO with the attenuverter at 100%, or turn the knob fully down and use a 0 to 10 V source. If the patch was made before version 2.5.4, its attenuverters may have been set for the older, stronger scaling; try turning them up.

**Changing a seed or ROUGH seems slow to take effect.** It takes a moment to grow new waves; the yellow light shows when this is happening. The fade-in is quick once they are ready.

**Notes are out of tune.** Check that the V/OCT attenuverter is at 100% (it starts there, but it may have been turned), and that TUNE is where you expect it. The TUNE display shows the real frequency of the first voice, which is a good way to check.

**The pad's ring and dot have separated.** That is not a fault. The ring is where the knobs are; the dot is where CV has taken you.

**CPU is too high.** See [On Thrift](#on-thrift-keeping-the-cpu-happy).

**I opened an old patch and it sounds different from a new module.** New modules start with lighter engine settings (oversampling Off, 7 fps preview). Saved patches keep whatever settings they were saved with, so an old patch may be on 2x oversampling. Both are correct; check **Engine quality** in the menu.

<a id="opening-patches-made-before-270"></a>**I opened a patch made before 2.7.0 and Fractolian is missing.** Rack warns about a missing module called *JingleEngleFractal/FractalXY* or *Fractolian/FractalXY*, and where Fractolian sat there is a gap. Do not save over the patch. Here is why it happens, and the cure.

Every Rack plugin carries a hidden identity card, a short ID that patches use to find it again. Until version 2.6.4, Fractolian's card still bore its early working name, *JingleEngleFractal*. Version 2.6.5 renamed it *Fractolian*, and version 2.7.0 settled on *JingleEngle*: Fractolian now lives in the JingleEngle plugin, which will one day hold all of JingleEngle's modules under one roof. Rack, a scrupulous but literal-minded clerk, treats each new name as a new plugin. The cure takes a minute:

1. Add any Fractolian to a patch (a new, empty patch will do) and right-click it.
2. Choose **Patches from older versions > Fix a patch made before 2.7.0…** and pick the old patch.
3. Fractolian writes a fixed copy beside it, ending in *(JingleEngle 2.7.0)*, and tells you where. Your original file is not touched.
4. Open the copy with **File > Open**. Every Fractolian comes back exactly as it was: seeds, formulas, presets and all.

Your own Rack presets for Fractolian are carried across by themselves the first time 2.7.0 starts. When you install 2.7.0, delete the old *JingleEngleFractal* or *Fractolian* folder from Rack's plugins folder, as the installation steps say; otherwise Rack loads both and you will see two Fractolians in the browser.

Going back to 2.6.4 or earlier, the trick works in reverse: **Make a copy for 2.6.4 or earlier…** writes a copy that the older version can open.

## A Short Reference Card

| Control | Range | Starts at | Notes |
|---|---|---|---|
| XY pad | whole square | centre | Click to jump, drag to move, Shift-drag for fine control |
| Center | button | | Returns the pad to the middle |
| Auto lvl | on / off | on | Keeps zoomed sound at a steady level |
| A/B | lit / dark | lit | Dark plays the whole unzoomed wave for comparison |
| Randomize (↻) | button + trigger jack | | New seed and (normally) new formula for that source |
| Seed | 1 to 9,999,999 | A 197703, B 50293, C 87631, D 310733 | Drag, arrow keys (Shift ×100), or click to type |
| Formula | 14 choices | A Harmonic, B Tent, C Julia, D Mandelbrot | Click to choose |
| MORPH X / MORPH Y | 0 to 1 | 0.5 | The pad's position as knobs, with CV |
| ZOOM | 1x to 64x | 1x | Magnifies a piece of the wave |
| Zoom SLEW | 0 to 1000 ms | 35 ms | How quickly zoom changes take effect |
| POSITION | 0 to 1 | 0.5 | Where the zoom window sits; click or drag SOURCE too |
| Position SLEW | 0 to 5000 ms | 80 ms | How quickly position changes take effect |
| ROUGH | 0 to 1 | 0.68 | Fine detail in the fractals; shared by all voices |
| SMOOTH | 0 to 100% | 25% | Low-pass filter that follows the note |
| TUNE | −12 to +12 semitones | 0 (C) | Display shows live frequency of voice 1 |
| OCTAVE | 0 to 8 | 4 | Whole octaves |
| GLIDE | 0 to 5 s | 20 ms | Pitch slide between notes |
| LEVEL | −60 to −3 dB | −18 dB | Output volume |
| Attenuverters | −100% to +100% | 0% (V/OCT: 100%) | At 100%, 10 V sweeps the whole knob |
| STORE / RECALL | buttons | | Save to or load from the selected preset |
| Preset picker | 16 presets | 01 | Click to select or rename; export and import |
| Yellow light | | | Preparing new waves in the background |
| Red light | | | Wave preparation failed |
| *n* ch | | | Number of voices playing |
| OUT | polyphonic, 1 to 16 channels | | The sound |

**Right-click menu:** preset controls · Position motion (Scan / **Bend** / Crossfade) · Output voices (**Automatic** / 1 to 16) · Engine quality (oversampling 2x / **Off**; moving controls **every sample** / glide) · Waveshape preview (30 / **7** fps) · Randomize also picks a formula (**on**) · Patches from older versions (fix a pre-2.7.0 patch / copy for 2.6.4 or earlier). Defaults in bold.

---

And there, I think, we may stop. You now know every knob on the panel and very nearly every reason behind it. But a manual can only take you to the edge of the map. The real exploring is done with the ears, and the fractal landscape inside Fractolian is, quite literally, more detailed than anyone could finish describing. Zoom in somewhere nobody has looked before. There is always more down there.
