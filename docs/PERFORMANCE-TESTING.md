# Performance testing

Reports are local CSV files in `PerformanceReports`. Start and stop recording
from the right-click menu. Starting again creates another file. Keep the whole
file, including its first line. CSV files can be sent directly for analysis.

For comparisons, use the same game settings, layout, display resolution, power
mode and plugged-in state. Let loading settle before each 30–60 second run.
Keep recording software off for the baseline; do a separate run with it on.
Note the Surface model and whether it was hot or running on battery.

Suggested separate runs:

- Desktop play with background off, then the same play with background on.
- Debug and building: place, overlap, move, erase, undo, save and reload.
- The same large layout while running and jumping through it.
- Water entry/exit, bubbles and animated scenery.
- Buddy, opponents and multiplayer with the same player count.
- Individual bosses and boss rush, including water encounters.
- Random items/monitors at recorded counts and repeat intervals; also test Stop.
- A longer session with repeated menus, background changes and editing.

The report measures the situations actually played; it does not automatically
exercise every feature. Keep a short note of the run and any visible slowdown.
Detailed CSV reports are available starting with version 1.3.

Timing guide: a 60 FPS frame is about 16.67 ms. Compare slow-frame counts, p95,
p99 and worst intervals, alongside FPS. Menu pauses/loading can create long
intervals and are not automatically classified as gameplay failures. CPU is
aggregate milliseconds per second across the game and its current background
and boss workers, not a percentage of the whole computer. Short-lived/replaced
workers may be undercounted during a transition. Memory is private MB for the
same processes. Entity count includes allocated entities, not just visible ones.

Update timing covers the main game update callbacks. Draw includes terrain and
presentation; these columns overlap and must not be added together. Timing is
wall-clock CPU-side callback time, not a GPU benchmark. Reports do not measure
input latency or prove that every gameplay mechanic behaves correctly. Leave
reporting off outside tests to avoid its small measurement overhead.


Preview 14 adds `native_boss_draw_mean_ms`, `native_boss_sequence` and
`background_sequence`. Worker sequences are cumulative frame counts; compare
changes over elapsed time within the same encounter/background. They reset
when a worker restarts. A custom boss without a separate worker has sequence 0.
This helps distinguish parent-overlay FPS from native worker progress.

For the next Surface pass, keep the same 800x600 resolution and power mode.
Repeat the original tests, then add a larger animated build, a menu-open sample,
and Tornado, Dive Eggman, Laundro-Mobile or Heavy Gunner. Use separate reports
for different situations where practical. Include visible stutters even if the
average FPS looks good. Boss tests here covered sampled phases, not every attack
or long-term thermal condition.
