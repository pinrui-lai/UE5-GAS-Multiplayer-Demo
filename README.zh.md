[日本語](README.ja.md) | [English](README.md) | [中文](README.zh.md)

---
# 【UE5 / C++】多人動作遊戲技術展示（GAS / MVVM / StateTree / FastArraySerializer）

這是一個以 C++ 原生實作 Unreal Engine 5 核心框架（GAS、MVVM、StateTree）的技術展示專案。除了基本功能實作之外，本專案也著重於以商業遊戲常見的非功能性需求。

本專案實作了多項效能與網路最佳化，包括透過 Fast Array Serializer 降低網路頻寬消耗、運用 `FGameplayAbilityTargetData` 實現由 Client 端主導的低延遲攻擊判定，以及透過物件池（Object Pooling）與事件驅動設計。

本專案將核心邏輯集中於 C++ 中，以降低 Blueprint VM 的執行開銷，同時兼顧低耦合架構與有利於策劃人員的資料驅動設計。

<table width="100%">
  <tr>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ParryCharge_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>彈反 → 反擊 → 蓄力攻擊</b>
    </td>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ChangeWeaponCombo_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>武器Combo Table動態切換 ＆ Motion Warping</b>
    </td>
  </tr>
</table>

* [Fast Array Serializer 物品庫＆裝備系統的時序圖 ↓](#-物品庫裝備系統)
* [Data-driven 連段系統的時序圖 ↓](#-自製連段系統)

---

## 🔑 Tech Stack & Implementation Overview

* **引擎版本**：Unreal Engine 5.7 (C++)

* **低耦合架構設計**
  * `MVVM` | `Interface` | `GAS` | `Delegates` | `SRP` | `Subsystem`
  * **透過 OOP 實現 UI 表現的多型設計**
    * 敵人基底類別：集中管理 `ViewModel`
    * 一般敵人：透過 `Widget Component` 顯示在頭上
    * Boss：透過 Interface 取得 `ViewModel`，並顯示於玩家 HUD

* **易於策劃人員使用的資料驅動設計**
  * 資料驅動的自訂連擊系統：僅需編輯 `UComboDataAsset` 即可設計攻擊連段
  * 以 C++ 實作底層架構，Blueprint（BP）則專注於資料與 Asset 設定

* **事件驅動架構**
  * `StateTree` 事件驅動式狀態轉換：消除 Tick 開銷

* **網路同步最佳化**
  * 透過 `FastArraySerializer` 實現物品庫與裝備系統的 Replication
  * **最佳化傳輸資料量（Network Bandwidth）**：同步 Asset ID，而非 Asset 本身

* **記憶體最佳化**
  * `Soft Pointer` | `Asset ID`：透過非同步載入降低記憶體使用量
  * `Weak Pointer`：避免影響物件的生命週期、避免不同生命週期的物件之間產生循環引用

* **透過模組化 StateTree 實現 AI 決策**
  * `StateTree` | `Linked Asset` | `Native Evaluators (C++)` | `AI Perception`

* **效能優化**
  * `Object Pooling`：避免頻繁建立與銷毀 `Widget Component` 所造成的額外開銷
  * 透過減少 Blueprint 節點數量，降低 VM 開銷

* **操作手感與輸入回應最佳化**
  * `Client 端攻擊命中判定` | `FGameplayAbilityTargetData`：避免因網路延遲導致「明明命中卻被判定為未命中」的問題
  * `預輸入（Input Buffer）時間窗口控制` | `允許連段時間窗口控制`
  * `Hit Stop` | `Motion Warping`

---

## **🛠️ System Implementation Details**

### **1. ⚔️ 戰鬥與連擊系統**
（詳細的**時序圖**請參閱[此處](#-自製連段系統)。）

* **資料驅動連段系統**：
  使用 C++ 實作自訂的 Combo Table 查詢系統。會根據目前裝備的武器類型，從 `UTagToComboTable` 取得對應的 `UComboDataAsset`。

* **方便策劃人員擴充**：
  策劃人員只需在 Data Asset 中編輯 `CurrentStateTag + InputTag` → `NextAbilityTag` 的對應關係，即可輕鬆新增或修改連段路徑。

<table width="100%">
  <tr>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\AddingCombo_1_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>只有兩段連段</b>
    </td>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\AddingCombo_2_hq72_w952.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>編輯Data Asset</b>
    </td>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\AddingCombo_3_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>追加第三段連段</b>
    </td>
  </tr>
</table>

* **預輸入系統 (Input Buffering)**：  
  在預輸入接收窗口（`Window_PreInput`）期間，將偵測到的輸入 Tag 暫存於 `PreInputTagBuffer`。當攻擊動畫撥放至允許連段時間窗口（`Window_Combo`）時，自動執行與 Buffer 中的輸入 Tag 對應的 Ability，提升動作遊戲的操作手感。

* **基於 Socket 的攻擊命中判定**：  
  使用 C++ 實作自訂的 `UAbilityTask_HitTrace`。每幀追蹤配置於武器上的多個 `Socket` 的位置變化，並透過 `Line Trace`（或 `Sphere Trace`）偵測武器從前一幀至當前幀所經過的軌跡，即使武器高速揮動，也能實現穩定且可靠的攻擊判定。

* **低延遲、由 Client 主導的攻擊判定**：  
  前述的 `UAbilityTask_HitTrace` 會在 Client 端執行攻擊判定，降低因網路延遲或與 Server 同步不一致，導致玩家畫面上明明已命中的攻擊卻遭 Server 端判定無效的問題。Client 將偵測到的命中結果存入 `FGameplayAbilityTargetData_SingleTargetHit`，再透過 `ServerSetReplicatedTargetData` 傳送至 Server，由 Server 端執行傷害計算。

* **多階段蓄力攻擊**：  
  實作 `UMyChargeComboAbility` 管理四個階段的蓄力狀態。透過 Timer（`Stage2TimerHandle` ～ `Stage4TimerHandle`）推進蓄力階段，並播放各階段對應的視覺與音效 Cue。將基礎威力值（`MotionValue`）乘上各階段的倍率（`MotionValueMultiplier`），再透過 `SetByCaller` 傳遞至傷害計算邏輯（`ExecCalc`）。

* **彈反、格擋與反擊 (Parry, Block & Counter)**：
  * **從彈反動態切換至格擋**：在自訂的 `UMyParryBlockAbility` 中監控輸入的持續按住狀態。當動畫進入 `Window_Combo` 時，若玩家仍持續按住輸入，便自動切換至格擋 Ability；若玩家已放開按鍵，則結束彈反動畫。
  * **銜接反擊**：彈反成功時，接收 `Event_CounterSucceed` 事件，並觸發反擊 Ability。

<table width="100%">
  <tr>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ParryCharge_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>彈反 → 反擊 → 蓄力攻擊</b>
    </td>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ChangeWeaponCombo_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>武器Combo Table動態切換 ＆ Motion Warping</b>
    </td>
  </tr>
</table>

### **2. 🎒 使用 Fast Array Serializer 實現 Inventory 同步**
（詳細的**時序圖**請參閱[此處](#-物品庫裝備系統)。）

* **網路頻寬優化**：  
  物品庫與裝備系統採用 **Fast Array Serializer**（`FInventoryFastArray` / `FInventoryEntry`）。僅序列化 **Asset ID（`FPrimaryAssetId`）** 與 **GUID（`FGuid`）**，避免同步完整的物品資訊，藉此減少傳輸資料量，提升網路頻寬的使用效率。

* **非同步 Asset 載入與生命週期管理**：  
  運用 `UAssetManager`、`TSoftClassPtr` 與 `FPrimaryAssetId`，以非同步方式載入所需的 Asset，避免載入不必要的資源。

<table width="100%">
  <tr>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\InventoryChange_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>使用道具＆裝備武器</b>
    </td>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ClientWatchClientChangeWeapon_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>Client1的武器變更（Client2視角）</b>
    </td>
  </tr>
</table>

### **3. 🎯 效能最佳化**

* **以 C++ 為主的 Ability 設計**：  
  所有 Gameplay Ability (GA) 均繼承自 C++ 類別 `UMyAbility` 實作。此設計允許直接以 C++ 實作 GA，無須在 Blueprint 中組合節點，藉此**降低 Blueprint Virtual Machine 的開銷**。
  * **方便策劃人員調整**：策劃人員只需在 Details 面板中指定要播放的 Montage、攻擊力等參數，即可進行調整。
  * **儲存 Cast 結果**：為降低 Ability 執行時的處理負擔，在 `UMyAbility::OnAvatarSet` 中預先將 `AbilitySystemComponent` Cast 成目標型別，並儲存至成員變數 `MyAbilitySystemComponent`。如此一來，便不需要在高頻呼叫的 `ActivateAbility` 中反覆執行 `Cast<T>`。

  * **GC 安全性與智慧指標**：  
    在 ViewModel (`UVM_MyViewModelBase`) 及非同步資產載入器的 Lambda Capture 中，使用 `TWeakObjectPtr` 保存對 `Model` 的引用。如此可在不依賴目標物件存活期間的情況下安全地管理引用，並避免因不必要的引用而延長物件的生命週期。

* **Widget Component Pooling Subsystem**：  
  以 C++ 實作的物件池。遊戲開始時，在 `AMyHUD::BeginPlay` 預先建立用於顯示傷害數字的 `Widget Component`，並存入物件池（`UDamageNumberPoolSubsystem::InitializePool`），再於 `AvailablePool` 與 `InUsePool` 之間重複利用。藉此減少頻繁執行 Spawn / Destroy 所造成的動態記憶體配置，**降低 CPU 開銷與記憶體碎片化**。

* **透過事件驅動設計減少 Tick 開銷並降低耦合度**：  
  停用包含 AI Controller (`AMyAIController`) 在內的主要遊戲物件之 `Tick`。當 Ability 結束時，透過 `UMyAbility::EndAbility` 從 C++ 端發送生命週期事件（`Event_Ability_Lifecycle_End`），以實現事件驅動架構。透過將事件發送端（Ability）與接收端（Character）設計為低耦合關係，即可在不影響既有 AI 端實作的情況下，輕鬆擴充其他 Character 功能。
  * **敵方 AI 的決策機制（Gameplay Event → StateTree Event）**：敵方角色身上的被動 GA 會監聽並接收 Gameplay Event，再將其轉換為 **StateTree Event** 並發送。State Tree 以此事件作為觸發條件執行狀態轉換，無須透過 Tick 每幀檢查，即可實現更有效率的決策機制。

### **4. 📐 計算邏輯與類別設計**

* **透過 ExecCalc 實作傷害計算（`UExecCalc_Damage`）**：  
  將傷害計算邏輯從角色與 Ability 中分離，集中於自訂的 `UGameplayEffectExecutionCalculation` 派生類別（`UExecCalc_Damage`）中，實現職責分離與集中管理。
  * **整合多種戰鬥要素**：綜合評估攻擊方的屬性數值、GA 威力（Motion Value）、目標的物理防禦力與屬性防禦力、依據 Physical Material 判定的受擊部位（頭部、軀幹、腿部），以及暴擊、彈反、格擋等戰鬥狀態，計算最終傷害。
  * **易於擴充**：採用易於擴充的設計，可將屬性相剋、異常狀態、暫時性攻擊力 Buff 等要素輕鬆整合至傷害計算邏輯中。

* **自訂 Gameplay Effect Context（`FMyGameplayEffectContext`）**：  
  為了透過網路同步暴擊（`bIsCriticalHit`）、反擊（`bIsCountered`）與格擋（`bIsBlocked`）等狀態，實作繼承自 `FGameplayEffectContext` 的 `FMyGameplayEffectContext`。透過覆寫 `NetSerialize`，實作各狀態的序列化。

* **多型（Polymorphism）敵人角色 UI 與動態 MVVM Binding**：  
  運用 OOP 與多型設計，建構低耦合的戰鬥 UI 系統，可依據敵人的類型與戰鬥情境動態切換 UI 顯示。
  * **統一管理 ViewModel**：由敵人基底類別（`AMyEnemyBase`）初始化並持有 `ViewModel`（`UVM_Enemy`），負責監控 HP 等屬性數值，並在數值變更時發出通知。
  * **一般敵人的頭頂 UI**：附在各敵人上的 `WidgetComponent`（HP Bar）的 `UserWidget` 會與基底類別的 `ViewModel` 建立 Binding，並在屬性數值變更時自動更新 UI。
  * **動態綁定 Boss 專用 HUD**：由 Boss 實作 `IBossInterface`，當玩家接近時，透過 Interface 取得對應的 `ViewModel`，避免 UI 直接依賴特定的 Boss 類別。配置於玩家主 HUD 下方的 Boss 專用大型 HP 條，會動態綁定至取得的 `ViewModel`，在重用共用資料來源的同時，依據敵人類型呈現相應的 UI。

<table width="100%">
  <tr>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\BossHealthBar_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>Boss&一般的人的HP條</b>
    </td>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\UpgradeAttribute_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>分配屬性點提升攻擊力</b>
    </td>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\WeaponAbility_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>武器技能：火球</b>
    </td>
  
  </tr>
</table>

### **5. ⚙️ 其他核心系統**

* **角色成長系統**
  * **升級與屬性點數分配**：實作基於經驗值（XP）的角色升級系統。玩家升級時會獲得「Attribute Points」。
  * **主要屬性與次要屬性的連動**：使用 GAS 的 `AttributeSet` 管理角色屬性。當玩家將點數分配至**主要屬性**（`Strength`、`Vitality`、`Dexterity` 等）時，系統會根據其數值自動更新對應的**次要屬性**（最大 HP、基礎攻擊力等）。藉此實現具備高度擴充性的角色成長系統。

* **動態武器技能系統**
  * **技能的動態授予與移除**：在武器 Asset 中設定 Ability，並於裝備武器時將 Ability 授予 Ability System Component，卸除武器時則移除對應 Ability。
  * **事件驅動的技能觸發**：在攻擊動畫（例如揮劍）播放期間，透過 `AnimNotify` 發送 `Weapon Ability Event`，以觸發武器專屬 Ability。例如：在揮劍動作進行到一半時，從劍尖發射火球。

* **存檔／讀檔系統**
  * **使用 `USaveGame` 實作存檔／讀檔**：實作繼承自 `USaveGame` 的類別，建構完整的存檔與讀檔功能。
  * **儲存角色進度與物品庫資料**：儲存角色等級、經驗值、未使用的屬性點數、主要屬性，以及物品庫中的所有物品，包括 `PrimaryAssetId`、堆疊數量、裝備狀態等。

* **Motion Warping**
  * 為提升操作手感，使用 C++ 實作 `UAbilityTask_StartWarp`，根據玩家的輸入方向，在攻擊動畫中修正角色朝向，使其對準目標方向。

* **Hit Stop（命中停頓/卡肉）**
  * 攻擊命中時，由 Ability 觸發 `HitStopCue`（GameplayCue）。透過控制各個動作的 `CustomTimeDilation`，營造具有打擊感的戰鬥體驗。

---

## **🏗️ Architecture Overview**

### **⚔️ 自製連段系統**
* #### **⏳ 時序圖**
[⬆ 回段落](#1--戰鬥與連擊系統) ・ [⬆ Top](#ue5--c多人動作遊戲技術展示gas--mvvm--statetree--fastarrayserializer)
```mermaid
sequenceDiagram
    autonumber
    actor Player as Player
    participant PC as MyPlayerController
    participant MyASC as MyAbilitySystemComponent
    participant ComboDA as UComboDataAsset
    participant NextAbility as UMyAbility <br/>(Next Ability Instance)

    Player->>PC: Press a key (triggers IA)
    PC->>MyASC: AbilityInputPressed(InputTag)
    
    alt Has Window_Combo tag (in Montage's combo window)
        MyASC->>MyASC: ProcessComboInput(InputTag)
        MyASC->>ComboDA: FindAbilityTag(InputTag, CurrentStateTag)
        ComboDA-->>MyASC: Return Tag of next Ability (NextAbilityTag)
        MyASC->>MyASC: FindAbilitySpecPtrByAssetTag(NextAbilityTag)
        MyASC->>MyASC: TryActivateAbility(Handle)
    end

    Note over MyASC, NextAbility: Ability successfully activated
    MyASC->>NextAbility: ActivateAbility(...)
    NextAbility->>MyASC: SetCurrentStateTag(StateTag)
```

### **🎒 物品庫＆裝備系統**
* #### **⏳ 時序圖（Client Side）**
[⬆ 回段落](#2--使用-fast-array-serializer-實現-inventory-同步) ・ [⬆ Top](#ue5--c多人動作遊戲技術展示gas--mvvm--statetree--fastarrayserializer)

```mermaid
%%{init: {
  'theme': 'dark',
  'themeVariables': {
    'darkMode': true,
    'background': '#0d1117',
    'primaryColor': '#1f2937',
    'primaryTextColor': '#f0f6fc',
    'primaryBorderColor': '#30363d',
    'actorLineColor': '#8b949e',
    'actorTextColor': '#f0f6fc',
    'signalColor': '#58a6ff',
    'signalTextColor': '#f0f6fc',
    'labelBoxBkgColor': '#161b22',
    'labelBoxBorderColor': '#30363d',
    'labelTextColor': '#f0f6fc',
    'loopTextColor': '#f0f6fc',
    'noteBkgColor': '#262c36',
    'noteBorderColor': '#388bfd',
    'noteTextColor': '#f0f6fc',
    'boxBkgColor': '#161b22',
    'boxTextColor': '#7d8590'
  }
} }%%
sequenceDiagram
    autonumber

    box rgb(18, 38, 58) Client Side
        participant VM as UVM_InventorySlot
        participant C_Char as AMyCharacter (Client)
        participant C_Inv as UInventoryComponent (Client)
    end

    box rgb(48, 30, 20) Server Side
        participant S_Char as AMyCharacter (Server)
        participant S_Inv as UInventoryComponent (Server)
        
    end

    participant Weapon as AWeaponActor

    %% 1-4. UI Interaction & Cast to PlayerInterface
    Note over VM, C_Char: User Click & Local Call
    VM->>VM: SlotClicked(ItemAsset, ItemGuid)
    VM->>VM: EquipWeapon(ItemGuid)
    VM->>C_Char: EquipWeapon(ItemGuid) [via IPlayerInterface]

    %% 5. Server RPC
    Note over C_Char, S_Char: Network RPC
    C_Char->>S_Char: ServerEquipWeapon(ItemGuid) [Server RPC]

    %% 6-8. Server Side Operations
    Note over S_Char, S_Inv: Server Execution & Processing
    opt 6. If any weapon is already equipped
        S_Char->>S_Char: ServerUnequipWeapon()
    end

    %% 7. Variable Replication
    S_Char-->>C_Char: Replicate EquippedWeaponGuid (Triggers OnRep)

    %% 8.1 - 8.5 Server Flow
    S_Char->>S_Inv: GetAssetIdAndIndexByGuid(Guid, Index, AssetId)
    S_Char->>S_Inv: GetPrimaryAssetAsync(AssetId, OnLoadedDelegate)
    S_Inv-->>S_Char: OnLoaded Callback (LoadedWeaponAsset)
    
    S_Char->>S_Char: AttachWeaponAndSetData(Index, LoadedWeaponAsset)
    S_Char->>S_Char: SpawnAndAttachWeapon(LoadedWeaponAsset)
    S_Char->>Weapon: Async Load Weapon Class & Spawn Server Actor & Attach Actor
    S_Char->>S_Char: UpdateCombatDataFromWeapon(LoadedWeaponAsset)
    
    S_Char->>S_Inv: SetEntryEquipped(Index, true)
    S_Inv-->>C_Inv: Replicate Fast Array (bIsEquipped = true)

    %% 7.1 - 7.5 Client OnRep Flow
    Note over C_Char, C_Inv: Client OnRep Handling
    par Client OnRep Execution
        C_Char->>C_Char: OnRep_EquippedWeaponGuid()
        C_Char->>C_Inv: GetAssetIdAndIndexByGuid(Guid, Index, AssetId)
        C_Char->>C_Inv: GetPrimaryAssetAsync(AssetId, OnLoadedDelegate)
        C_Inv-->>C_Char: OnLoaded Callback (LoadedWeaponAsset)
        
        C_Char->>C_Char: AttachWeaponAndSetData(Index, LoadedWeaponAsset)
        C_Char->>C_Char: SpawnAndAttachWeapon(LoadedWeaponAsset)
        C_Char->>Weapon: Async Load Weapon Class & Spawn Client Actor & Attach Actor
        C_Char->>C_Char: UpdateCombatDataFromWeapon(LoadedWeaponAsset)
    end
```

---

## **📂 Directory Structure**
```
Source/MyProject/
├── Public/
│   ├── AbilitySystem/       # GAS 核心（包含自訂連段系統）、自訂 AttributeSet 與全域設定
│   │   ├── Abilities/       # 具體的 Gameplay Ability，例如連段基底、蓄力攻擊、閃避、格擋／彈反、發射投射物的技能等
│   │   ├── Data/            # 連段表、武器類型與連段對應表、升級所需經驗值等 Data Asset
│   │   ├── ExecCalc/        # 傷害計算邏輯
│   │   └── Tasks/           # 自訂 Ability Task，例如由 Client 主導的攻擊判定、動態朝向修正等
│   ├── Actor/               # 遊戲世界中的基礎 Actor，例如可撿拾道具和投射物等
│   ├── AI/                  # AI Controller、StateTree 元件（Evaluators）
│   ├── Character/           # 角色邏輯的基底類別與實作（玩家／敵人），包含基本狀態管理與介面實作
│   ├── Cue/                 # 控制戰鬥視覺與聽覺回饋的 Gameplay Cue 邏輯，例如卡肉（Hit Stop）、蓄力特效等
│   ├── DamageNumber/        # 受擊時顯示傷害數字的 Component 與相關邏輯
│   ├── Game/                # GameMode、全域定義（例如 Gameplay Tag 定義）等
│   ├── Input/               # 自訂 Enhanced Input Component、將 Input Action 對應至 Gameplay Tag 的 Data Asset
│   ├── Interaction/         # Interface
│   ├── Inventory/           # 使用 FastArraySerializer 實作的物品庫系統
│   │   └── Data/            # 物品、裝備等 Data Asset
│   ├── Player/              # PlayerController、PlayerState 等玩家核心邏輯
│   ├── SaveGame/            # 負責遊戲進度存檔／讀檔的類別與 Subsystem
│   ├── UI/                  # HUD、View Model、Widget 等
│   └── MyAbilityTypes.h     # 自訂 Gameplay Effect Context
└── Private/                 # 目錄結構與 Public 相同
```

---

## **🚀 Future Roadmap**
 
* **強化敵人AI**: 複數AI一起團體行動、仇恨值。  
* **目標鎖定功能**: 鎖定攻擊目標使攻擊自動吸附。  
