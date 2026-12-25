# VYNE: every feature

This is the full list of what is in VYNE 1.0.1, page by page, in the same order as the menu. For installing and the keys see the [README](README.md).

A few things to know first:

- Any row in the menu can be put on a hotkey (**Home**) or in Favourites (**Insert**).
- Press **F5** and type a word to find any feature on this list without looking for its page.
- Save your game before using anything in **Story**.
- Some rows are marked experimental in the menu. They can be switched off all at once in Settings.

**Contents:** [Quick bar](#quick-bar-f5) · [Favourites](#favourites) · [Player](#player) · [Story](#story) · [Weapons](#weapons) · [Vehicle](#vehicle) · [Spawn](#spawn) · [Teleport](#teleport) · [Time](#time) · [Weather](#weather) · [World](#world) · [Misc](#misc) · [Settings](#settings) · [Only in the quick bar](#only-in-the-quick-bar)

## Quick bar (F5)

Press F5, type a command and press Enter. Commands with a switch take `on` or `off`, or flip when you leave it out. You can also type part of any feature, vehicle, weapon or place.

All 86 commands:


### Vehicle commands

| Command | What it does | Also works |
|---|---|---|
| `spawnveh <vehicle name>` | Spawn any vehicle, jets too | `sv`, `spawncar`, `spawnvehicle` |
| `mycar <name>` | Spawn a car you saved | `savedcar`, `loadcar` |
| `savecar [name]` | Save the car you are in |  |
| `own` | Make this vehicle yours | `claim` |
| `enter` | Get in the nearest vehicle | `getin` |
| `eject` | Throw the nearest driver out |  |
| `delveh` | Delete the vehicle you are in | `dv`, `deletevehicle` |
| `clearcars` | Delete the vehicles near you | `deletecars` |
| `fix` | Repair your vehicle | `repair` |
| `clean` | Wash your vehicle, or yourself on foot | `wash` |
| `flip` | Put your vehicle back on its wheels | `unflip` |
| `fuel` | Fill the tank of your vehicle | `gas`, `petrol`, `refuel` |
| `infinitefuel [on/off]` | The tank never runs out | `inffuel` |
| `maxout` | Max out your vehicle: every part, repair, shine | `max`, `upgrade`, `fullmod` |
| `randomcar` | Random parts on your vehicle | `randomparts` |
| `mechanic` | Open the mechanic menu | `tuning`, `modshop` |
| `boost` | Shoots your vehicle forward | `nitro` |
| `engine [on/off]` | Engine on or off |  |
| `cargod [on/off]` | Your vehicle can't be damaged | `vehgod`, `godcar` |
| `neon [on/off]` | Neon lights under the car | `underglow` |
| `rainbow [on/off]` | The paint changes colour all the time |  |
| `drift [on/off]` | Drift mode |  |
| `waterdrive [on/off]` | Drive on water | `driveonwater` |
| `plate` | Write your own licence plate | `licenceplate` |

### Player commands

| Command | What it does | Also works |
|---|---|---|
| `heal` | Full health | `health`, `hp` |
| `god [on/off]` | You can't be hurt | `godmode`, `invincible` |
| `invisible [on/off]` | Nobody sees you | `invis`, `hide` |
| `fly [on/off]` | Fly mode, through everything | `noclip`, `clip`, `flymode` |
| `flyspeed <1-300>` | How fast fly mode goes |  |
| `superman [on/off]` | Fly like Superman |  |
| `freecam [on/off]` | Free camera | `camera` |
| `launch` | Throw yourself up in the air |  |
| `suicide` | Kill yourself | `die`, `killme` |
| `money <amount>` | Give yourself cash | `cash`, `givemoney` |
| `become <ped or animal name>` | Turn into it | `be`, `turninto` |
| `me` | Turn back into yourself | `unbecome`, `back`, `normal` |
| `clone` | A copy of yourself next to you |  |
| `second` | Bring the other main character here | `partner` |
| `possessed [on/off]` | You become possessed: walk, flies, voice; your look stays | `possess`, `demon` |

### Hair, clothes and mask commands

| Command | What it does | Also works |
|---|---|---|
| `wardrobe` | Everything unlocked, right here | `clothes`, `outfit`, `unlocked` |
| `barber` | Hair and makeup right here | `hair`, `salon`, `makeup` |
| `tattoo` | Tattoos right here | `tattoos` |
| `mask` | Your mask on / off | `facemask`, `maskon`, `maskoff` |

### Police commands

| Command | What it does | Also works |
|---|---|---|
| `wanted <0-6>` | Set your wanted stars | `stars` |
| `clearwanted` | Lose the police | `losecops`, `nostars` |
| `neverwanted [on/off]` | No stars and no heat | `nocops`, `nopolice` |

### Weapons commands

| Command | What it does | Also works |
|---|---|---|
| `give <weapon or type>` | Give a gun or item by name, or a whole type: smg, rifle, shotgun, sniper, pistol, mg, heavy, melee, throwable, ammo | `gun`, `weapon` |
| `giveall` | Every weapon there is | `allguns`, `allweapons` |
| `ammo` | Fill up the gun in your hand | `refill` |
| `maxammo` | All the ammo you can carry, every kind | `fullammo` |
| `infammo [on/off]` | Never reload | `infiniteammo`, `unlimitedammo` |
| `fullauto [on/off]` | Hold the shoot button, any gun |  |
| `fastshoot <1-20>` | Fast shooting speed: 1 normal, 20 instant | `shootspeed`, `firerate` |
| `telekinesis [on/off]` | Unarmed: aim lifts a person, attack pops their head | `force`, `tk` |
| `gravitygun [on/off]` | Aim picks up a car, shoot launches it | `gravgun` |
| `teleportgun [on/off]` | Go where you shoot | `tpgun` |
| `carlauncher [on/off]` | Throws the cars you hit |  |
| `loadout <name>` | Put on a loadout you saved | `loadloadout` |
| `saveloadout [name]` | Save the weapons you carry | `saveguns` |
| `removeguns` | Delete every weapon you own (asks once) | `removeall`, `clearguns` |
| `removestored` | Delete the stored weapons (asks once) | `clearstored` |

### Teleport commands

| Command | What it does | Also works |
|---|---|---|
| `tp <place, or x y z>` | Go to a place, or to coordinates | `teleport`, `goplace` |
| `waypoint` | Go to your map marker | `tpm`, `marker`, `wp` |
| `up` | A step up in the air |  |
| `encounter <name>` | Go to a random encounter: furries, ritual, bridge jumpers, atm... | `event`, `enc` |

### Time, weather and sea commands

| Command | What it does | Also works |
|---|---|---|
| `settime <time>` | Set the clock: 12:00pm, 6pm, 18:30, noon or midnight | `time` |
| `freezetime [on/off]` | The clock stands still | `stoptime` |
| `gamespeed <0.05-4>` | Game speed: 1 = normal, 2 = twice as fast | `slowmo`, `timescale` |
| `weather <type>` | Change the weather: sunny, overcast, fog, thunderstorm or hurricane | `setweather` |
| `sealevel <-500 to 100>` | Raise or lower the sea in metres, 0 = normal | `sea`, `flood`, `waterlevel`, `tsunami` |
| `normalsea` | The sea back to normal | `drysea`, `unflood` |

### People and world commands

| Command | What it does | Also works |
|---|---|---|
| `spawnped <ped name> <version> <how many>` | Spawn people or animals. `chase 3 5` is version 3, five of them; `cop x5` is five cops | `sp`, `spawnnpc` |
| `attackme` | Everyone near you attacks you, animals too | `hateme` |
| `riot` | Everyone fights someone, animals too | `allfight` |
| `calm` | Everyone near you stops fighting | `calmdown` |
| `killnpcs` | Kill the people near you | `killpeds`, `killall` |
| `clearpeds` | Delete the people near you | `deletepeds` |
| `cleardead` | Remove all dead bodies around you | `deletedead`, `clearbodies`, `corpses` |
| `zombies [on/off]` | Zombie apocalypse | `zombie` |
| `traffic <0-3>` | How many cars drive around, 1 = normal |  |
| `explode` | An explosion ahead of you | `boom`, `explosion` |
| `putoutfire` | Put out the fires near you | `stopfire` |
| `esp [on/off]` | Highlight people through walls | `wallhack` |

### Game commands

| Command | What it does | Also works |
|---|---|---|
| `savegame` | Save the game now | `save` |
| `skipcutscene` | Skip this cutscene | `skip` |
| `unlockmap` | Clear the fog off the map | `revealmap` |

## Favourites

Your own page at the top of the menu. Search a feature, place, vehicle or weapon to add it, or press Insert on any row.

## Player

### Turn into a ped

- **Become Jason**
- **Become Lucia**
- **Search**: type a name and the list follows
- **Back to yourself**

### Player Mods

- **Invincible**
- **Heal**
- **Restore all vitals**: health, armour, ...
- **Keep all vitals full**
- **Max health**: 100 to 10000
- **Health recharge multiplier**: 0 to 20
- **Infinite stamina**: game flag
- **Unlimited breath underwater**
- **Infinite ability**
- **All damage proofs**
- **Bulletproof**
- **Fireproof**
- **Explosion proof**
- **Fall damage proof**
- **Melee proof**
- **Vehicle hit proof**
- **Only damaged by player**
- **No ragdoll**
- **Clean blood and water**
- **Put out fire on player**
- **Suicide**

### Money

- **Cash amount**: in dollars (100 to 1000000)
- **Give cash: amount above**

### No restrictions

- **Allow stealing cars near safehouses**: unlocks cars within 15 m
- **Allow weapons anywhere**: safehouses, before the story gives them
- **Shoot anyone**: story characters and allies too; only you stay safe

### Movement

- **Super run**: sprint
- **Super swim**: sprint in water
- **No collision**

### Character

- **Play as**: the story characters and other named people
- **Become a ped**: pick any character or animal from the list
- **Animals can attack**: attack button
- **Accuracy**: 0 to 100
- **Possessed**: you, as you look now
- **Possessed: the ritual's screen effect**

### Wanted level

- **Clear wanted level and police**
- **Remove heat level**: red police
- **Keep heat off**
- **Never wanted: police ignore crimes**
- **Set wanted level**: up to 6 stars (0 to 6)
- **Max wanted level**: 0 to 6
- **Everyone ignores player**
- **Police ignore player**

### Moves and reactions

- **Walk style**: up to 40 styles (0 to 40)
- **Drunk walk**: stagger side to side while walking
- **Super punch**: bare hands: punches launch people and cars
- **Fall over**: ragdoll
- **No hit reactions**: no flinching or stumbling when hit
- **Stealth shield**: cameras and witnesses do not report you
- **Do what this spot offers**: sit, lean, smoke... within 35 m

### Avatar editor

- **Wardrobe**
- **Unlocked All Wardrobe**
- **Hair & makeup**: the game's own screen, opens where you are
- **Tattoos**: the game's own screen, opens where you are
- **Keep my mask on everywhere**
- **Mask on / off**
- **Take nails off**
- **Take body hair off**
- **Sweat**: 0 to 100
- **Close game menus**: if a screen is stuck

#### Hair & colours (live)

- **Live looks: find every hairstyle / hair colour / makeup your game has**
- **Live looks: category**: 11 to choose from
- **Live looks: pick**: puts it on live
- **Live looks: search**: type a word

#### Every clothing item

- **Clothing category**: 14 to choose from
- **Clothing item**: Enter puts it on
- **Take off that clothing category**
- **Take off all clothes**: keeps body, hair and facial hair
- **Back to the clothes I had on**
- **Clothes browser with live preview**: F6
- **Look for clothing items again**: after a game update
- **Own every clothing item for good**: wardrobes; backs up your saves first

#### Body shape

Every one of these is its own slider.

- **Whole body**: body fat, muscle
- **Chest**: breast size, breast height, breasts apart, breast roundness, cleavage, chest height, chest fat, chest muscle
- **Arms and shoulders**: shoulders fat, shoulders muscle, upper arms fat, upper arms muscle, biceps, triceps, forearms fat, forearms muscle
- **Back**: back fat, back muscle
- **Belly and waist**: belly fat, belly roundness, belly muscle, love handles, love handles muscle
- **Hips and butt**: hip width, hip height, hips fat, hips muscle, butt size, butt fat, butt muscle
- **Legs**: thighs fat, thighs muscle, calves fat, calves muscle
- **Neck**: neck fat, neck muscle
- **Back to how I was**: undoes it all

*Ready-made bodies*

- **Story body**: Woman 1 (Lucia now), Woman 2 (Lucia), Woman 3, Woman 4, Man 1 (Jason), Man 2 (Jason), Man 3 (Jason), Man 4
- **Apply that story body**
- **Whole body from**: copy the body of any of 261 characters
- **Apply that whole body**
- **Take off the character's own body first**

### Items

- **Items**: 241 items to pick from: medical, tools and more
- **Items: search**: type a word
- **Items: how many**: 1 to 99
- **Items: give it to me**

### Animations

- **Animations**: 141 animations: dances and more
- **Animations: search**: type a word
- **Animations: play**
- **Animations: stop**
- **Animations: loop**: off = the clip's own setting
- **Animations: upper body only**: walk while playing
- **Animations: hold the last frame**
- **Animations: play on the nearest person instead**
- **Scenes: kind**: 14 kinds: stand, sit, lean, lying and more
- **Scenes: scene**: plays the one you pick
- **Scenes: search this kind**: type a word
- **Scenes: stop**

### Size and visibility

- **Height**: in centimetres, 180 is normal (120 to 240)
- **Size**: 1 = normal, 0.35 tiny, 3 giant (0.35 to 3)
- **Invisible**
- **Opacity**: 0 to 255

### Player stats

- **Criminal profile swapper: Jason**: 1/4 Psycho, 2/4 Violent, 3/4 Hardened, 4/4 Professional, Irredeemable (stage: the row below)
- **Criminal profile swapper: Lucia**: 1/4 Psycho, 2/4 Violent, 3/4 Hardened, 4/4 Professional, Irredeemable (stage: the row below)
- **Irredeemable stage**: 1 warning ... 2 irredeemable ... 5 (1 to 5)
- **Show the irredeemable stage the game has now**
- **Relationship level**: Jason & Lucia: 1/4 Running on Empty, 2/4 Not So Hot, 3/4 Crazy in Love, 4/4 Hot Together
- **Jason and Lucia relationship**: 0 to 100
- **Show my stats**
- **Hours since you slept**: 28 = tired (0 to 72)
- **Hours since you ate**: 48 = hungry (0 to 96)
- **Fully rested and fed**
- **Weight level**: 0 to 5
- **Strength level**: 0 to 5
- **Cardio level**: 0 to 5
- **Focus level**: 0 to 5
- **Stamina now**: 1 = full (0 to 1)
- **Stamina use speed**: 0 = never drops (0 to 5)
- **Stamina refill speed**: 0 to 10
- **Health refill speed**: 0 to 10
- **Drunk amount**: 0 to 1
- **Clothes dirt**: 0 to 1
- **Wash yourself**

### Facial expressions

- **Expression**: 11 faces such as happy, angry and stressed; some may do nothing
- **Normal face**

## Story

Save your game first. These change your story progress.

### Progress

- **Pass current mission**: save first
- **Save game now**
- **Skip cutscene now**
- **Auto-skip every cutscene**
- **Always offer Skip Checkpoint on mission fail**

### Skip missions

- **Story missions to skip**: 1 to 80
- **Skip missions**: passes each story mission you start, that many times

### Mission Replay

- **Open now**: the missions you can start right now
- **Start the open one**: press twice
- **Skip the open one**: press twice
- **Part of the story**: 13 to choose from
- **Mission**: every story mission, by part of the story
- **Start or replay this mission**: press twice
- **Skip this mission**: press twice
- **Skip the story up to this mission**: press twice
- **Cancel**

### Load chapter

- **Chapter**: 1 to 6
- **Load this chapter**: press twice
- **Skip the story to this chapter**: press twice
- **Cancel the skip**
- **Put my own save back**: press twice

### Mission saves

- **Mission**: every story mission, by part of the story
- **Load the start of this mission**: press twice
- **Skip ahead**: press twice
- **Put my own save back**: press twice
- **Record story progress and keep mission saves**: only reads

### Encounters

- **Encounter**: 137 random encounters to pick from
- **Place**: the nearest one, or a place you pick
- **Go to this encounter**
- **Go to its next place**
- **Surprise me**: any encounter
- **Start it even if the game says no**

### Characters

- **Bring the second character here**
- **Stop current action**: can crash in scripted scenes

### Story tools

- **Give Slim Jim + Snap Gun**
- **Tool**: 17 story tools
- **Give this tool**
- **Give all story tools**
- **Give every tool in the list**
- **Story tools count as unlocked**

### Collectibles

- **Collection**: 21 collections, 542 collectibles
- **Give this collection**
- **Give all collectibles**
- **Stop giving**

### Documents

- **Document**: 123 documents
- **Give this document**
- **Give all documents**
- **Stop giving**

### Phone apps

- **Give Key Cloner App**

## Weapons

### Ammo, damage and explosions

- **Infinite ammo**: no reload
- **Full Auto**: hold the shoot button, any gun
- **Fast shooting**
- **Fast shooting: speed**: 1 normal, 20 instant (1 to 20)
- **Keep current weapon full**
- **Ammo type**: Normal bullets, Explosions, Cars (the one picked in Vehicle Spawner), Fire, Lightning gun
- **Explosion kind**: Rocket (7 m), Grenade (6 m), Car (7 m), Petrol pump (8.5 m), Dynamite stack (9 m), Plane (9 m), Train (9 m), Tanker (10 m)
- **Perfect accuracy**
- **Slow motion while aiming**
- **Car launcher**: throws cars you hit
- **Teleport gun**: takes you where you shoot
- **Gravity gun**: aim picks up a car, shoot launches it
- **Gravity gun: launch power**: 5 to 150
- **Telekinesis**: unarmed: aim lifts a person, attack pops their head
- **Telekinesis: launch them instead of the head**
- **Telekinesis: people nearby are not scared**
- **Explosive bullets**: the game's own
- **Fire bullets**: the game's own
- **Explosive punches**
- **One-hit kill**
- **Your damage**: 1 = normal (0.1 to 10)
- **Tranquilizer rounds**: shooting someone makes them give up
- **Full-body dismemberment**: guns take off arms and legs, not just heads
- **Weapons never get dirty or worn**
- **Refill current weapon**
- **Give all max ammo**
- **Remove all ammo**
- **Clean my weapons**
- **Weapon look: soot**: 0 to 1
- **Weapon look: dirt**: 0 to 1
- **Weapon look: rust**: 0 to 1

### Weapon Spawner

- **Search**: type a name and the list follows
- **Weapon type**: 12 to choose from
- **Choose weapon**: 419 weapons and ammo types, uniques have a gold star behind the name
- **Give: count**: throwables / ammo (1 to 100)
- **Give the chosen weapon**
- **Give every weapon in the list**
- **Carry unlimited guns**: no one-per-slot limit
- **Swap guns on the weapon wheel**: hold Tab / LB
- **Remove ALL my guns**: stash & loadout too
- **Remove my STORED guns**: the ones on me stay

### Weapon editor

- **Headshot damage you take**: 1 = normal (0 to 5)
- **Enemy melee damage**: 1 = normal (0 to 5)
- **Shooting speed**: 100 = normal (10 to 1000)
- **Accuracy**: in percent (0 to 100)

### Gun Editor

Edits the gun in your hands. The tabs are the parts that fit that gun, such as barrels, sights, magazines and skins. Press a part to put it on, press it again to take it off.

### Saved loadouts

- **Save the weapons I carry**: every weapon on you with its unique look and every part, at once. The name is made for you
- **Save with a name I type**: type a name, then Enter

## Vehicle

### Driving: Speed & power

- **Acceleration**: x the car's own (1 to 6)
- **Brakes**: x the car's own (1 to 5)
- **Super grip**: no sliding, a little downforce
- **Nitro: hold Left Shift or the horn**
- **No top speed limit**
- **Engine running**
- **Boost speed**: in metres a second (5 to 150)
- **Boost**
- **Stop dead**
- **Engine power boost**: 0.5 to 10
- **Top speed change, percent**: -99 to 100
- **Top speed limit**: in metres a second (5 to 300)
- **Launch upwards**
- **Never fall off or fly out**
- **Speedometer**

### Driving: Handling

- **Steering bias**: -1 to 1
- **Handbrake**
- **Drift mode**: low grip
- **Tyre grip**: 1 = normal (0.1 to 3)
- **Car gravity**: 9.8 = normal (0 to 35)
- **No gravity**
- **Super downforce**: drive on walls and ceilings
- **Sticky tyres**: hold the road while accelerating
- **Super brake**: stops the car dead

### Driving: Tricks

- **Auto flip back onto the wheels**
- **Set on wheels**
- **Burnout**
- **Bouncy car**: your car hops by itself
- **Car jump**: Space or RB
- **Horn boost**: E or L3: rocket forward
- **Car guns**: fire or E: blast 24 m ahead
- **Bunny hop**
- **Freeze vehicle**
- **Invisible vehicle**

### Driving: Autopilot

- **Drive to the waypoint**: you must be the driver
- **Drive around on its own**
- **Stop the autopilot**

### Driving: Condition

- **Wash**
- **Fix tyres**
- **Refuel**: fill the tank
- **Infinite fuel**
- **Burst tyres**
- **Put out fire on vehicle**
- **Explode**
- **Wreck body**: beat it up; Fix undoes it
- **Delete**

### Protection

- **Bulletproof tyres**
- **Indestructible**
- **No contact**: pass through cars
- **Repair**
- **Auto repair**

### Vehicle Options

- **Spawn inside the vehicle**
- **Delete my previous spawned vehicle**
- **Repair**
- **Eject nearest driver**
- **Explode**
- **Delete**

### Tuning

- **Open the mechanic menu**: right where you are
- **Any mechanic takes any vehicle**
- **Every mechanic sells every part**: exclusive parts too
- **Mechanic: also parts the game switched off**: may be unfinished
- **Mechanic: get unstuck**: ends the shop visit

The mechanic menu is the game's own screen. VYNE adds more tabs to it: rims, tyres, tyre style, suspension, camber, wheel spacing, sizes and liveries, on cars and bikes, all free.

### Customize Vehicle

#### Max out & whole car

- **Max out vehicle**: repair, shine, all extras, better grip
- **Max out parts**: best engine, brakes, gearbox, suspension, body kit
- **Max out nearby cars: look**: Chrome paint, Gold finish, Gold wrap, Chrome wrap
- **Max out nearby cars**: 40 m
- **Randomize every part**
- **Disguise my car**: randomize parts + plate
- **Reset to stock**: take all parts off

#### Shine, neon, lights & plate text

- **Shine**: wet look (0 to 1)
- **Body colour shade**: 0 to 1
- **Car colour**: 10 to choose from
- **Rainbow car**
- **Rainbow speed**: times normal (0.2 to 5)
- **Factory colour combination**: 0 to 31
- **Neon underglow**
- **Neon colour**: 12 to choose from
- **Rainbow neon**
- **Light tint: red**: 0 to 255
- **Light tint: green**: 0 to 255
- **Light tint: blue**: 0 to 255
- **Light tint: apply to this car's lights**
- **Licence plate text**: type up to 8
- **Random licence plate**

#### Parts the mechanic doesn't have

- **Read this car's parts**: fills a list with every other part that fits the car you are in

#### Handling

- **Steering bias**: -1 to 1
- **Handbrake**
- **Drift mode**: low grip
- **Tyre grip**: 1 = normal (0.1 to 3)
- **Super grip**: no sliding, a little downforce
- **Car gravity**: 9.8 = normal (0 to 35)
- **No gravity**
- **Super downforce**: drive on walls and ceilings
- **Sticky tyres**: hold the road while accelerating
- **Super brake**: stops the car dead
- **Copy handling from this car**
- **Paste handling onto this car**
- **Copy handling: drift tune**: drift cars

#### Lights

- **Lights**: Normal, Off, On, On (3)
- **Full beam**
- **Interior light**
- **Hazard lights**
- **Left indicator**
- **Right indicator**
- **Headlight brightness**: 0.5 to 10

#### Doors & windows

- **Door locks**: None, Unlocked, Locked, Locked for player, Locked (player inside)
- **Lock the doors**
- **Open all doors**
- **Close all doors**
- **Open door: Front left**: driver
- **Open door: Front right**: passenger
- **Open door: Rear left**
- **Open door: Rear right**
- **Open door: Hood / bonnet**
- **Open door: Boot / trunk**
- **Break off doors**
- **Windows: all down**
- **Windows: all up**
- **Windows: remove all**

#### Engine & sound

- **Engine running**
- **Keep engine on**: stays running when you leave
- **Alarm**
- **Siren**: emergency vehicles
- **Mute siren**: lights stay, no sound
- **Radio off for good**

#### Extras

- **Keep engine on**: stays running when you leave
- **Shuffle to next seat**
- **Max out vehicle**: repair, shine, all extras, better grip
- **Attach nearest trailer**
- **Detach trailer**
- **Drive in air**: invisible road; RB raises it, LB lowers it
- **Lift car (m) when Drive in air goes on**: 0 to 200
- **Drive on water**
- **Remove car tracker**: off the radar
- **Make this car your own**
- **Enter nearest vehicle**
- **Vehicle convoy**: nearby cars line up and follow you, up to 8
- **Vehicle convoy: disband**: cars go back to normal

#### Fun & Stunts

- **Bouncy car**: your car hops by itself
- **Car jump**: Space or RB
- **Horn boost**: E or L3: rocket forward
- **Car guns**: fire or E: blast 24 m ahead
- **Super downforce**: drive on walls and ceilings
- **Super brake**: stops the car dead
- **Bunny hop**
- **Invisible vehicle**
- **Launch upwards**
- **Rainbow car**
- **Car gravity**: 9.8 = normal (0 to 35)
- **No gravity**

### More

- **Paint**: 160 colours on the main colour, second colour, third colour or trim
- **Custom paint**: red, green and blue sliders, puts on the nearest paint the car has
- **Livery**: 0 to 30
- **Every part of this car by group**: full-car styles, parts, wheels and tyres, adjustments, performance, lights and windows, cosmetics, interior, plates and extras. Each group has a search and a row to take the part off
- **Wheels and stance, front and rear**: ride height, camber, track width, rim offset, rim size, wheel radius and wheel width
- **Both wheels at once**: changes front and rear together
- **Shop lists**: 16 lists such as paint types and respray colours, put on the car directly
- **Dirt**: 0 to 15
- **Top speed change**: -90 to 300 percent

### Vehicle Spawner

- **Search**: type a name and the list follows. Enter spawns the car
- **Kind**: all, cars, motorcycles, boats, planes, helicopters, cycles, other
- **Type**: 17 classes such as super, sports, muscle and SUVs
- **Standouts**: a page with the game's standout cars, with their own parts and paint. They have a gold star behind the name
- **Car card**: the game's own stats of the marked vehicle

### Saved cars

- **Save the car I'm in**: every part, paint, wheel, stance and livery on it, and the plate. The name is made for you
- **Save with a name I type**: type a name, then Enter

## Spawn

### Vehicles

- **Vehicle**: every vehicle in the game
- **Spawn vehicle**
- **Spawn copy of my / nearest vehicle**
- **Vehicle browser**: F6

### Peds

- **Search**: type a name and the list follows
- **Ped**: every character and animal
- **How many to spawn**: 1 to 30
- **Version of that ped**: 0 = any (0 to 64)
- **Spawn ped**
- **Spawn copy of nearest ped**
- **Spawn copy of me**
- **Spawned peds behave**: Walk around like normal people, Wander around this spot, Stand still
- **Ped browser**: F6

### Story characters

- **Story character**: 22 characters
- **Spawn character here**
- **Bring character here**
- **Remove character**

### Place objects

- **Kind of object**: 173 kinds, then pick the object
- **Object**
- **Search**: type a name and the list follows
- **Spawn it ahead of you**
- **Spawn copy of nearest object**
- **Pick the nearest object**
- **Carry it where you look**
- **Distance**: in metres (1 to 40)
- **Height**: in metres (-5 to 20)
- **Turn**: in degrees (0 to 360)
- **Put it on the ground**
- **Freeze it in place**
- **Walk through it**
- **See-through**: 255 = solid (0 to 255)
- **Copy it**
- **Delete it**
- **Let go of it**

### More

- **Clear dead bodies**

## Teleport

- **Teleport to waypoint**: loads the area first, so you don't fall through the world

### Quick

- **Teleport to the second character**
- **Remove map waypoint**
- **Step**: in metres (1 to 500)
- **Step forward**
- **Step up**
- **Step down**
- **Fly mode**: no-clip, through walls
- **Fly speed**: in metres a second (1 to 300)
- **Faster while holding run**: times normal (1 to 20)
- **Up and down speed**: times normal (0.1 to 5)
- **Stay level**: looking up does not climb
- **Heading**: in degrees (0 to 359)

### World landmarks

- **Landmark**: 167 places
- **Go to landmark**: safe: loads the area, finds ground
- **Add current spot to landmarks**: landmarks.txt
- **Save map waypoint as a landmark**: landmarks.txt
- **Reload landmarks.txt**

### More places

- **More places**: 152 gyms, shops and other places

### Saved positions

- **Slot**: 1 to 9
- **Save position to slot**
- **Go to slot**

### Saved locations

- **Saved location**: the ones you saved
- **Go to it**
- **Save this location**
- **Delete it**: press twice
- **Reload the list**

### Coordinates

- **X**: -20000 to 20000
- **Y**: -20000 to 20000
- **Z**: -500 to 5000
- **Copy current position to X Y Z**
- **Go to X Y Z**
- **Go to X Y Z**: engine teleport, loads the area
- **Cancel engine teleport**

### Interiors

- **Interior**: 1,225 interiors, with search
- **Search**: type a name and the list follows
- **Go there**: load and enter
- **Its entity sets**: story props
- **Turn that set on**
- **Turn that set off**

### IPL Menu: hidden maps

- **Hidden place**: 15 hidden places, such as the Telenovela town and the treasure ship Gabriella
- **Load it and go there**
- **Put the map back and return**

### IPL Menu: all map sets

- **List every map set in the game**: on / off
- **Map set**: every map set in the game, with search
- **Search**: type a name and the list follows
- **Switch it on**
- **Switch it off**

### Trains

- **Into the nearest train**: 800 m

### Fun

- **Into the nearest car**
- **Up 200 m**: use the parachute
- **To space**: 4 km up

## Time

- **Hour**: 0 to 23
- **Minute**: 0 to 59
- **Set time**: type it, like 12:00pm or 18:30
- **Forward one hour**
- **Back one hour**
- **Preset**: Dawn 06:00, Morning 09:00, Noon 12:00, Afternoon 16:00, Dusk 19:30, Midnight 00:00
- **Freeze clock**
- **Day and night speed**: 10 to choose from
- **Follow system clock**: the game runs on your PC's time

## Weather

- **Weather**: Sunny, Overcast, Fog, Hurricane, Thunderstorm
- **Hold selected weather**
- **Random weather**
- **Clear weather override**
- **Rain level**: 0 to 1
- **Wind speed**: 0 to 12
- **Weather strength**: 1 = normal, 2 = heavy (0 to 2)
- **Sea state**: -1 = the game's, 0 calm to 12 storm (-1 to 12)
- **Sea level**: metres, 0 = normal (-500 to 100)
- **Sea level speed**: metres a second, 0 = at once (0 to 20)
- **Rising sea floods the land**
- **Sea level back to normal**
- **Wind direction**: degrees it blows from (0 to 345)
- **Wind direction back to the game's**

## World

- **Game speed**: 0.05 to 4

### Traffic chaos

- **Anti-gravity traffic**: cars near you float up

### Population

- **Traffic density**: 0 to 3
- **Apply traffic density**
- **Pedestrian density**: 0 to 3
- **Apply pedestrian density**
- **Apply pedestrian density to ambient peds too**
- **Everyone flees from player**
- **No random police**
- **No random trains**
- **No random boats**

### Nearby

- **Radius**: in metres (5 to 300)
- **Clear area**
- **Kill nearby pedestrians**
- **Stop nearby pedestrians**
- **Delete nearby vehicles**
- **Explode nearby vehicles**
- **Repair nearby vehicles**
- **Launch nearby vehicles**
- **Put out fires nearby**

### People nearby

- **Hands up**
- **Cower**
- **Riot**: everyone fights someone
- **Everyone attacks you**
- **Calm everyone down**
- **Set them on fire**
- **Launch them into the sky**
- **Revive them**

### Cars nearby

- **Set off car alarms**
- **Kill engines**: EMP
- **Burst tyres**
- **Set cars on fire**
- **Freeze traffic**

### Physics

- **Explosion type**: 0 to 80
- **Explosion ahead**
- **Pause game**

### Chaos

- **Black hole**: 25 m ahead
- **Meteor shower**: explosions around you
- **Lightning strike**
- **Lightning storm**
- **Blackout**: far lights off
- **Wave strength**: 0 to 5

### Particles

- **Effect set**: 226 sets of particle effects
- **Load that set**
- **List the effects loaded here**
- **Effect**
- **Search**: type a name and the list follows
- **Size**: 0.1 to 20
- **Play it 5 m ahead**
- **Play it on me**
- **Leave a trail behind me**
- **Leave a lasting one 5 m ahead**
- **Remove the lasting ones**

### Map

- **Unlock full map**: clears the fog; back up your save first

## Misc

### Powers

- **Super jump**
- **Forcefield**: pushes people and cars away
- **Magnet**: pulls cars to you
- **Open a parachute**: while falling
- **Drunk mode**: Off, Tipsy, Drunk, Very drunk

### Overlay

- **Overlay: FPS, frame time, GPU temperature and fan**
- **Temperature unit**: Celsius, Fahrenheit
- **Game memory budget for streamed textures**: lower if VRAM fills: Game's own, 5000 MB, 4500 MB, 4000 MB, 3500 MB, 3000 MB, 2500 MB, 2000 MB
- **Show the stream budget now**

### ESP and crosshair

- **ESP: highlight bodies**
- **ESP: highlight colour**: Cyan, White, Green, Red, Purple, Gold
- **ESP: highlight shows**: All the time (through walls too), Only when you can see them, Only behind walls
- **ESP: highlight who**: Everyone, Police, hostile and players
- **ESP: highlight strength**: Normal, Light, Strong
- **ESP: name card above heads**
- **ESP: health bar**
- **ESP: weapon in their hands**
- **ESP: relation to you**
- **ESP: range**: in metres (10 to 300)
- **ESP: most name cards**: 1 to 120

### Screen and sound

- **Camera shake**: 0 to 5
- **Stop camera shake**
- **Clear screen effects**
- **Colour filter strength**: 0 to 2
- **Next radio station**

### Shader debug

- **Show shader status on screen**
- **Show failed shaders on screen**

### Logging

- **Log position**
- **Log model of player and vehicle**
- **Log current character**
- **Log a read-only probe of the player**
- **Log entity counts**

## Settings

- **Hotkeys**: put any feature, place, vehicle, weapon or button on a key. One switch turns all hotkeys off
- **Keys of this menu**: change the keys for the menu, quick bar, preview browser, lighting report, favourites and hotkeys. **Reset Keys** puts them back
- **Turn everything off**: switches off everything the menu has on and puts changed values back
- **Save & Load: Menu settings**: save every switch and slider you changed, load it again, or load it at every start
- **Save & Load: Cars**: the same page as Vehicle > Saved cars
- **Save & Load: Weapon loadouts**: the same page as Weapons > Saved loadouts
- **Appearance**: several looks for the menu
- **Allow experimental features**: off hides features that are not confirmed yet
- **Re-apply interval**: how often switches that stay on are applied again, 100 to 5000 ms
- **Status line**: position, heading and speed on screen
- **Log feature availability**: writes the state of every feature to the log

## Only in the quick bar

These have no page of their own. Press F5 and type a word from the name.

### Zombies

- **Zombie apocalypse**: people near you turn into zombies; police stay away
- **Zombies go down and get up first**: like the ritual
- **Zombies run**: off = the ritual's slow walk
- **Zombie horde**: 8 come at you
- **Remove the zombies I spawned**
- **Wave survival: start**: armed waves, each bigger
- **Wave survival: stop and clear**

### Bodyguards

- **Guards: max chase distance**: in metres, 0 = no limit
- **Guards: hold fire until I shoot**
- **Recruit the nearest person**
- **Call a guard**: the ped picked in Spawn > Peds
- **Call a guard who looks like the nearest person**
- **Guards' weapons**
- **Guards: invincible**
- **Guards: never run away**
- **Guards: ignore gunfire**: fight on order or when you are hurt
- **Guards: stay in place in a fight**: no running for cover
- **Guards: perfect aim**
- **Order: follow and protect me**
- **Order: wait here**
- **Order: attack the nearest person**
- **Order: attack your enemies around**
- **Bring them next to me**
- **Delete all guards**
- **Dismiss bodyguards**

### Aim

- **Aimbot**: aim near someone: the camera locks on their head
- **Triggerbot**: shoots by itself when you aim right at someone
- **Crosshair style**: drawn over the game's
- **Crosshair colour**
- **Gravity gun: grab reach**: in metres
- **Next carried gun**

### Camera and flying

- **Night vision**: the game's own
- **Thermal vision**: the game's own
- **Free camera**: W/S = move where you look
- **Camera speed**: in metres a second
- **Camera zoom**: 50 = normal
- **Superman fly**: skydive
- **Flying speed**: in metres a second

### Hair, makeup and tattoos

- **Tattoos: body zone**
- **Tattoos: tattoo**
- **Tattoos: search**: type a word
- **Tattoos: put this one on**
- **Tattoos: remove this zone's tattoos**
- **Tattoos: remove all**
- **Every look item: kind**: hair, makeup, beards, piercings, nails...
- **Every look item: pick**: puts it on
- **Every look item: search**: type a word
- **NPC looks: kind**: hair colours, hair, beards, makeup, tattoos...
- **NPC looks: pick**: loads it, then puts it on
- **NPC looks: search**: type a word
- **Hairstyle**: 1232 to choose from
- **Hairstyle: search**: type a word
- **Hair colour**: 577 to choose from
- **Hair colour: search**: type a word
- **Makeup**: 1214 to choose from
- **Makeup: search**: type a word

### Body

- **Body sculptor works on the nearest person instead of you**
- **Keep my body shape**: put it back after clothes or model changes
- **Body sculptor: reset every slider**

### Player and abilities

- **Keep health full**
- **Disable wanted system**
- **Cannot be damaged**
- **Infinite stamina**
- **Move rate**
- **Sprint speed**
- **Hold move rate**
- **Freeze position**
- **No gravity**: for yourself
- **Selected ped: name, model and where one is**
- **Go to the nearest ped of the selected model**
- **Spawn the selected ped next to me**
- **Pick the ped model nearest to me**
- **Jump**
- **Activate special ability**
- **Charge special ability**
- **Reset special ability**
- **Disable special ability**
- **Auto-walk forward**

### Weapons

- **Weapon loadout here**: game's own screen: brings your car's trunk to you
- **Drop current weapon**
- **Hide carried weapons**
- **Keep weapons when dead**

### World

- **World gravity**: 1 = normal
- **Moon gravity**
- **Normal gravity**
- **Fireworks show around you**
- **Start a fire where you aim**
- **What am I looking at**
- **Slow motion**
- **Ghost town**: no new traffic or people while on
- **Ped god mode**
- **Ped god mode: for**
- **No explosion camera shake**
- **Delete nearby peds**
- **Hold game speed**
- **Gravity level**

### Phone, TV and browser

- **Channel**: from your own playlist file
- **Play this channel**
- **Stop**
- **Show it**
- **TV picture on the other side of the set**
- **Volume**: in percent
- **Reload playlist**
- **Phone browser**: open / close
- **Go to address**: type it
- **Search the web**: type it
- **Type into the page**: click a box first
- **Press Enter on the page**
- **Forward**
- **Reload**
- **Bookmark**
- **Open the bookmark**
- **How to use it**

### Files (positions, outfits, models)

- **XML kind**
- **File**
- **Load it**: teleport / dress / become
- **Save mine as a new file**: position / outfit / model
- **Delete the file**: press twice
- **Reload the folder**
