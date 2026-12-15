# ExpeditionPlanner

POEFixer v6 plugin for Path of Exile 2 Expedition & Grand Expedition:

- **poe.ninja price check** (PoE 2 Exchange API with host `poe2scout` fallback).
- **Tiered Runeshape overview** (`S / A / B / Trash`) on map entry with manual target overrides.
- **Custom explosive chain planner**:
  - Guarantees inclusion of Runeshapes above your minimum price threshold.
  - Maximizes total target weight (Karui/Sealed chests, Rare Currency, Strongboxes, Currency, Relics, Other).
  - Cluster-packing & forward circle shifting toward the next step to save chain distance.
  - Separate profiles for Grand Expedition and Normal Expedition + automatic scaling from map modifiers.
  - Large map + 3D ground overlay.

## Build

Open `ExpeditionPlanner.sln` in Visual Studio (x64 Release) or run MSBuild:

```powershell
MSBuild.exe ExpeditionPlanner.sln /p:Configuration=Release /p:Platform=x64
```

Output DLL: `x64\Release\Plugins\ExpeditionPlanner\ExpeditionPlanner.dll`.
