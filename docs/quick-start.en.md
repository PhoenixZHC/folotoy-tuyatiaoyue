# Cloud Post 2.12.0 · Quick start

[中文](quick-start.zh-CN.md) · [Launch the offline player](../dist/CloudPost.html) · [Watch the first delivery](../dist/first-flight-en.mp4)

Download the HTML file using **Download raw file** on GitHub, then open it locally. Both device models use the same firmware. The [full image](../dist/cloudpost-full.bin) at `0x0` overwrites saved data. The [app image](../dist/cloudpost.bin) at `0x10000` requires a matching bootloader and [partition table](../partitions.csv).

## Pick a language

Open the HTML file in Chrome or Edge. Click **English** below the title. On AI Passport, press **Up** once from the first row, then **OK**. Press **Down** to highlight Routes. Both languages share all progress on the device. When local storage is available, returning to the same build at the same path in the same browser restores your last snapshot. Reloading during flight pauses the game. Press OK to resume. A green disk means saved. A red disk means storage is unavailable. Clearing site data removes your progress. Click the disk on the home screen to export your settings and completed runs before changing browsers. Choose Import on the new browser and confirm. In-flight snapshots require the same build.

## Sound

In the browser, click **Sound** at the top right first. Open **Settings** from the title screen. Press **OK** on **Music** or **Effects** to switch either one on or off without changing its volume.

- Select **Master**, **BGM vol** or **FX vol** and press **OK**. While the row is green, use **Up** to raise the level and **Down** to lower it. Hold to repeat. Press **OK** again to save. Each spans 0–100 in steps of 10. Defaults are 80, 70 and 80. Master at zero silences everything.
- Select **Tracks**, press **OK** and use **Up** and **Down** to cycle through 15 tracks. Press **OK** to leave. Preview uses your music settings.
- The [offline listening room](../dist/Music.html) has its own volume control. Switch it to English and try playing the shield, shield pop and damage effects over a track.

## Fly

- Choose Routes to deliver mail or Endless to chase your height record. The courier bounces automatically. Move right on the first jump.
- **Up** steers left and **Down** steers right. In the browser use the left and right arrows, or hold the corresponding buttons. You can also hold the left or right half of the game screen and slide across to reverse. Fly past either edge to reappear on the other side. Press **OK** or Enter to pause.
- On Motion hardware, hold the device steady at startup, then tilt it left or right. Buttons take priority. Toggle Tilt off and back on in Settings to recalibrate. If the sensor disconnects, press OK to resume with buttons.
- Tilt sensitivity starts on High for new saves. After two losses with tilt, press Up from Retry, then OK to open Sensitivity. Press OK to cycle through High, Low and Mid. Choose Results to return and retry. You can also change this in Settings on the home screen. [See the screens](../dist/evidence/sensitivity.png)

## Land and collect

Green ledges are safe, blue ledges move, springs launch you higher and purple updrafts carry you up. Cracked pink ledges bounce you once, then shatter. Steer toward another ledge on the way up. Wings lift you automatically. You start a route with two hearts.

**The blue bubble absorbs one hit.** Pick up the blue heart shield. A matching frame appears around your hearts. When a storm or a guard hits you, the shield shatters and your hearts and streak stay intact. You can carry one shield. It cannot save you from a fall or lava. [Compare the same jump with and without a shield](../dist/shield.gif).

Route 1 has 47 red stamps and eight power-ups on the main path. Collect 10 stamps to light up the gold star. Even landing on the edge of a platform picks up its red stamp. You can still finish the route if you miss the stamp goal. [Replay the timing in slow motion](../dist/StampFlight.html) · [See the counter change](../dist/evidence/stamp-star.png)

Aim for the gold strip on a higher platform to build a streak. Every third precise landing pulls in nearby stamps for five seconds. Every sixth also grants a shield. A missed center, a return to an old ledge or taking damage breaks the streak. An active magnet lasts until its yellow timer runs out.

