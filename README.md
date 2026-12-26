# Heavy Motor Link

Asks a plant's own control to start or stop a heavy motor, by LoRa radio. The motor control centre, protection relay or PLC that the plant already has checks the request and decides. Our unit switches nothing itself: it closes two bought relays that go to the controller's inputs, and it reads four contacts back. You can print and build the unit yourself. Everything on the plant's side is work for the plant's own electrical engineer.

![Cutaway of the unit on a wall above a plant's control cabinet with a PLC, relays and a horn](docs/images/cutaway.png)

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.** The check has to include the circuit board, the wiring and the plant's program.

> [!CAUTION]
> - **A motor that starts by itself can kill.** Only for motors where nobody can reach a moving part: guards closed, a horn before every start, and a sign "This motor can start at any time".
> - **Never for** cranes, hoists, lifts, presses, saws, mixers, conveyors, crushers, or any machine that people reach into. Never in explosive areas, mines included.
> - **Never where a stop that nobody expected is dangerous.** The request ends when the unit, its supply or the radio fails, and then the plant stops the motor.
> - **A stop by radio is not an emergency stop,** and nothing here has a safety level (SIL or PL). Emergency stop, protection and interlocks have to work without this unit.
> - **Never wire the relays into the closing or tripping circuit of a breaker,** a contactor's coil or a start button.
> - **Before anybody touches the machine: isolated, locked, earthed where the plant's rules say so, and proved dead.**

## Who it is for

Factories, water works, power and process plants with big pumps, fans, blowers or compressors, from about 30 HP to high-voltage motors, that are **already** run by a controller: a PLC, an intelligent motor control centre, or a motor protection relay with free inputs and logic. The size and the voltage of the motor don't matter, because the unit only talks to the controller.

If the motor has just a contactor and two push buttons, use the [starter add-on](https://github.com/boodskap/motor-starter-addon) instead. If your controller can't follow the [ten rules for the plant](plant/README.md#the-rules), don't connect this unit to it.

## What it does

- **Asks for a start or a stop from the [LoRa Receiver's](https://github.com/boodskap/lora-receiver) web page** on your Wi-Fi. The [wireless button](https://github.com/boodskap/motor-button) works too.
- **From anywhere through [Boodskap](https://boodskap.io)**, an IoT platform, if you [switch that on](https://github.com/boodskap/lora-receiver#from-boodskap-from-anywhere) for this motor. It is off at first. Orders over LoRaWAN are not possible yet.
- **Leaves the decision to the plant.** The plant hands the motor to the link, says when it is ready, and refuses when it is not. The page then shows "The plant's own control does not allow it". (Where it says "turn its selector away from Remote and back", that is the plant's release button here.)
- **Comes with an example program for the PLC,** in [structured text](plant/heavy_motor_link.st): horn before the start, one start for each request, stuck relays found, a release button after every trip.
- **Tells the truth about the motor.** "Running" comes from the contactor's or breaker's own contact, and from a clamp on the motor's current transformer.
- **Fails towards off.** The request to run has to be held all the time. If the program hangs, the supply goes or a wire breaks, it ends.
- **Stays off after a power cut** or a restart, until somebody asks again.
- **Has limits of its own,** as a second line behind the plant's: rest between starts, most starts in a day, and an end of the request when the receiver is not heard for 15 minutes.
- **Refuses strangers.** Each unit makes its own secret key. A recorded or delayed start order does nothing.

```mermaid
flowchart LR
  W[Receiver's web page] -- start, stop --> R[LoRa receiver]
  R -- LoRa --> U[Motor control unit, 24 V]
  U -- may run, please start --> P[Plant's PLC, MCC or relay]
  P -- chosen, healthy, ready --> U
  P -- decides --> C[Contactor or breaker]
  C -- running --> U
  C --> M[Motor]
```

## How it fits together

![Exploded view of the unit with every printed part and board named](docs/images/exploded.png)

The pictures are drawn from the 3D model. The cabinet stands for whatever the plant has. The board is simplified, and the magnetic contacts, screws and most wires are not drawn. The case is 84 × 121 × 24 mm, and is the same as in the other motor units. Its words stand upright when it hangs with its cables downward.

## Parts and cost

About **₹5,000** for the unit and **₹5,000 to ₹6,000** for relays, supply and cable, before delivery and the plant engineer's work. Prices were on Indian shops' pages in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your units and sensors.

**The unit**

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| Recom R-78HB5.0-0.5L converter, 9 to 72 V in, 5 V out (DigiKey India) | 1,423 |
| MCP23S17-E/SO port expander ([ElectronicsComp](https://www.electronicscomp.com/mcp23s17-e-so-microchip-i-o-expander-16-bit-serial-spi-18-v-55-v-soic-28-pins), ₹177 + GST) | 209 |
| All other small parts of the [parts list](hardware/pcb/fabrication/motor_control_unit_parts_list.csv), with the two screw terminals | 450 (est.) |
| Circuit board, four layers, your share of a small order | 350 (est.) |
| SCT-013-005 current clamp, 5 A / 1 V, for the wire of a current transformer ([Robozar](https://www.robozar.com/product/sct-013-005-non-invasive-split-core-current-transformer-ac-current-sensor-5a/)). Its hole is 13 mm wide. Always one **with a 1 V output** | 440 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, **at most 50.5 mm long with that board**: measure it, and never press a longer one in ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which nobody has made or tested yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Screws: 4 pan head M2 × 5 (board), 4 pan head M2.5 × 10 (cable bars), 3 pan head M2.5 × 8 (pack's cover), 4 countersunk M2.5 × 8 (lid), 4 pan head wall screws 4 mm thick, with plugs | 50 (est.) |
| About 100 g of PETG or ASA filament | 110 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

**In the plant's cabinet, chosen and fitted by the plant's electrical engineer**

| Part | What to ask for | About ₹ |
|---|---|---|
| K1, run permit | 24 V DC coil of at most 40 mA, **two changeover poles**, contacts that switch the controller's input current reliably (gold-plated for a few mA at 24 V, a DC rating for 110 or 220 V DC inputs), **reinforced insulation between coil and contacts**. Better: forced-guided contacts, so that its two contacts can't lie together | 500 to 1,500 (est.) |
| K2, start request | the same, one pole is enough | 500 (est.) |
| K3, K5, K6: link chosen, healthy, ready | coil for the controller's outputs, reinforced insulation, one pole that switches 24 V DC at 5 mA well (gold-plated or bifurcated contacts) | 3 × 400 (est.) |
| K4, running | the same, with a coil for the voltage at the contactor's or breaker's auxiliary contact | 400 (est.) |
| 24 V DC supply for the unit | certified, isolated output (SELV), DIN rail, **0.3 to 1 A**, such as Mean Well HDR-15-24 ([DigiKey India](https://www.digikey.in/en/products/filter/industrial-din-rail-power-supplies/1064), ₹1,110 before tax), with its own small breaker. It feeds only this unit, never the controller's inputs, and its minus is not joined to earth | 1,310 |
| Eight-core cable, 6 to 6.5 mm thick outside, 0.2 mm² or more per core, and a two-core cable of the same thickness | at most 10 m | 400 (est.) |
| Horn or beacon at the machine, sign, release button | if the plant has none | the plant's choice |

## Printing

> [!TIP]
> Measure the spring contacts, the charger board, the battery cell and your cables before you print. If yours differ, change `contact_l`, `contact_w` and `cable_d` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). A cable that is too thin for the bar needs a layer of heat-shrink tube.

Use PETG or ASA and 0.2 mm layers. Do not use PLA, because the charger gets warm and the latch bends often. The files already lie the right way up. Nothing needs supports.

| File in [`hardware/stl`](hardware/stl) | Copies | Walls | Infill |
|---|---|---|---|
| `case.stl` | 1 | **6** | **50%** |
| `lid.stl` | 1 | 4 | 30% |
| `pack_shell.stl` | 1 | 4 | 30% |
| `pack_cover.stl` | 1 | 4 | 60% |
| `cable_bar.stl` | 2 | 4 | 100% |

[`motor_control_unit_plate.3mf`](hardware/motor_control_unit_plate.3mf) holds the parts together, and [`motor_control_unit.step`](hardware/motor_control_unit.step) is for changing them in a CAD program.

**In a computer simulation** at 40 °C, a case printed like this and held by all four wall screws carried these brief loads:

| Load | How many times over |
|---|---|
| 60 N (6 kg) pull on the panel cable | 3.4 |
| 60 N pull on the supply cable | 4.9 |
| 50 N tug at either cable, away from the wall | 2.1 |
| 20 N pull on the lid | 11 |

These are estimates and not physical tests. The tug away from the wall is the weak one, so clip the cables to the wall close to the case. Print the battery pack first and try its latch, because its release was calculated and not tried.

## Wiring

![Wiring diagram: the 24 V side of the unit, and the plant's controller with its inputs, outputs and relays](docs/images/wiring.png)

There is also a [PDF to print](docs/wiring_diagram.pdf). Contact numbers are the usual ones. Follow those on your parts.

**Terminal PANEL, 24 V only**

| Terminal | Goes to | Closed or on means |
|---|---|---|
| 24 | **plus:** the A1 side of both coils, and one side of the contacts below. Both 24 terminals are the same. **Take it only from here,** and never from another 24 V in the cabinet | |
| P | coil of K1, A2 side | the motor is asked to run |
| S | coil of K2, A2 side. A relay or socket with a diode or light works only this way round | please start, for under a second |
| R | K3, normally open contact | the plant has chosen the radio link for this motor |
| M | K4, normally open contact | the contactor or breaker is closed |
| T | K5, normally open contact | nothing has tripped, no stop button is latched |
| V | K6, normally open contact | the plant is ready for a start |
| A, B | the two wires of the current clamp, either way round, in a lead **of its own**. No clamp: a bridge from A to B, and `motor_ma` stays 0 | |

**On the plant's side,** K1 and K2 go to inputs of the controller and nowhere else. [What the plant has to do](plant/README.md) lists the signals, the rules for its program, and the tests. Read it before you buy anything.

> [!WARNING]
> **Never open the circuit of a current transformer while the motor can run:** the voltage at the gap can kill. The clamp opens instead: clip it round the insulated wire, and leave the wire as it is. If that wire can't be reached without opening something live, have it done with the motor isolated.

### Why it is wired like this

- **The plant keeps the last word.** The unit can only ask, so no fault in it can pass the plant's interlocks.
- **A start needs two relays in the right order,** and a stop needs only one to let go.
- **K1 reports on both of its contacts.** A broken wire, a short or a half-stuck relay makes them disagree, and the plant stops the motor.
- Every contact that the unit reads is closed when things are good, so a broken wire looks like a fault and ends the request.
- The permit relay is held by two transistors in series. Each needs its input to change 500 times a second, which only a working program does. The relay should let go within about a second of a hang, by calculation.
- The clamp's lead stays out of the panel cable. A short from P to a clamp wire could hold K1.
- The battery feeds only the radio, so that a power cut is reported. It can't hold a relay.

## What can still go wrong

This table counts on a plant program that follows [the rules](plant/README.md#the-rules).

| What happens | What the design does |
|---|---|
| The unit loses power, hangs or restarts | K1 lets go and the plant stops the motor. It stays off |
| The unit's radio part stands still, while the rest works on | No order would get through any more, so K1 lets go within about a minute and the plant stops the motor |
| The wire at P touches the supply's minus | It is like K1 stuck closed: **a stop by radio does nothing.** At S, it is like a stuck K2. That is why the supply's minus must not be joined to earth, or a chafed wire on the cabinet's metal does the same |
| The receiver or the radio fails | The request ends after `link_loss_min`, 15 minutes at first, and the plant stops the motor |
| The plant is not ready | The start is refused and forgotten. Somebody has to ask again |
| The plant stops being ready during the horn | Nothing starts. The unit reports `not_obeyed` after `proof_s` and waits for a release |
| Somebody presses the stop button, or the protection trips | The plant stops the motor. Neither the plant nor the unit accepts a start until somebody at the plant has pressed the release button |
| Somebody asks for a start and takes it back during the horn, **with K1 stuck closed** | **The motor starts all the same.** Use the plant's own stop |
| Somebody presses the stop button, and the unit's supply goes off within 2 seconds | The unit forgets the button. The plant's program must not |
| Power cut and return | Stays off. The unit reports the cut from its battery |
| The controller stops or loses power | K3, K5 and K6 let go, and the unit ends its request. The plant's own design has to open the contactor or breaker. **If it stays closed, the unit can't report `not_obeyed` before the controller works again** |
| **K2 sticks** | A motor that runs goes on running, and the plant allows no new start. If K2 sticks at the start itself, the horn ends early and nothing starts |
| **K1 sticks closed** | **A stop by radio does nothing,** and neither does the 15 minute limit. The unit reports `not_obeyed`. The plant's own stop works, and no new start is possible |
| K3 sticks closed | The plant ignores requests while it runs the motor itself, and then the unit reports `not_obeyed`. The plant's release no longer reaches the unit |
| The 24 V wire to all of the unit's contacts is loose | The unit ends its request and locks nothing and releases nothing. `tripped` is 1, `remote_allowed` is 0, and `running` is missing, unless the clamp sees current |
| **Only the wire at R is loose** | The request ends too. But when the plant is ready, the unit takes that for a release, and after a second its own lock is gone. The plant's lock stays |
| **An output or the program of the controller is faulty** | **The unit can't help.** The plant's emergency stop, protection and isolator have to work without the controller |
| **The contactor or breaker itself sticks** | **Only the plant's isolator or the breaker upstream stops the motor.** The unit reports `not_obeyed` if the auxiliary contact tells the truth, or if a clamp is fitted. **Lock the isolator until the contactor or breaker has been changed.** A PLC that has lost its retained memory opens R, and then there is no such report |
| The wire at M breaks, or K4 fails | If the link runs the motor, the unit ends its request. **If the plant runs it, the unit reports it as off.** With a clamp it notices the current |
| The auxiliary contact itself fails, without a clamp | A start is broken off after the plant's time to start. Until then, and if the contactor then sticks, the motor runs and is reported as off. **So fit the clamp, and give the plant's program the motor's current too, if it has it** |
| The motor's current is far above the clamp's range, as during a start | `current` shows too little, but `running` still notices it |

## Circuit board

The pictures of the board are [at the top of this page](#heavy-motor-link).

This product needs its circuit board. The permit circuit is too important for a perfboard version, so we don't give one.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/motor_control_unit_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

| In [`hardware/pcb`](hardware/pcb) | For |
|---|---|
| `motor_control_unit.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Changing the board in KiCad 9 |
| [`motor_control_unit_gerbers.zip`](hardware/pcb/fabrication/motor_control_unit_gerbers.zip) | The board maker. Order **4 layers**, 1.6 mm, lead-free finish |
| [`motor_control_unit_parts_list.csv`](hardware/pcb/fabrication/motor_control_unit_parts_list.csv), [`motor_control_unit_placement.csv`](hardware/pcb/fabrication/motor_control_unit_placement.csv) | Having the small parts fitted. Choose the shop's part numbers yourself, and check each part's direction in the maker's preview |
| [`motor_control_unit_schematic.pdf`](hardware/pcb/fabrication/motor_control_unit_schematic.pdf), [`motor_control_unit_assembly_drawing.pdf`](hardware/pcb/fabrication/motor_control_unit_assembly_drawing.pdf) | Building and reviewing. The drawing has every part's name. Some did not fit on the board itself |

**Assembly:**

1. Have the board maker solder the small parts, or do it yourself with the assembly drawing. Then solder the converter, the capacitor (mind its plus), the terminals and the plugs.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with these wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short.
3. Solder two rows of 7 pins for the radio board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Never plug it straight onto the XIAO here. Fit the antenna.
4. Check with a meter that BAT+ and GND, 3V3 and GND, 5V and GND, and SUPPLY + and − are not joined.
5. Give it power from USB first, without the lithium cell and with nothing on the terminals. Load the program. Take USB off.
6. Cut all soldered pins under the board to 2 mm or less. Lay the board on the case's four posts and hold it with four **M2 × 5 mm** screws. Longer ones can come through the floor.
7. Check the pack's polarity with a meter, and plug it in.

The computer found no part of the board in the way in the case. The heights of the radio board's socket (8.5 mm) and pins are our estimates, and leave little room under the lid, so measure a kit before you order boards.

It is the same board as in the [starter add-on](https://github.com/boodskap/motor-starter-addon). The EXTENSION pins are for other products of that family. Leave them free.

## Loading the firmware

> [!WARNING]
> Never connect the XIAO to a computer while wires are on the terminals SUPPLY or PANEL. For an update of a unit that is fitted, the plant's electrician isolates and locks off the motor and the supply, and undoes and insulates them. **Fit the antenna before you power the radio.**

1. In the Arduino IDE's Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/heavy_motor_link`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.
4. Open the Serial Monitor with line ending "New Line" and type `key`. It shows the unit's number and its own secret key. Write both down and keep the key to yourself: **whoever has it can start the motor.**

You don't change `LINK_KEY` for this product. It isn't used.

## Putting it together

Finish all the soldering before the LiPo cell goes in, and **never cut or solder on the board while the pack is plugged in.**

1. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening, and crimp the BATTERY plug on.
2. Keep the four wall screw holes free: two are beside the board, and two are under the pack. Lay the antenna flat along a side wall.
3. Wire the pack: first OUT+ and OUT− to the flat half of the contacts, and the cell last, red to B+ and black to B−. Keep the cell's bare wires apart all the time, do not solder onto the cell itself, and if its plug has to go, change **one wire at a time**.
4. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover.

## Testing it on the table

**Do this before the plant's engineer comes.** You need the 24 V supply, two 24 V relays as K1 and K2, and four switches from 24 to R, M, T and V. Feed all four switches by **one** wire from 24, because one test takes it out. No mains. Bridge A to B if the clamp is not on them. Set `rest_s` to 60, `proof_s` to 10 and `most_starts` to 50 for these tests, and put your own values back afterwards.

**Press Start only when the rest is over,** a minute after the last stop: before that, every unit refuses. And read the reason on the page: a locked unit says "It was stopped at the motor, or its protection tripped", and nothing else counts as a lock.

**Whenever K1 lets go, open M within 10 seconds,** as a contactor would, unless the table says otherwise.

| Do this | It should |
|---|---|
| Close R, T and V, and open M. Press the XIAO's reset button, wait until the page hears the unit, and press Start within the first minute | refuse: the motor has to rest for a minute after the unit starts |
| After a minute, open V and press Start | refuse, "The plant's own control does not allow it". Close V: nothing happens |
| Press Start | pull K1, then K2 for under a second. If you don't close M within 10 seconds, K1 lets go, the page shows `not_obeyed`, and it refuses a new start until you have opened R for 2 seconds, with T and V closed |
| Start again after the rest, and close M | keep K1 and report `running` |
| Open V while it runs | go on as before. **Close V again** |
| Press Stop, but leave M closed for 15 seconds. Then open it | drop K1 at once, show `not_obeyed` after 10 seconds, and refuse a start after the rest until you have opened R for 2 seconds |
| While it runs, open R | drop K1 and stay off when you close it again |
| While it runs, open M and leave it open (stopped by the plant) | drop K1, and refuse a start until you have opened R for 2 seconds |
| While it runs, open T (a trip), and then M | drop K1, and refuse a start until you have closed T again and then opened R for 2 seconds |
| Lock it like that again. With M open, take out the one wire that feeds the four switches for 5 seconds, and put it back (a loose 24 V wire) | leave `running` out of the report meanwhile, and still refuse a start until you have opened R alone for 2 seconds |
| While it runs, pull the 24 V | drop K1, and report `mains_on` = 0 from the battery |
| While it runs, switch the receiver off | drop K1 after 15 minutes. Set `link_loss_min` to 3 for this test, and back again |
| While it runs, press the XIAO's reset button | drop K1 within about a second, and stay off |

**If any of these fails, do not connect it to a plant.**

## Fitting it

**The plant's engineer is in charge of this part,** under the plant's own permit-to-work rules.

1. Write down first what happens if this motor stops at any moment, and if it starts at any moment. If either can hurt someone, don't go on.
2. Choose the place: a dry indoor wall within 10 m of the cabinet, below 40 °C and out of the sun, because of the lithium cell. Not inside a metal cabinet, because no radio gets out. In dust or spray, put it in a bigger plastic box with a gasket.
3. Isolate the cabinet, lock it and prove it dead.
4. Screw the case to the wall with **all four** screws, cables downward. Lay both cables in their grooves, and screw a cable bar down on each until it can't be pulled through. The clamp's thin lead comes in through the small hole between them. A cable tie through the tunnel under it holds it.
5. Fit K1 to K6 and wire them as in the diagram. Keep the unit's 24 V wires apart from the others, in their own sleeve or duct. Take the plus for them only from the unit's own terminal 24. Check in the relays' data sheets that both sides have protective separation. No relay may carry the unit's 24 V and another voltage on contacts beside each other. Clip the clamp round **one** wire with undamaged insulation, and lead its thin wires away from all other terminals, in a sleeve made for the highest voltage there.
6. Load and check the [plant's program](plant/README.md).
7. Put the horn and the sign at the machine.
8. **With the feeder in its test position or the motor's wires off,** go through the [plant's test table](plant/README.md#trying-it-before-the-motor-moves). **Isolate, lock and prove dead again before you put the motor's wires back,** and earth where the plant's rules say so. Then try it with the motor, with somebody at the machine's own stop button, and check first which way it turns.
9. **If a clamp is fitted, compare `current` with the plant's own meter** while the motor runs. A clamp that is not round the right wire shows 0 A, and the unit can't tell.

**Once a year,** and after every change of the program: repeat the plant's test table.

## Setting it up

1. Open the [receiver's](https://github.com/boodskap/lora-receiver) page. Under **Add a motor unit**, enter the unit's number and key. Do that at the receiver, and not over a network you share with others.
2. Give it the plant's own tag and a name, such as "P-101A, cooling water pump".
3. Fill in the settings.

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 60 | Time between reports. A change is told at once |
| `rest_s` | 1800 | Least rest between a stop and the next request, in seconds, up to 2 hours. It also runs after the unit itself starts. The motor's maker says how long. The plant's protection has to know it too. Below 5 it counts as 5 |
| `most_starts` | 4 | Most starts by radio in 24 hours. The plant's own don't count here |
| `link_loss_min` | 15 | Ends the request after this many minutes without the receiver. It has to be at least 3 times `period_s`, or the request ends by itself. 0 never does: then a motor that was started by radio can't be stopped by radio while the link is down |
| `proof_s` | 45 | The contactor or breaker has to follow within this time, the horn included. At most 120 |
| `motor_ma` | 0 | The current on the motor's plate, in mA. **0 means that no clamp is fitted,** and then no current is reported |
| `clamp_amps` | 5 | Amperes in the motor's cable for 1 V from the clamp, see below |

**`clamp_amps`** for the 5 A clamp on a current transformer's wire is 5 × the transformer's ratio:

| Current transformer | `clamp_amps` |
|---|---|
| 200/5 A | 200 |
| 600/5 A | 600 |
| 300/1 A | 1500 |
| none, a clamp of 30 A with 1 V output round the motor's own wire | 30 |

Below about a thirtieth of `clamp_amps`, a current doesn't count as "running": 50 A with a 300/1 A transformer. That has to be well below what the motor takes without load, or a stuck contactor can be missed.

The highest value is 5000. For a bigger transformer, such as 1200/1 A, lead its insulated wire through the clamp twice if it has enough slack, and enter half: 3000. If it has not, leave the clamp away. Never open the circuit for it.

> [!CAUTION]
> **Orders from Boodskap and automatic rules ask for a start while nobody is looking.** Leave both off unless the plant's horn, guards and interlocks are proved. Anybody who can use your Board can ask for a start, so be careful whom you invite. The stop on a Board works only if you allowed it, and only while the internet does.

### What it reports

| Name | Meaning |
|---|---|
| `running` | the contactor or breaker is closed, or the clamp sees current although the contact says off. After a stop it turns to 0 only when that current is gone too. **Missing while `mains_on` is 0**, because the unit can't see the contacts without its 24 V, and while R, M and T all read open |
| `remote_allowed` | the plant has chosen the radio link |
| `tripped` | the protection has tripped, a stop button is latched, or the controller has stopped |
| `not_obeyed` | the motor did not start or stop as asked. It stays on until somebody has released it at the plant, or, after a start that failed, until the next start that is accepted. **Send somebody** |
| `refused` | why the last start was refused, as a [number](https://github.com/boodskap/lora-receiver/blob/main/protocol/PROTOCOL.md#orders-to-motor-units) |
| `sensor_fault` | the unit can't read its inputs, or the clamp's wire is broken although `motor_ma` is set |
| `current`, `run_time`, `starts_24h` | amperes in the motor's cable, minutes of this or the last run, starts by radio in the last 24 hours |
| `mains_on` | the unit's 24 V supply is there |

**`running` = 0 does not mean that the motor is safe to touch.**

With a LoRaWAN gateway the unit can report, but it takes no orders there. The change to it restarts the unit, so the plant stops a running motor. Use the home receiver. [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) is for the reports.

## Its battery

It is there to report a power cut. With the supply connected, the XIAO keeps a full pack full, but charges with only about 50 mA. **To charge it the first time,** press the button at the pack's end, lift that end out, and plug a USB-C charger into the pack. It takes two to three hours. The unit listens all the time, so without its supply a full pack lasts a week or so by our estimate, not months.

> [!WARNING]
> - Charge where you can see it, on a hard surface, at room temperature. The charger gets warm, so keep its slots open.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Do not use a swollen, dented or unprotected cell. A cell that is kept full for years in a warm room can swell, so look at it once a year.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits and cautions

- **The unit protects nothing, and is no part of the plant's safety system.** Protection, interlocks, earthing and emergency stop do their work without it.
- **The stop order needs radio.** The receiver repeats it for a minute. If there is no answer, use the plant's own stop.
- **A motor that the plant runs itself** is only reported. None of the unit's limits count then.
- **Changing over from the link to the plant stops the motor** in the example program. The plant can't take it over while it runs.
- **The rest time, the count of starts and the unit's own lock** begin again after the unit itself restarts without its battery. The plant has to keep its own.
- `RESET_AT_MOTOR` in [`config.h`](firmware/heavy_motor_link/config.h) keeps the page from starting after a trip, a stop by the plant, or a start or stop that was not obeyed. Leave it on.
- **Privacy and security.** Orders and reports are signed, so they can't be forged without the key, but they are not encrypted. Ask the plant's security people before you add any radio link to its control system.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the motor control unit and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 220 x 195 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This is a proof of concept. A company that takes it further should at least do this:

**Test what is only calculated**
- The example program in real PLCs of several makers, with real relays, slow scans and restarts at every moment.
- Hold and release times of the permit circuit at 0 to 60 °C, with every single part opened and shorted, one at a time.
- Surges, bursts and induced voltage on 10 m of panel cable beside high-voltage switchgear and drives, and swapped or shorted wires at every terminal.
- The clamp on current transformers of 1 A and 5 A, also at the current of a short circuit.
- Radio range inside steel buildings.

**Improve**
- Two permit relays with forced-guided contacts, checked against each other before each start.
- A request over the plant's own network (Modbus TCP, PROFINET, OPC UA) beside the wired one, so that the plant's reasons for a refusal reach the page.
- One certified radio module on the board, signed updates by radio, and keys in a secure element.
- A DIN rail housing with an outside antenna, plug-in terminals, and a supply on board from a certified module.
- A record of who asked for what, and a second person's confirmation for each start.

**Ask a test lab and the plant's safety engineer about**
- A risk assessment for the machine (ISO 12100) and its control circuit (IEC 60204-1). Whether a remote start is allowed at all depends on the machine.
- Functional safety, if anybody wants to rely on the stop: IEC 61511, IEC 62061 or ISO 13849-1. This design does not claim any of it.
- Security of industrial control systems: IEC 62443.
- Electronic equipment and electromagnetic compatibility: IEC 61010-1 or IEC 62368-1, IEC 61000-6-2 and -6-4, and IEC 61000-6-5 near high-voltage switchgear.
- India's Factories Act and state rules, the Central Electricity Authority's safety regulations, and quality control orders for switchgear and machinery, which have changed several times.
- The lithium cell: IEC 62133-2, with BIS registration in India, and UN 38.3 for transport.
- Equipment type approval of the radio by India's WPC, and the rules of every other country of sale.

This list comes from general knowledge of such products. It is a start for that talk, and not a statement of which rules apply.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/heavy_motor_link`](firmware/heavy_motor_link) | The program. `motor_logic.h` decides when the motor may run, `panel.h` reads the board. `sensor_node.h`, `sensor_link.h`, `order_node.h`, `order_link.h` and `own_key.h` are shared and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`plant`](plant) | What the plant has to do, and an example program for its PLC |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh`, and `tests/plant/run.sh` for the PLC's program |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
