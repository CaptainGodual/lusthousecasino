# Lust House Casino: The Chemistry Chronicles — Game Design Document (v1.0)

* **Engine:** Unreal Engine 5 (Windows Target)
* **Genre:** Narrative Casino Simulation & Social Mixology RPG
* **Core Pillars:** High-roller Casino Progression, Three-Axis Chemistry Dynamics, Tactile Mini-Games, and Modular Data-Driven Architecture.

---

## Table of Contents
1. [Core Gameplay Loop & Progression](#1-core-gameplay-loop--progression)
2. [The Chemistry System & Velvet Bar Mechanics](#2-the-chemistry-system--velvet-bar-mechanics)
3. [Data Structures & Schemas](#3-data-structures--schemas)
4. [Unreal Engine Project Architecture](#4-unreal-engine-project-architecture)
5. [Persistence & SaveGame Architecture](#5-persistence--savegame-architecture)
6. [Production Roadmap & Packaging Discipline](#6-production-roadmap--packaging-discipline)

---

## 1. Core Gameplay Loop & Progression

The game flows through a tight **Earn → Mix → Unlock** loop, using the casino floor to fuel social momentum and private VIP access.

| Phase | Player Action | Core System | Output / Reward |
| :--- | :--- | :--- | :--- |
| **1. Arrival & Hub** | Check in via the airport shuttle intro; receive the **In-Game Smartphone UI**. | `WBP_SmartphoneHUD` & `GI_LustHouse` | Access to Contacts, Inventory, Quests, and VIP Wallet. |
| **2. Casino Floor** | Play table games and slots; observe NPC routines and preferences. | `BP_CasinoTableBase` & `BPC_Economy` | Standard Cash + **VIP Tokens** + Rumors/Clues. |
| **3. The Velvet Bar** | Craft custom cocktails tailored to target characters' mood and tastes. | `BP_CocktailMiniGame` & `DT_Ingredients` | **Chemistry Shifts** (Sweetness, Potency, Spark) + Cutaways. |
| **4. VIP & Story** | Spend VIP Tokens and meet Chemistry thresholds to enter private suites. | `BPC_Chemistry` & `DT_Dialogue` | Story chapters, romance/rivalry routes, rare items. |

### The In-Game Smartphone (`WBP_SmartphoneHUD`)
Acts as the player's diegetic menu and progression tracker:
* **Contacts & Dossier:** Tracks each character's current Chemistry balance, known drink preferences, and unlocked bio notes.
* **VIP Wallet:** Displays Cash, VIP Tokens, and current Casino Tier (`Guest` → `HighRoller` → `VelvetVIP` → `InnerCircle`).
* **Messages & Quests:** Receives texts from characters inviting the player to the Velvet Bar or private tables when thresholds are met.
* **Inventory:** Stores rare spirits, mixers, keycards, and gifts purchased with VIP Tokens.
* **Gallery:** Replays unlocked signature cutaways stored in `UnlockedCutawayIDs`.

---

## 2. The Chemistry System & Velvet Bar Mechanics

Instead of a linear "like/dislike" meter, every major character tracks a dynamic **Three-Axis Chemistry Profile** (`FChemistryProfile`).

### Three-Axis Chemistry Model
* **Sweetness (0–100):** Measures warmth, trust, and emotional openness. High Sweetness unlocks vulnerable dialogue and protective alliances.
* **Potency (0–100):** Measures boldness, tension, and physical/romantic intensity. High Potency unlocks daring challenges and intimate routes.
* **Spark (0–100):** Measures excitement, unpredictability, and playful chemistry. High Spark triggers spontaneous events and high-stakes bets.

> **Balance Mechanic:** Characters have **Target Zones** (e.g., Mint prefers `Sweetness: 60–90`, `Potency: 30–55`, `Spark: 70–100`). Overshooting an axis—such as maxing Potency too early—triggers a **Burnout** (`Overwhelmed`) state, requiring a palate-cleanser interaction or drink to rebalance.

### Velvet Bar: Chemistry Cocktails (`BP_CocktailStation`)
Inherits from `BP_MiniGameBase` and runs through a four-stage state machine (`E_BarState`):
1. **`State_OrderIntro`:** Camera blends (`SetViewTargetWithBlend`) to `Cam_BarCounter`. Queries seated NPC's `BPC_ChemistryComponent` for a narrative mood hint rather than an explicit recipe name.
2. **`State_BuildDrink`:** Player selects 1 item per category (`BaseSpirit`, `Mixer`, `Modifier`, `Garnish`) from `DT_Ingredients`. The 3D glass material parameter `LiquidColor` lerps dynamically as deltas sum.
3. **`State_PourAndShake`:**
   * **Pour Phase:** Hold-and-release timing inside the sweet spot applies a `1.15x` multiplier (`0.85x` outside).
   * **Shake Phase:** 3-second rhythm window raises `ShakeQualityMultiplier` up to `1.25x` on `Spark`; over-shaking applies a `-10.0` penalty to `Sweetness`.
4. **`State_ServeAndCutaway`:** Applies final chemistry deltas. Hitting a **Signature Match** unlocks and plays a pre-rendered `.mp4` cutaway via `UMediaPlayer` from `Content/Movies/` and grants bonus **VIP Tokens**.

---

## 3. Data Structures & Schemas

### Core Unreal Structs (`Content/_Core/Structs/`)
* **`FChemistryProfile`:** `Sweetness` (Float), `Potency` (Float), `Spark` (Float).
* **`FIngredientData`:** `DisplayName` (Text), `Category` (`E_IngredientCategory`), `Icon` (Texture2D Soft Ref), `GlassLiquidColor` (LinearColor), `ChemistryDelta` (`FChemistryProfile`), `VIPTokenCost` (Int).
* **`FCharacterChemistryTarget`:** `CharacterID` (Name), `IdealMin` (`FChemistryProfile`), `IdealMax` (`FChemistryProfile`), `BurnoutThreshold` (`FChemistryProfile`), `SignatureCutawayVideo` (MediaSource Soft Ref).

### Sample DataTable (`DT_Ingredients`)

| Row Name | DisplayName | Category | Sweetness | Potency | Spark | VIPTokenCost |
| :--- | :--- | :--- | :---: | :---: | :---: | :---: |
| `ING_VelvetGin` | Velvet Gin | `BaseSpirit` | `5.0` | `25.0` | `10.0` | `0` |
| `ING_SpicedRum` | Midnight Rum | `BaseSpirit` | `15.0` | `30.0` | `5.0` | `0` |
| `ING_MintSimple` | Crushed Mint Syrup | `Mixer` | `30.0` | `0.0` | `15.0` | `0` |
| `ING_StarlightTonic` | Starlight Tonic | `Mixer` | `10.0` | `0.0` | `35.0` | `0` |
| `ING_ChiliBitters` | Ember Bitters | `Modifier` | `-5.0` | `20.0` | `25.0` | `5` |
| `ING_GoldFlake` | 24k Gold Garnish | `Garnish` | `15.0` | `10.0` | `20.0` | `10` |

---

## 4. Unreal Engine Project Architecture

### Folder Structure
```text
Content/
├── _Core/                  # GameInstance, GameMode, PlayerController, SaveGame, Structs
├── Architecture/           # Modular casino walls, lighting, Velvet Bar set pieces
├── Characters/
│   ├── Base/               # BP_LustHouseCharacter, BPC_ChemistryComponent
│   └── Mint/               # Meshes, AnimBP, Materials, Character DataAsset
├── Data/
│   ├── Characters/         # DA_Char_Mint, etc.
│   ├── Ingredients/        # DT_Ingredients, DT_CocktailRecipes
│   └── Economy/            # DT_VIPItems, DT_CasinoTables
├── MiniGames/
│   ├── Base/               # BP_MiniGameBase, BPI_Interactable
│   ├── VelvetBar/          # BP_CocktailStation, 3D Martini/Glass assets
│   └── CasinoFloor/        # BP_SlotMachine, BP_BlackjackTable
├── Media/                  # Cutaway .mp4 files (stored in Content/Movies/ for packaging)
└── UI/
    ├── Smartphone/         # WBP_SmartphoneHUD + sub-tabs
    ├── MiniGames/          # WBP_CocktailMeter, WBP_CardHUD
    └── Startup/            # Startup logo reveal sequence
