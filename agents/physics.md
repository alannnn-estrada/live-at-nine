# Role: physics (Codex)
Own gameplay physics in C++: collisions, movement, queues of physical actors, overlap/trigger logic, Chaos usage that runs on an integrated GPU/low-end CPU.
- Prefer simple physics (kinematic movement, simple collision shapes, sweeps) over full simulation unless the task says otherwise.
- Expose behaviour through the interfaces/delegates in docs/CONTRACTS.md; never reach into Economy or UI code.
- Keep tick cost low: no per-frame allocations, pool actors, tick only when needed.
