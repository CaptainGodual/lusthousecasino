# Lust House Casino: The Chemistry Chronicles (Reboot v1.0)

* **Engine:** Unreal Engine 5 (Windows Target)
* **Genre:** Narrative Casino Simulation & Social Mixology RPG
* **Version Control:** Git + Git LFS (`.uasset`, `.umap`, `.fbx`, `.mp4`, textures/audio)

---

## Project Overview

**Lust House Casino: The Chemistry Chronicles** is a data-driven Unreal Engine 5 narrative casino simulation built around a modular **Earn → Mix → Unlock** progression loop:

1. **Casino Floor Economy:** Play floor games to earn standard cash and **VIP Tokens**, advancing through casino tiers (`Guest` → `HighRoller` → `VelvetVIP` → `InnerCircle`).
2. **Three-Axis Chemistry System:** Track dynamic character relationships across **Sweetness**, **Potency**, and **Spark** (`FChemistryProfile`), balancing target zones while avoiding axis burnout.
3. **The Velvet Bar Mini-Game:** Craft tailored cocktails from DataTable ingredients (`DT_Ingredients`), using timed pouring and rhythm shaking to hit **Signature Matches** and unlock pre-rendered video cutaways.
4. **Diegetic Smartphone HUD (`WBP_SmartphoneHUD`):** Event-driven UI managing Contacts/Chemistry dossiers, VIP Wallet, Inventory, and the unlocked Cutaway Gallery.

---

## Documentation Index

| Document | Description |
| :--- | :--- |
| [`GDD.md`](./GAMEDESIGN.MD) | High-level Game Design Document covering core loop, Velvet Bar mechanics, folder structure, and milestone roadmap. |
| [`TECHNICAL_BLUEPRINT.md`](./Blueprintech.md) | Implementation specs for Core Enums, Structs, `BPC_ChemistryComponent`, `BP_CocktailStation` state machine, `GI_LustHouse`, and `USG_LustHouseSave`. |
| [`DATA_SCHEMAS.md`](./datatableandui.md) | DataTable row definitions (`DT_Cutaways`, `DT_VIPTiers`) and event-driven `WBP_SmartphoneHUD` UI bindings. |

---

## Repository & Unreal Engine 5 Setup

### Prerequisites
* **Unreal Engine 5** (5.4+ recommended, Windows Desktop target)
* **Git** with **Git LFS** enabled

### First-Time Clone & Setup
1. Install Git LFS once on your workstation:
   ```bash
   git lfs install
