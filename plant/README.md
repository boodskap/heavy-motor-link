# What the plant has to do

The radio unit asks. **The plant's own controller decides, and it alone switches the motor.** This page is for the engineer who writes that program, in a PLC, an intelligent motor control centre, or a motor protection relay with free inputs, outputs and logic. If your controller can't do what is in the table below, don't connect the unit to it.

[`heavy_motor_link.st`](heavy_motor_link.st) is a complete example in IEC 61131-3 structured text, with standard blocks only.

> [!IMPORTANT]
> The example was compiled with [MATIEC](https://github.com/beremiz/matiec) and tested on a computer, joined to the unit's own rules. It has never run in a PLC. It is not a safety function and has no safety level. Emergency stop, protection relay, and every interlock that keeps people safe have to act on the contactor or breaker without it.

## The signals

| From the unit | Means |
|---|---|
| K1, normally open contact: `RunPermit` | Closed as long as the unit asks for the motor to run. **When it opens, stop the motor** |
| K1, normally closed contact: `NoPermit` | Always the opposite. If both say the same for half a second, a wire or the relay is faulty: stop, and lock |
| K2, normally open contact: `StartRequest` | Closes about 0.1 s after K1, for 0.8 s. It asks for one start |

| To the unit | Closed means | Rules |
|---|---|---|
| K3 to R, `ToRemote` | The plant has chosen the radio link for this motor | Close it only while the motor stands still. If the plant itself starts the motor while R is closed, open T: the unit then lets go and reports a fault. If a motor does not stop, keep R closed, or the unit can't report it |
| K4 to M | The motor's contactor or breaker is closed | From an auxiliary contact of its own, and not from the program. The input `Running` gets **a second auxiliary contact**: K4's circuit may carry 110 or 230 V, which must never reach a 24 V input |
| K5 to T, `ToHealthy` | Nothing has tripped, no stop button is pressed | Opens at a trip |
| K6 to V, `ToReady` | Everything needed for a start is there | The unit looks at it only before a start, so it may open when the motor runs |

A controller that stops, or loses its power, has to let K3, K5 and K6 go.

## The rules

1. **Never into a coil.** K1 and K2 go to inputs of the controller. They never go into the closing or tripping circuit of a breaker, into a contactor's coil circuit, or across a start button.
2. **A start needs both, in the right order.** First `RunPermit`, then a new pulse on `StartRequest`. Look for the moment when the pulse begins, and don't act on a contact that is simply closed. With a slow program both may arrive in the same round. That is fine.
3. **One request, one start.** Before the next start, both contacts must have been seen open. So a stuck relay can't start the motor a second time.
4. **A request that comes at the wrong time is forgotten.** Don't store it until the motor is ready.
5. **Warn first.** A horn or light at the machine, long enough for a person to get away, before every start, and on until the contactor or breaker has closed. The motor may start at any hour, asked for by somebody far away.
6. **Everything the plant checks before its own starts counts here too:** oil, cooling, valves, starts per hour, thermal state, permits to work.
7. **When `RunPermit` opens, stop,** also during the warning. While the motor belongs to the link, open the contactor or breaker for as long as `Run` is off, and not only at the moment it goes off: a restart of the PLC can swallow that moment. How the motor is stopped, at once or gently, is for the plant to say. If a sudden stop of this motor is dangerous, don't connect the unit.
8. **After a trip, a stop at the motor, or a start or stop that failed, wait for a person** at the plant to press a release button. Keep that memory through a restart, and if the memory is lost, wait for a person too. A release button that is stuck or taped down must not count.
9. **That release also opens K3 for 3 seconds, with K5 and K6 closed.** The unit has a lock of its own for the same events, and this releases it. If all three were open, it would take that for a broken wire and stay locked. Never let the program do it by itself.
10. **A stuck K2 shows at rest:** `StartRequest` without `RunPermit`, or for more than 3 seconds. Block the next start and raise an alarm.

## Joining it to the plant's own command

The output `Taken` says whose motor it is. While it is on, only `Run` counts, and the plant's own command is wiped out, not just held back:

    IF Taken THEN PlantCommand := FALSE; END_IF;
    MotorOn := Run OR PlantCommand;

`PlantCommand` is what the plant's program remembers after its own start button or sequence, with its own warning before it. It must not be a switch that stays on: the motor would then start by itself when the link is given up.

`MotorOn` opens the contactor or breaker whenever it is FALSE. The link takes over only a motor that stands still, so choosing it doesn't stop a motor that the plant runs.

Call the block only once the inputs are valid after the PLC's start. Before that it takes them for a trip, and waits for a release.

## Times

| Unit | Has to be longer than |
|---|---|
| `proof_s` (45 s at first, 120 at most) | the warning + the longest time to start, and also the longest time to stop, with 5 seconds to spare |
| `rest_s` (30 minutes at first), `most_starts` (4 a day) | A second line only. The plant's own protection counts the starts |

The horn sounds during the 10 s of warning and until the motor is on. The example uses 20 s to start and 30 s to stop. The time to start ends when the contactor or breaker closes, not when the motor is at full speed. Read the inputs at least ten times a second.

## Faults that the example reports

| `Fault` | What happened | It then |
|---|---|---|
| 1 | The two contacts of K1 disagree | stops the motor, waits for a release |
| 2 | The start contact is stuck | lets the motor run, allows no new start |
| 3 | The contactor or breaker did not close in time | takes the command away, waits for a release |
| 4 | The motor runs without a command | raises the alarm, waits for a release |
| 5 | The motor does not stop, or the inputs don't let the program see it | raises the alarm. **Somebody has to open the isolator or the breaker upstream** |
| 6 | Something else stopped the motor | waits for a release |
| 7 | K1 stays closed for more than 130 s although nothing runs | allows no start, waits for a release |

The first fault is shown until the release, also after a restart of the PLC. Only 4 and 5 replace another one.

A release works only when the button was open for a second before, the motor stands still, nothing is tripped, and both relays are open. After fault 3 the unit still holds K1 until its `proof_s` is over, so wait for that and press again.

**The first release:** after the program is loaded, and whenever the PLC has lost its retained memory, it waits for one release. `Released`, `Ours` and `Seen` have to be in retained memory. Check that they are in your PLC. **After lost memory, go and see that the motor is off before you press release:** the program no longer knows that it had started it, and can't raise an alarm for it.

## Trying it before the motor moves

Withdraw the breaker or feeder to its **test position**, or isolate, lock and prove dead, and take the motor's wires off. Then go through every rule above with the real relays, and through each row of this table.

**Never bridge a contact or undo a wire under voltage:** inputs of 110 or 220 V DC can kill. For each row that needs it, fit a switch or a disconnect terminal beforehand, with the cabinet isolated, locked and proved dead. Isolate it again to take them out. Bridge a contact only with its own two terminals, and never from one of the unit's 24 V terminals to the plant's side.

Ask for a start only when the unit's rest is over, and read the reason on the page if it refuses, or the row proves nothing.

For these tests, set the unit's `rest_s` to 60 and `most_starts` to 50, and **put the plant's values back afterwards**. After every row in which something was bridged, broken, stopped or tripped, put it back and press release. Between two starts, stop it and wait a minute.

| Do this | The plant should |
|---|---|
| Ask for a start | sound the horn, then close the contactor or breaker once |
| Ask for a start, and stop during the horn | not start |
| Bridge K1's normally open contact by hand | do nothing, and show fault 1 |
| Take the wire off K1's normally closed contact | do nothing, and show fault 1 |
| Bridge K2's contact by hand for 5 seconds | do nothing, and show fault 2 |
| While it is closed, take the wire off K1's normally open contact | open it |
| While it is closed, switch the unit's supply off | open it |
| While it is closed, stop the PLC | open it, by the plant's own means |
| While it is closed, press the stop button, and let go | open it, and refuse a new start until released |
| Trip the protection relay with its test function | open it, and refuse a new start until released |
| Lock it with the stop button, and switch the PLC off and on | still refuse a start until released |
| Press release while the stop button is still latched | stay locked |
| Latch the stop button, hold the release button down, switch the PLC off, free the stop button, and switch the PLC on | stay locked, until the release button is let go for a second and pressed again |
| The same with the inputs' supply in place of the PLC | stay locked in the same way |
| Hold the closed signal at `Running`, ask for a stop, and switch the PLC off and on | show fault 5 again |
| While it is closed, choose the plant instead of the link | open it |
| Ask for a stop with the closed signal at `Running` and K4 held by hand | show fault 5, and the unit reports `not_obeyed` |
| While it is closed, switch the receiver off | open it after `link_loss_min` |
| Choose the link while the motor is run by the plant | keep it running, and not close K3 |

**If the motor's wires were off,** isolate, lock and prove dead before they go back, and check which way the motor turns.

## Testing the example on a computer

    MATIEC=/path/to/matiec tests/plant/run.sh

This turns the text into C, joins it to the unit's [`motor_logic.h`](../firmware/heavy_motor_link/motor_logic.h), and plays starts, stops, stuck relays, broken wires, trips and restarts.
