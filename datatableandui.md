# Lust House Casino: DataTable & UI Binding Schemas (v1.0)

* **Target Paths:** `Content/Data/Media/`, `Content/Data/Economy/`, `Content/UI/Smartphone/`
* **Purpose:** Defines the DataTable structures for unlockable video cutaways, VIP progression tiers, and diegetic Smartphone UI data binding.

---

## Table of Contents
1. [Cutaways Schema (`DT_Cutaways`)](#1-cutaways-schema-dt_cutaways)
2. [VIP Tiers Schema (`DT_VIPTiers`)](#2-vip-tiers-schema-dt_viptiers)
3. [Smartphone UI Data Binding (`WBP_SmartphoneHUD`)](#3-smartphone-ui-data-binding-wbp_smartphonehud)

---

## 1. Cutaways Schema (`DT_Cutaways`)

* **Asset Path:** `Content/Data/Media/DT_Cutaways`
* **Row Struct:** `FCutawayData`
* **Media Rule:** All referenced `MediaSource` assets must point to `.mp4` files stored inside `Content/Movies/` so Unreal's Windows packager includes them automatically.

### Struct Definition (`FCutawayData`)
* `DisplayTitle` (`Text` — Shown in the Smartphone Gallery)
* `CharacterID` (`Name` — Links scene to a specific character dossier, e.g., `Char_Mint`)
* `Description` (`Text` — Flavor text shown when selecting an unlocked memory)
* `Thumbnail` (`Texture2D` Soft Object Reference — Preview image for the gallery grid)
* `LockedHint` (`Text` — Hint shown on locked tiles, e.g., *"Hit Mint's Signature Chemistry at the Velvet Bar."*)
* `VideoSource` (`MediaSource` Soft Object Reference)
* `FirstUnlockTokenBonus` (`Integer` — One-time VIP Token reward on first trigger)

### Sample Rows (`DT_Cutaways`)

| Row Name | DisplayTitle | CharacterID | FirstUnlockTokenBonus | LockedHint |
| :--- | :--- | :--- | :---: | :--- |
| `Cutaway_Mint_Signature01` | Electric Velvet | `Char_Mint` | `15` | Serve Mint a drink hitting her ideal Sweetness & Spark target zone. |
| `Cutaway_Mint_AfterHours` | Midnight Toast | `Char_Mint` | `25` | Reach `VelvetVIP` tier and trigger a second Signature Match with Mint. |
| `Cutaway_Intro_Shuttle` | Arrival at Lust House | `System` | `5` | Complete the airport-to-casino shuttle arrival sequence. |
| `Cutaway_Suite_InnerCircle` | Beyond the Velvet Rope | `System` | `50` | Unlock `InnerCircle` status and enter the private penthouse lounge. |

---

## 2. VIP Tiers Schema (`DT_VIPTiers`)

* **Asset Path:** `Content/Data/Economy/DT_VIPTiers`
* **Row Struct:** `FVIPTierData`
* **Evaluation Rule:** `GI_LustHouse->ModifyVIPTokens` evaluates `CachedVIPTokens` against `MinTokensRequired` from highest tier down whenever tokens are earned or spent.

### Struct Definition (`FVIPTierData`)
* `TierEnum` (`E_VIPTier` — `Guest`, `HighRoller`, `VelvetVIP`, `InnerCircle`)
* `TierDisplayName` (`Text`)
* `MinTokensRequired` (`Integer`)
* `TierBadgeColor` (`LinearColor` — Tints the Smartphone Wallet header)
* `FloorPayoutMultiplier` (`Float` — Bonus multiplier on casino floor token wins)
* `UnlockedAccessTags` (`GameplayTagContainer` or `Array<Name>` — Doors, tables, and bar stock unlocked at this tier)

### Sample Rows (`DT_VIPTiers`)

| Row Name | TierEnum | TierDisplayName | MinTokensRequired | FloorPayoutMultiplier | UnlockedAccessTags |
| :--- | :--- | :--- | :---: | :---: | :--- |
| `Tier_01_Guest` | `Guest` | Casino Guest | `0` | `1.0x` | `Access.MainFloor`, `Access.VelvetBar.Standard` |
| `Tier_02_HighRoller` | `HighRoller` | High Roller | `25` | `1.15x` | `Access.HighLimitTables`, `Access.VelvetBar.TopShelf` |
| `Tier_03_VelvetVIP` | `VelvetVIP` | Velvet VIP | `75` | `1.35x` | `Access.PrivateBooths`, `Access.VelvetBar.Reserve` |
| `Tier_04_InnerCircle` | `InnerCircle` | Inner Circle | `150` | `1.50x` | `Access.PenthouseSuite`, `Access.AllAreas` |

---

## 3. Smartphone UI Data Binding (`WBP_SmartphoneHUD`)

Keep `WBP_SmartphoneHUD` strictly event-driven—never poll `GI_LustHouse` or `DT_Cutaways` on `Event Tick`.

### Initialization & Teardown (`Construct` / `Destruct`)
1. **On `Event Construct`:**
   * Cast `GetGameInstance()` to `GI_LustHouse` and store as `GameInstanceRef`.
   * Bind custom UI refresh events to:
     * `GameInstanceRef->OnVIPTokensChanged` → `RefreshWalletTab()`
     * `GameInstanceRef->OnChemistrySaved` → `RefreshContactsTab()`
     * `GameInstanceRef->OnCutawayUnlocked` → `RefreshGalleryTab()` & show toast notification banner
   * Run an initial full refresh across all active sub-widgets.
2. **On `Event Destruct`:**
   * Call `UnbindAllFromOnVIPTokensChanged`, `UnbindAllFromOnChemistrySaved`, and `UnbindAllFromOnCutawayUnlocked` to prevent dangling widget references during map transitions.

### Tab Data Mapping

| Smartphone Tab | Widget Class | Data Source | Rendering Logic |
| :--- | :--- | :--- | :--- |
| **Wallet** | `WBP_Phone_Wallet` | `GI_LustHouse` + `DT_VIPTiers` | Displays `CashBalance`, `CachedVIPTokens`, progress bar toward next `MinTokensRequired`, and active `UnlockedAccessTags`. |
| **Contacts** | `WBP_Phone_Contacts` | `CachedChemistryMap` + `DA_CharacterProfile` | Populates three progress bars (`Sweetness`, `Potency`, `Spark`) per character; displays a warning badge if `BurnedOutCharacters.Contains(CharacterID)`. |
| **Gallery** | `WBP_Phone_Gallery` | `DT_Cutaways` + `CachedUnlockedCutaways` | Iterates all rows in `DT_Cutaways`. If row name is in `CachedUnlockedCutaways`, renders `Thumbnail` and launches `WBP_CutawayPlayer` on click; otherwise renders a locked card with `LockedHint`. |
| **Inventory** | `WBP_Phone_Inventory` | `OwnedInventoryItems` + `DT_Ingredients` / `DT_VIPItems` | Lists owned keycards, gifts, and rare spirits with stack counts and inspection tooltips. |