When the balloon appears, land on its striped basket from above. Flying past it won't deliver the letter. Landing earns one star. Meet the stamp goal for another and finish without damage for the third. Each route keeps your best result from a single run. Endless has no finish line.

## Maps and trials

Each [map](../dist/evidence/maps.png) shows five routes. Use Up or Down to move the courier. The gold sign marks your route. The card below shows your stars, target height and stamp goal.

Choose **Club & trials** on the home screen, press Up twice, then OK. [See the trials](../dist/trials.png)

- **Duel** lets you practice against any of the twelve guards. Move under the guard and ease off, level the device or reverse. The green arrow signals a clear shot. Move and brake again to reload. Deliver route 60 to unlock [Boss rush](../dist/rush.mp4). Your hearts carry over between fights. Each guard gives you a fresh shield.
- **60s sprint** requires reaching 1,800 at least once and surviving the full minute. In **Lava chase**, keep your feet above the rising lava. **One heart** ends on the first unshielded hit.
- In **Bullseye**, land on the gold strips. **Power party** grants a new bonus every six seconds. Duel and Boss rush save your fastest wins. Sprint keeps your best winning score. The other four trials save your high score when the run ends. Quitting from pause does not set a trial record.

## Chain your jumps

[Watch two beetles on route 6](../dist/beetles.mp4). Land on the flying beetle under a gold arrow. Cross the right edge to reach the second one on the left. Stomp again within 2.25 seconds to bounce higher. Beetles pay up to four stamps per stomp.

Gold rings and an ascending scale mark precise landings. Every third hit refills a piercing shot and every tenth gives two. Get double points for five seconds at 15, a rainbow trail with stronger stamp attraction for four seconds at 20, and five seconds of rapid fan shots and damage protection at 30. At 50 you get three stamps. These rewards repeat at multiples of each target.

## Face a sky guard

On every fifth route, line up below the guard to throw paper planes automatically. Move out of the red dashed lanes before they light up. At half health the music speeds up. Watch the next attack for a change of pattern. Planes deal double damage while a gold star shines above the guard. A locked basket bounces you back. Defeat the guard to open it and earn a shield and three stamps. A streak of three speeds up your shots. Gold stamps give you six seconds of three-way fire.

Belts push you sideways. A red platform turns into dashes when it flips away. Aim near the end of a seesaw for extra height. Bounce three times on the charging ledge to launch. Linked ledges disappear together. Sparkles reveal hidden platforms as you approach. Magnetic arrows show which way you will drift.

[Watch route 5](../dist/guardian.mp4) · [See the new platforms](../dist/challenge.gif)

## Take a shortcut

[Watch the pickups](../dist/rewards.gif). A gold stamp is worth three stamps and grants six seconds of fan shots. Coins give one stamp and show the points earned. Watch for the three lights on countdown platforms. Jump on a purple gate to teleport. Steer during rocket and rotor flight. Boots have three charges. A stronger spring keeps the charge. The red buckle marks a packed parachute. It opens automatically when you fall. Gold bands around your hearts mark five seconds of invincibility. Stomp enemies from above. Avoid black holes, vortices and electrified jellyfish.

The [blue clock](../dist/clock.gif) slows moving platforms, birds and guards to half speed for six seconds. You jump and steer at normal speed. The six segments in the top right disappear one per second. The last one turns gold. Dodge the red crosses in guard attacks.

Endless has a random bonus section every 1,000 units of height. Every three precise landings raises your score multiplier, up to 5x. Open Club & trials for the local top five, stamp album, awards and wardrobe.

### Wardrobe

The top row shows the outfit, scarf, pack, trail and landing effect. Use Up and Down to move the gold frame. A check marks what you wear. You can preview locked items and see your progress below. Press OK to wear an available item or keep the current one and advance. Select the return arrow on the far right and press OK to leave early. Confirmed choices stay saved.

![Wardrobe controls](../dist/evidence/wardrobe.png)

[Power-ups in motion](../dist/powers.gif) · [Outfits](../dist/evidence/outfits.png)

![Bilingual screens](../dist/languages.png)
