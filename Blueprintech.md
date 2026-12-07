# Lust House Casino: The Chemistry Chronicles — Technical Blueprint Specification (v1.0)

* **Target Engine:** Unreal Engine 5 (Windows Target)
* **Architecture Pattern:** Data-Driven, Component-Based, Event-Driven UI
* **Purpose:** Complete implementation reference for Core Enums, Structs, DataTables, `BPC_ChemistryComponent`, `BP_CocktailStation`, `GI_LustHouse`, `USG_LustHouseSave`, and `WBP_SmartphoneHUD`.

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
  * `Description` (`Text`)
  * `Thumbnail` (`Texture2D` Soft Object Reference)
  * `LockedHint` (`Text`)
  * `VideoSource` (`MediaSource` Soft Object Reference)
  * `FirstUnlockTokenBonus` (`Integer`)
* **`FVIPTierData`** (Row structure for `DT_VIPTiers`)
  * `TierEnum` (`E_VIPTier`)
  * `TierDisplayName` (`Text`)
  * `MinTokensRequired` (`Integer`)
  * `TierBadgeColor` (`LinearColor`)
  * `FloorPayoutMultiplier` (`Float`)
  * `UnlockedAccessTags` (`Array<Name>`)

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

### `DT_Cutaways` (`Content/Data/Media/DT_Cutaways`)
Uses struct `FCutawayData`. All `VideoSource` assets must reference `.mp4` files inside `Content/Movies/`.

| Row Name | DisplayTitle | CharacterID | FirstUnlockTokenBonus | LockedHint |
| :--- | :--- | :--- | :---: | :--- |
| `Cutaway_Mint_Signature01` | Electric Velvet | `Char_Mint` | `15` | Serve Mint a drink hitting her ideal Sweetness & Spark target zone. |
| `Cutaway_Mint_AfterHours` | Midnight Toast | `Char_Mint` | `25` | Reach `VelvetVIP` tier and trigger a second Signature Match with Mint. |
| `Cutaway_Intro_Shuttle` | Arrival at Lust House | `System` | `5` | Complete the airport-to-casino shuttle arrival sequence. |
| `Cutaway_Suite_InnerCircle` | Beyond the Velvet Rope | `System` | `50` | Unlock `InnerCircle` status and enter the private penthouse lounge. |

### `DT_VIPTiers` (`Content/Data/Economy/DT_VIPTiers`)
Uses struct `FVIPTierData`.

| Row Name | TierEnum | TierDisplayName | MinTokensRequired | FloorPayoutMultiplier | UnlockedAccessTags |
| :--- | :--- | :--- | :---: | :---: | :--- |
| `Tier_01_Guest` | `Guest` | Casino Guest | `0` | `1.0x` | `Access.MainFloor`, `Access.VelvetBar.Standard` |
| `Tier_02_HighRoller` | `HighRoller` | High Roller | `25` | `1.15x` | `Access.HighLimitTables`, `Access.VelvetBar.TopShelf` |
| `Tier_03_VelvetVIP` | `VelvetVIP` | Velvet VIP | `75` | `1.35x` | `Access.PrivateBooths`, `Access.VelvetBar.Reserve` |
| `Tier_04_InnerCircle` | `InnerCircle` | Inner Circle | `150` | `1.50x` | `Access.PenthouseSuite`, `Access.AllAreas` |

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
     * Compare distance to `IdealMin/Max` midpoint before vs. after drink.
     * Broadcast `OnChemistryUpdated` with `Pleased` (distance decreased) or `Neutral` (distance increased/unchanged).
4. **Persistence Sync:**
   * Call `GI_LustHouse->SyncCharacterChemistry(CharacterID, CurrentChemistry, bIsBurnedOut)`.

---

## 4. Mini-Game Spec: `BP_CocktailStation`

* **Path:** `Content/MiniGames/VelvetBar/BP_CocktailStation`
* **Parent Class:** `BP_MiniGameBase` (Implements `BPI_Interactable`)

### State Machine (`E_BarState`)
1. **`State_Idle`:** Station awaits player interaction via `BPI_Interactable::Interact(Instigator)`.
2. **`State_OrderIntro`:** Blends camera (`SetViewTargetWithBlend`, `0.6s`, Cubic) to `Cam_BarCounter`; swaps `IMC_Gameplay` to `IMC_MiniGame`; displays seated NPC mood hint on `WBP_CocktailHUD`.
3. **`State_BuildDrink`:** Player selects 1 item per category (`BaseSpirit`, `Mixer`, `Modifier`, `Garnish`) from `DT_Ingredients`; dynamic material parameter `LiquidColor` lerps on the 3D Martini glass mesh as deltas sum.
4. **`State_PourAndShake`:**
   * **Pour Phase:** Hold-and-release input inside sweet spot applies `1.15x` multiplier (`0.85x` outside).
   * **Shake Phase:** 3-second rhythm window raises `ShakeQualityMultiplier` up to `1.25x` on `Spark`; over-tapping applies a `-10.0` penalty to `Sweetness`.
