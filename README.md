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
* **Unreal Engine 5.8** (Windows Desktop target)
* **Git** with **Git LFS** enabled

### First-Time Clone & Setup
1. Install Git LFS once on your workstation:
   ```bash
   git lfs install
   ```

### Open the lobby prototype

Open `LustHouseCasino.uproject` in Unreal Engine 5.8. On Windows, use a Visual Studio version supported by your Unreal installation with **Game development with C++** and a Windows SDK. Generate project files and build the **LustHouseCasinoEditor** target in **Development Editor / Win64**, then open the project and select **Play** or **Standalone Game**.

The startup map is Unreal's Entry map. The lobby game mode assembles the casino from instanced geometry at runtime. From the south entrance, the brass-inlaid promenade leads past the chandelier to slots in the west, blackjack in the center and roulette in the east. The Velvet Bar occupies the southwest lounge. The pull-ticket booth, hotel reception and guest-room corridor are on the east side. Select a destination to move the camera. **Check in** records your arrival, and **Show phone** opens the wallet, Mint's chemistry, gallery, inventory and concierge messages. The hotel view shows penthouse eligibility using the wallet's VIP tier. Local progress uses the `LustHouse_Slot_01` save slot.

The three row schemas are Blueprint-accessible C++ structs. Their seed JSON lives under `Content/Data`. The game instance loads it into runtime DataTables, and the same files can be imported into the editor using the corresponding row types. The chemistry component, character profile DataAsset type and cocktail station are Blueprint extension points. The cocktail station accepts pour and shake results from an eventual input HUD. The casino is a camera-based environment. The gaming equipment and hotel rooms are scenery. Authored character assets, the cocktail timing HUD and cutaway playback require further implementation. Place cutaway MP4s under `Content/Movies` when available.
