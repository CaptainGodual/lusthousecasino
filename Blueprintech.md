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

* **Path:** `Content/Characters/Base/BPC_ChemistryComponent