5. **`State_ServeAndCutaway`:**
   * Calls `TargetNPC->BPC_ChemistryComponent->ApplyDrinkChemistry(FinalDelta, ShakeQualityMultiplier)`.
   * If `SignatureMatch` returns `True`, opens `WBP_CutawayPlayer`, plays `UMediaPlayer` video from `Content/Movies/`, grants bonus VIP Tokens, restores `IMC_Gameplay`, blends camera back to player, and returns to `State_Idle`.

---

## 5. Persistence & Runtime Spec: `GI_LustHouse` & `USG_LustHouseSave`

### SaveGame Object: `USG_LustHouseSave` (`Content/_Core/Save/USG_LustHouseSave`)
* `SaveSlotName` (`String`, Default: `"LustHouse_Slot_01"`)
* `SaveTimestamp` (`DateTime`)
* `CurrentVIPTier` (`E_VIPTier`)
* `CashBalance` (`Integer`)
* `VIPTokens` (`Integer`)
* `CharacterChemistryMap` (`Map<Name, FChemistryProfile>`)
* `BurnedOutCharacters` (`Set<Name>`)
* `UnlockedCutawayIDs` (`Set<Name>`)
* `OwnedInventoryItems` (`Map<Name, Integer>`)
* `CompletedStoryFlags` (`Set<Name>`)

### GameInstance Hub: `GI_LustHouse` (`Content/_Core/GI_LustHouse`)
* **Cached Runtime Variables:**
  * `ActiveSaveGame` (`USG_LustHouseSave`)
  * `CachedVIPTokens` (`Integer`)
  * `CachedChemistryMap` (`Map<Name, FChemistryProfile>`)
  * `CachedUnlockedCutaways` (`Set<Name>`)
  * `bSavePending` (`Boolean`)
* **Global Dispatchers:**
  * `OnVIPTokensChanged(Integer NewTotal, Integer Delta)`
  * `OnChemistrySaved(Name CharacterID, FChemistryProfile UpdatedProfile)`
  * `OnCutawayUnlocked(Name CutawayID, MediaSource MediaSourceRef)`
  * `OnSaveCompleted(Boolean bSuccess)`

### Key Functions on `GI_LustHouse`
1. **`Init` / `LoadOrCreateSave`:**
   * Checks `DoesSaveGameExist("LustHouse_Slot_01", 0)`.
   * Loads existing save via `AsyncLoadGameFromSlot` or instantiates defaults (`VIPTokens = 10`, `CurrentVIPTier = Guest`) and writes initial save.
2. **`ModifyVIPTokens(Integer Delta) -> Boolean`:**
   * Rejects transaction if `Delta < 0` and `(CachedVIPTokens + Delta) < 0`.
   * Updates `CachedVIPTokens`, recalculates `CurrentVIPTier` against `DT_VIPTiers`, broadcasts `OnVIPTokensChanged`, and calls `RequestAsyncSave()`.
3. **`UnlockCutaway(Name CutawayID, MediaSource MediaRef)`:**
   * If `!CachedUnlockedCutaways.Contains(CutawayID)`, adds to both runtime set and `ActiveSaveGame->UnlockedCutawayIDs`, awards `FirstUnlockTokenBonus` from `DT_Cutaways`, broadcasts `OnCutawayUnlocked`, and calls `RequestAsyncSave()`.
4. **`RequestAsyncSave()` (Debounced Persistence):**
   * Sets `bSavePending = true` and starts/resets a `0.5s` `SetTimerByEvent` handle.
   * On timer fire, copies cached maps/sets to `ActiveSaveGame`, sets `SaveTimestamp = Now()`, executes `AsyncSaveGameToSlot`, and resets `bSavePending = false`.

---

## 6. UI & Level Transition Integration

* **NPC Hydration on Spawn (`BeginPlay`):**
  * `BP_LustHouseCharacter` queries `GI_LustHouse->GetSavedChemistry(CharacterID)`.
  * Always use a safe `Find` fallback returning `(0.0, 0.0, 0.0)` if `CharacterID` is not yet present in `CachedChemistryMap`.
* **Smartphone HUD (`WBP_SmartphoneHUD`):**
  * Binds directly to `GI_LustHouse` dispatchers (`OnVIPTokensChanged`, `OnChemistrySaved`, `OnCutawayUnlocked`) on `Construct` and unbinds on `Destruct` to prevent stale references across map loads.
  * **Wallet Tab (`WBP_Phone_Wallet`):** Reads `CashBalance`, `CachedVIPTokens`, and `DT_VIPTiers` progress.
  * **Contacts Tab (`WBP_Phone_Contacts`):** Displays `Sweetness`, `Potency`, and `Spark` progress bars from `CachedChemistryMap` plus burnout status.
  * **Gallery Tab (`WBP_Phone_Gallery`):** Iterates `DT_Cutaways`; unlocked IDs launch `WBP_CutawayPlayer`, locked IDs show `LockedHint`.
  * **Inventory Tab (`WBP_Phone_Inventory`):** Displays owned items from `OwnedInventoryItems`.
* **Packaged Media Path Rule:**
  * Place all `.mp4` cutaway files inside `Content/Movies/` so Unreal's packaging pipeline automatically bundles them into Windows builds without broken file paths.
