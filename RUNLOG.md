# Run Log

## Run 1: The Baseline Reality Check
* **Profile:** A.json and B.json
* **Delay:** 45 ms / 85 ms
* **Miss %:** 100%
* **Overhead:** 2.02x
* **Changes & Why:** I tried a basic N and N-1 piggybacking approach so I wouldn't have to deal with round-trip feedback delays over a flaky network. It completely bombed. The overhead was just over the 2.0x limit because of the 4-byte sequence headers adding up on every packet (324B / 160B). Also, using a thread-sleep loop on the receiver end messed up the timing with the harness deadlines, causing everything to be judged as late.

## Run 2: Fixing the Overhead (Profile A)
* **Profile:** A.json
* **Delay_ms:** 65
* **Miss %:** < 1.0%
* **Overhead:** ~1.95x
* **Changes & Why:** I realized the player accepts early packets, so I completely ripped out the sleeping/buffering thread. Now the receiver just routes valid packets instantly. To fix the bandwidth cap issue, I added a quick modulo check (`seq % 14 != 0`) to skip the piggyback payload on every 14th frame. Passed Profile A easily.

## Run 3: Stress Testing (Profile B)
* **Profile:** B.json
* **Delay_ms:** 105
* **Miss %:** < 1.0%
* **Overhead:** ~1.95x
* **Changes & Why:** Bumped the delay to 105 ms for the moderate profile. This gives enough time for the 80 ms maximum network jitter to pass, plus the 20 ms gap required for the next frame (carrying the recovered payload) to actually arrive. Worked perfectly.
