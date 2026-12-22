# Scenario Framework Respawner & Reset System

A configurable respawner and reset system for Scenario Framework Areas, Layers, Slots, and triggers—supporting both wave-based respawns and fresh, non-persistent group/vehicle replacements.

## Overview

This addon provides configurable Scenario Framework respawn and reset tools for replacing depleted or damaged groups and vehicles with fresh, complete spawns.

## Features

### 1. Wave & Entity Respawner (`DXTR_ScenarioRespawnerComponent`)
Attach this component to an **Area**, **Layer**, or **Slot** and configure parameters for wave-based respawning.
* Supports both AI and non-AI slots.
* Includes options to ignore Task layers.
* Restores destroyed non-AI objects or vehicles.

> *Based on `Nodely_AreaRespawnerComponent` by "-The-Last-Knight-" at [Discord](https://discord.gg/vHHBgyXbFk).*

### 2. Trigger-Driven Fresh Reset (`DXTR_CleanResetComponent` + `DXTR_ActionCleanReset`)
Replace persistent or damaged groups and vehicles with fresh instances when a trigger fires rather than carrying over dead members or damaged equipment.

#### Setup Instructions
1. Add `DXTR_CleanResetComponent` to the target **Slot** or **Layer**.
2. Add `DXTR_ActionCleanReset` to your trigger as an action.
3. Point the action to the exact name of the **Slot** or **Layer** holding `DXTR_CleanResetComponent`.
4. Configure the trigger and component settings as needed for your scenario.

---

## Credits & Disclosure
* **Original Inspiration:** `Nodely_AreaRespawnerComponent` by "-The-Last-Knight-" ([Discord Server](https://discord.gg/vHHBgyXbFk)).
* **AI Disclosure:** This package contains both AI-assisted and non-AI-assisted content.

## License

Copyright (c) 2026 ShutterAce66

This project is licensed under the **Arma Public License Share Alike (APL-SA)**. See the [LICENSE](LICENSE) file or [Bohemia Interactive's License Page](https://www.bohemia.net/community/licenses/arma-public-license-share-alike) for details.