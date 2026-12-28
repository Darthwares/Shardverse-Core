# Bellwater rendering and performance review

I reviewed excerpts of seven Unreal Engine videos through the public YouTube player. Each timestamp below links to a sampled frame. I checked the surrounding transcript for the speaker's reasoning. This was a visual and transcript review of selected passages, without audio or full-length viewing. The checks below are recommendations. Only measurements in Bellwater can establish the effect on this build.

## Establish what is slow

**Lighting in UE5, Scaling for Quality & Performance · Unreal Fest Bali 2025** · [09:00](https://www.youtube.com/watch?v=Q1whHlGJB_o&t=540s) · [09:58](https://www.youtube.com/watch?v=Q1whHlGJB_o&t=598s)

The presenter shows a benchmark setup in Insights, followed by a particularly expensive city view. The team used fixed cameras to isolate the cost of lighting and compare Lumen against other configurations. In Bellwater, lock the camera and clock at the market, First Quay and High Watch. Record weather and water level. Compare the same builds and save state with one rendering change per run. Include a view from beneath the trees looking through the market at the lit bell. Keep the worst location visible in the results.

**Mastering Performance Analysis with Unreal Insights · Unreal Fest Bali 2025** · [19:37](https://www.youtube.com/watch?v=HQLYkwoDoT4&t=1177s) · [31:24](https://www.youtube.com/watch?v=HQLYkwoDoT4&t=1884s)

The slides separate GPU pass timings from file access and async loading. Capture the CPU, GPU and frame tracks together where available. Inspect the longest passes before reducing lighting quality. Trace loading separately when entering town for the first time. Report unsupported GPU tracks as unavailable. A system-wide GPU utilization sample cannot tell us which pass dominates.

**Profiling with Purpose · Unreal Fest Stockholm 2025** · [24:25](https://www.youtube.com/watch?v=C-AjCqjKRSs&t=1465s) · [27:30](https://www.youtube.com/watch?v=C-AjCqjKRSs&t=1650s)

The speakers use a trace to find characters simulated in later encounters. They then investigate immediate skeletal updates when animation changes. Profile the first class change, first attack and subsequent attacks separately. Look for animation evaluation spikes while turning toward a group of players. Offscreen pose work can be reduced on clients. Keep combat, collision and world history authoritative on the host. A second player must still see accurate attacks when the first player turns away.

## Keep depth and silhouettes while reducing unnecessary work

**Virtualize Everything · Unreal Fest Gold Coast 2024** · [38:48](https://www.youtube.com/watch?v=inGlMVhYB1s&t=2328s) · [41:01](https://www.youtube.com/watch?v=inGlMVhYB1s&t=2461s)

A slide connects shadow caching to the distance at which vertex movement stops. A moving Ferris wheel casts a long shadow in the following example. In Bellwater, use the virtual shadow map cache visualization while moving past a windblown tree. Repeat with the sun held still to separate wind from time-of-day changes. Check for a visible split between moving foliage and its shadow at each transition.

**UE5, Virtual Shadow Map Performance with Foliage** · [07:29](https://www.youtube.com/watch?v=AobyMegpUMg&t=449s) · [10:45](https://www.youtube.com/watch?v=AobyMegpUMg&t=645s)

The demonstration moves from an overview of a grassy valley to a character walking a trail. The author observes shadows disappearing close to the player after changing the distant grass settings. Walk both directions along the High Watch ascent under low sun. Compare foreground contact, tree canopy shadows and changes in the grass verge at normal running speed. Reject visible bands of shadow popping even when the timing improves.

**Nanite vs LODs for Foliage in UE5** · [13:30](https://www.youtube.com/watch?v=7TILZfWmebQ&t=810s) · [13:45](https://www.youtube.com/watch?v=7TILZfWmebQ&t=825s)

The view switches from material settings to branches crossing the edge of the frame. The presenter describes a visibility problem with wind displacement. Compare a representative birch and pine using their actual materials and bounds. Strafe past the trunks and pan slowly at canopy height in a squall. Check for disappearing branches, changes in silhouette and wind stopping abruptly. Choose the geometry path per species using measured cost and visible results.

**Optimizing UE5, Advanced Rendering, Graphics Performance, and Memory Management · Unreal Fest 2024** · [19:14](https://www.youtube.com/watch?v=dj4kNnj4FAQ&t=1154s)

The Render Resource Viewer shows allocations across the rendered scene. The surrounding discussion covers virtual texture pool pressure, dropped detail, Nanite streaming and temporal history. Compare allocations with and without the optional local art at identical output resolution. Check the road and cliff faces after a fast turn at the quay. Record texture stalls or persistent blur before changing texture budgets.

## Evidence for approval

Record the revision, machine, engine build, quality settings, internal and output resolution, active art packs, number of clients and host location. Capture startup separately. Repeat the same warmed route at least three times and report median, 95th and 99th percentile frame times per location alongside the duration of the largest hitch. Keep moving-camera evidence and log any visible regression. For a 30 FPS target the frame budget is 33.3 ms. For 60 FPS it is 16.7 ms. Specify the chosen target before comparing results.
