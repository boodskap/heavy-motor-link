(* What the plant's PLC does with the two requests of the heavy motor link. An example, to be adapted
   and tested by the plant's own engineer. IEC 61131-3 structured text, standard blocks only.

   It decides. The radio unit only asks, and a request is never a reason to skip a check.
   This block is not a safety function. Emergency stop, protection relay and interlocks that keep
   people safe act on the contactor or breaker without this program. *)

FUNCTION_BLOCK HeavyMotorLink
  VAR_INPUT
    RunPermit    : BOOL;  (* K1, normally open contact: "the motor may run" *)
    NoPermit     : BOOL;  (* K1, normally closed contact: always the opposite *)
    StartRequest : BOOL;  (* K2, normally open contact: closed for under a second *)
    LinkChosen   : BOOL;  (* the plant has chosen the radio link as the place this motor is started from *)
    ReadyToStart : BOOL;  (* oil, cooling, valves, rest time of the motor: everything needed before a start *)
    ProtectionOk : BOOL;  (* protection relay healthy and not tripped *)
    StopChainOk  : BOOL;  (* no stop button pressed, no emergency stop latched *)
    Running      : BOOL;  (* auxiliary contact of the contactor or breaker itself *)
    Release      : BOOL;  (* button at the plant: somebody has looked, a new request may come *)
    WarnFor      : TIME := T#10s;  (* horn before each start *)
    StartWithin  : TIME := T#20s;  (* from the command to the auxiliary contact *)
    StopWithin   : TIME := T#30s;
  END_VAR
  VAR_OUTPUT
    Run        : BOOL;  (* on: start sequence. Off: the plant's normal stop *)
    Horn       : BOOL;
    ToRemote   : BOOL;  (* relay to terminal R *)
    ToHealthy  : BOOL;  (* relay to terminal T *)
    ToReady    : BOOL;  (* relay to terminal V *)
    Taken      : BOOL;  (* the motor belongs to the link: the plant's own command must not count now *)
    Locked     : BOOL;  (* waits for Release *)
    Fault      : INT;   (* stays until the release, 4 and 5 replace the others: 0 none,
                           1 contacts of K1 disagree, 2 start contact stuck, 3 did not start,
                           4 runs without a command, 5 does not stop, 6 stopped by something else,
                           7 contact of K1 stays closed *)
  END_VAR
  VAR
    State      : INT;   (* 0 off, 1 warning, 2 starting, 3 running, 4 stopping *)
    Mine       : BOOL;  (* the link has been chosen while the motor stood still *)
    Armed      : BOOL;  (* both contacts were seen open since the last request *)
    Asked      : BOOL;
    MayGoOn    : BOOL;
    StartEdge  : R_TRIG;
    ReleaseWorks : BOOL;
    Pressed    : BOOL;
    Live       : BOOL;  (* the two contacts of K1 differ, so the inputs have their voltage *)
    Begun      : BOOL;
    Disagree, StuckStart, LongStart, Unasked, Warn, NoStart, NoStop, ReleaseOpen, PermitStays, Closed, Opened : TON;
    Away       : TP;
  END_VAR
  VAR RETAIN
    Released   : BOOL;  (* starts as FALSE: a PLC that has lost its memory waits for a person too *)
    Ours       : BOOL;  (* this program has switched the motor on and has not seen it stop *)
    Seen       : INT;   (* the fault *)
  END_VAR

  StartEdge(CLK := StartRequest);
  Live := RunPermit <> NoPermit;

  (* A release button that is stuck or taped does not count, also not when the inputs lose their voltage for
     a moment: before each press it has to be seen open for a second *)
  ReleaseOpen(IN := Live AND NOT Release, PT := T#1s);
  IF ReleaseOpen.Q THEN ReleaseWorks := TRUE; END_IF;
  IF NOT Live THEN ReleaseWorks := FALSE; END_IF;
  Pressed := Release AND ReleaseWorks;
  IF Release THEN ReleaseWorks := FALSE; END_IF;

  (* After a restart of the PLC: a motor that this program had started has to stop *)
  IF Ours AND NOT Begun THEN State := 4; END_IF;
  Begun := TRUE;

  (* The contacts themselves *)
  Disagree(IN := NOT Live, PT := T#500ms);
  StuckStart(IN := StartRequest AND NOT RunPermit, PT := T#500ms);
  LongStart(IN := StartRequest, PT := T#3s);
  IF Disagree.Q THEN IF Seen = 0 THEN Seen := 1; END_IF; Released := FALSE; END_IF;
  IF StuckStart.Q OR LongStart.Q THEN IF Seen = 0 THEN Seen := 2; END_IF; Released := FALSE; END_IF;

  (* The unit lets go of a request that failed after its proof_s, which is 120 s at most *)
  PermitStays(IN := State = 0 AND RunPermit, PT := T#130s);
  IF PermitStays.Q THEN IF Seen = 0 THEN Seen := 7; END_IF; Released := FALSE; END_IF;

  (* A trip or a stop at the motor waits for somebody, also while the motor stands still *)
  IF NOT ProtectionOk OR NOT StopChainOk THEN Released := FALSE; END_IF;

  (* The link takes over only a motor that stands still *)
  IF NOT LinkChosen THEN Mine := FALSE;
  ELSIF NOT Running AND State = 0 THEN Mine := TRUE;
  END_IF;

  (* One request for one start: a stuck contact can't ask twice, and a refused request is forgotten *)
  Asked := StartEdge.Q AND RunPermit AND NOT NoPermit AND Armed;
  IF StartEdge.Q THEN Armed := FALSE; END_IF;
  IF NoPermit AND NOT RunPermit AND NOT StartRequest THEN Armed := TRUE; END_IF;

  MayGoOn := RunPermit AND NOT Disagree.Q AND Mine AND ProtectionOk AND StopChainOk;

  Unasked(IN := State = 0 AND Mine AND Running, PT := T#1s);
  IF Unasked.Q THEN Seen := 4; Released := FALSE; END_IF;

  Warn(IN := State = 1, PT := WarnFor);
  NoStart(IN := State = 2 AND NOT Running, PT := StartWithin);
  NoStop(IN := State = 4, PT := StopWithin);
  Closed(IN := State = 2 AND Running, PT := T#200ms);          (* a contact bounces when it closes *)
  Opened(IN := State = 4 AND NOT Running AND Live, PT := T#500ms);  (* off only counts while the inputs work *)

  CASE State OF
    0: IF Asked AND MayGoOn AND ReadyToStart AND NOT Running AND Released THEN State := 1; END_IF;
    1: IF NOT MayGoOn OR NOT ReadyToStart OR NOT Released OR Running THEN State := 0;
       ELSIF Warn.Q THEN State := 2;
       END_IF;
    2: IF NOT MayGoOn THEN State := 4;
       ELSIF Closed.Q THEN State := 3;
       ELSIF NoStart.Q THEN IF Seen = 0 THEN Seen := 3; END_IF; Released := FALSE; State := 4;
       END_IF;
    3: IF NOT Running THEN  (* first: the unit lets go at once *)
         IF Seen = 0 THEN Seen := 6; END_IF;
         Released := FALSE; State := 4;
       ELSIF NOT MayGoOn THEN State := 4;
       END_IF;
    4: IF Opened.Q THEN State := 0;
       ELSIF NoStop.Q THEN Seen := 5; Released := FALSE;
       END_IF;
  END_CASE;

  (* Somebody at the plant releases it, and only when everything is at rest *)
  IF Pressed AND State = 0 AND NOT Running AND ProtectionOk AND StopChainOk
     AND NoPermit AND NOT RunPermit AND NOT StartRequest THEN
    Released := TRUE;
    Seen := 0;
    Away(IN := FALSE);
    Away(IN := TRUE, PT := T#3s);
  ELSE
    Away(IN := Away.Q, PT := T#3s);
  END_IF;

  Ours := State >= 2 OR Unasked.Q;
  Run := State = 2 OR State = 3;    (* a level: open the breaker whenever it is FALSE, not only when it falls *)
  Horn := State = 1 OR State = 2;   (* until the motor is on: a breaker may take its time *)
  Taken := Mine OR State = 4;
  Fault := Seen;
  Locked := NOT Released;
  (* Open for 3 seconds at a release: this releases the radio unit as well. Closed after a motor did
     not stop, so that the unit reports it even if the plant has been chosen meanwhile *)
  ToRemote := (Mine OR Seen = 4 OR Seen = 5) AND NOT Away.Q;
  ToHealthy := ProtectionOk AND StopChainOk AND Fault <> 4;  (* with 4, the unit must not take the motor for its own *)
  ToReady := (ReadyToStart AND Released AND NOT Running)
             OR Away.Q;  (* the unit believes an open R only while T and V are closed: else a wire may be off *)
END_FUNCTION_BLOCK
