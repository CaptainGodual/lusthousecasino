# Lust House Casino: The Chemistry Chronicles — Technical Blueprint Specification (v1.0)

* **Target Engine:** Unreal Engine 5 (Blueprints / C++ Hybrid Ready)
* **Architecture Pattern:** Data-Driven, Component-Based, Event-Driven UI
* **Purpose:** Implementation reference for Core Structs, DataTables, `BPC_ChemistryComponent`, `BP_CocktailStation`, `GI_LustHouse`, and `USG_LustHouseSave`.

---

## Table of Contents
1. [Core Enums & Structs](#1-core-enums--structs)
2. [DataTable Schemas](#2-datatable-schemas)
3. [Component Spec: BPC_ChemistryComponent](#3-component-spec-bpc_chemistrycomponent)
4. [Mini-Game Spec: BP_CocktailStation](#4-mini-game-spec-bp_cocktailstation)
5. [Persistence & Runtime Spec: GI_LustHouse & USG_LustHouseSave](#5-persistence--runtime-spec-gi_lusthouse--usg_lusthousesave)
6. [UI & Level Transition Integration](#6-ui--level-transition-integration)

---

## 1. Core Enums & Structs

Create all enums and structs inside `Content/_Core/Structs/` before creating DataTables or Actor Components.

### Enumerations
* **`E_IngredientCategory`**
  * `BaseSpirit`
  * `Mixer`
  * `Modifier`
  * `Garnish`
* **`E_ChemistryReaction`**
  * `Neutral`
  * `Pleased`
  * `SignatureMatch`
  * `Overwhelmed` (Burnout)
* **`E_BarState`**
  * `State_Idle`
  * `State_OrderIntro`
  * `State_BuildDrink`
  * `State_PourAndShake`
  * `State_ServeAndCutaway`
* **`E_VIPTier`**
  * `Guest` (0–24 VIP Tokens)
  * `HighRoller` (25–74 VIP Tokens)
  * `VelvetVIP` (75–149 VIP Tokens)
  * `InnerCircle` (150+ VIP Tokens)

### Structs
* **`FChemistryProfile`** (Tracks current character state and ingredient deltas)
  * `Sweetness` (`Float`, Default: `0.0`)
  * `Potency` (`Float`, Default: `0.0`)
  * `Spark` (`Float`, Default: `0.0`)
* **`FIngredientData`** (Row structure for `DT_Ingredients`)
  * `DisplayName` (`Text`)
  * `Category` (`E_IngredientCategory`)
  * `Icon` (`Texture2D` Soft Object Reference)
  * `GlassLiquidColor` (`LinearColor`)
  * `ChemistryDelta` (`FChemistryProfile`)
  * `VIPTokenCost` (`Integer`, `0` = standard house stock)
* **`FCharacterChemistryTarget`** (Used inside `DA_CharacterProfile`)
  * `CharacterID` (`Name`, e.g., `Char_Mint`)
  * `IdealMin` (`FChemistryProfile` — e.g., `S: 60.0, P: 30.0, Sp: 70.0`)
  * `IdealMax` (`FChemistryProfile` — e.g., `S: 90.0, P: 55.0, Sp: 100.0`)
  * `BurnoutThreshold` (`FChemistryProfile` — e.g., `S: 100.0, P: 75.0, Sp: 100.0`)
  * `SignatureCutawayID` (`Name`, e.g., `Cutaway_Mint_Signature01`)
  * `SignatureCutawayVideo` (`MediaSource` Soft Object Reference)
* **`FCutawayData`** (Row structure for `DT_Cutaways`)
  * `DisplayTitle` (`Text`)
  * `CharacterID` (`Name`)
  * `Thumbnail` (`Texture2D` Soft Object Reference)
  * `VideoSource` (`MediaSource` Soft Object Reference)

---

## 2. DataTable Schemas

### `DT_Ingredients` (`Content/Data/Ingredients/DT_Ingredients`)
Uses struct `FIngredientData`.

| Row Name | DisplayName | Category | Sweetness | Potency | Spark | VIPTokenCost |
| :--- | :--- | :--- | :---: | :---: | :---: | :---: |
| `ING_VelvetGin` | Velvet Gin | `BaseSpirit` | `5.0` | `25.0` | `10.0` | `0` |
| `ING_SpicedRum` | Midnight Rum | `BaseSpirit` | `15.0` | `30.0` | `5.0` | `0` |
| `ING_MintSimple` | Crushed Mint Syrup | `Mixer` | `30.0` | `0.0` | `15.0` | `0` |
| `ING_StarlightTonic` | Starlight Tonic | `Mixer` | `10.0` | `0.0` | `35.0` | `0` |
| `ING_ChiliBitters` | Ember Bitters | `Modifier` | `-5.0` | `20.0` | `25.0` | `5` |
| `ING_GoldFlake` | 24k Gold Garnish | `Garnish` | `15.0` | `10.0` | `20.0` | `10` |

---

## 3. Component Spec: `BPC_ChemistryComponent`

* **Path:** `Content/Characters/Base/BPC_ChemistryComponent`
* **Attached To:** `BP_LustHouseCharacter`

### Variables & Dispatchers
* **Variables:**
  * `CharacterData` (`DA_CharacterProfile` — Instance Editable, Expose on Spawn)
  * `CurrentChemistry` (`FChemistryProfile`)
  * `bIsBurnedOut` (`Boolean`, Default: `false`)
* **Event Dispatchers:**
  * `OnChemistryUpdated(FChemistryProfile NewProfile, E_ChemistryReaction Reaction)`
  * `OnSignatureMatchTriggered(Name CutawayID, MediaSource CutawayMedia)`
  * `OnBurnoutTriggered(Name ExceededAxisName)`

### Execution Logic: `ApplyDrinkChemistry(InDelta, ShakeQualityMultiplier)`
1. **Scale & Clamp:**
   * Multiply `InDelta.Spark` by `ShakeQualityMultiplier` (`0.80`–`1.25`).
   * Add scaled `InDelta` to `CurrentChemistry` and clamp all three floats to `[0.0, 100.0]`.
2. **Burnout Evaluation (Priority Check):**
   * Compare `CurrentChemistry` against `CharacterData->BurnoutThreshold`.
   * If any axis exceeds its threshold:
     * Set `bIsBurnedOut = true`.
     * Broadcast `OnBurnoutTriggered(AxisName)` and `OnChemistryUpdated(CurrentChemistry, Overwhelmed)`.
     * Sync state to `GI_LustHouse` and exit function.
3. **Target Zone Evaluation:**
   * Check if `Sweetness`, `Potency`, and `Spark` all fall inclusively between `CharacterData->IdealMin` and `CharacterData->IdealMax`.
   * **If True (`SignatureMatch`):**
     * Broadcast `OnSignatureMatchTriggered(SignatureCutawayID, SignatureCutawayVideo)`.
     * Broadcast `OnChemistryUpdated(CurrentChemistry, SignatureMatch)`.
   * **If False:**
     * Compare Euclidean distance to `IdealMin/Max` midpoint before vs. after drink.
     * Broadcast `OnChemistryUpdated` with `Pleased` (distance decreased) or `Neutral` (distance increased/unchanged).
4. **Persistence Sync:**
   * Call `GI_LustHouse->SyncCharacterChemistry(CharacterID, CurrentChemistry, bIsBurnedOut)`.

---

## 4. Mini-Game Spec: `BP_CocktailStation`

* **Path:** `Content/MiniGames/VelvetBar/BP_CocktailStation`
* **Parent Class:** `BP_MiniGameBase` (Implements `BPI_Interactable`)

### State Machine (`E_BarState`)

```text
[State_Idle] 
   │  (Player triggers BPI_Interactable::Interact)
   ▼
[State_OrderIntro] ──► Blend camera to Cam_BarCounter; swap IMC_Gameplay -> IMC_MiniGame; show NPC hint
   │
   ▼
[State_BuildDrink] ──► Pick 1 BaseSpirit, 1 Mixer, 1 Modifier, 1 Garnish; lerp Glass Dynamic Material
   │
   ▼
[State_PourAndShake] ──► Pour hold-release (1.15x / 0.85x) + 3s Shake rhythm (up to 1.25x Spark; -10 Sweet penalty if over-shaken)
   │
   ▼
[State_ServeAndCutaway] ──► Call TargetNPC->BPC_ChemistryComponent->ApplyDrinkChemistry()
   │
   ├──► (If SignatureMatch) ──► Open WBP_CutawayPlayer -> Play UMediaPlayer (.mp4) -> Grant VIP Tokens
   │
   └──► Restore IMC_Gameplay; blend camera back to Player; return to [State_Idle]
