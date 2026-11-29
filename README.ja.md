[日本語](README.ja.md) | [English](README.md)

---
# 【UE5 / C++】マルチプレイアクションゲーム 技術デモ (GAS / MVVM / StateTree / FastArraySerializer)

Unreal Engine 5の主要フレームワーク（GAS、MVVM、StateTree）をC++でネイティブ実装した技術デモです。機能面だけでなく、商用タイトルを想定した非機能要件にも重点を置いています。Fast Array Serializerによるネットワーク帯域の削減、`FGameplayAbilityTargetData`を活用したクライアント主導の低レイテンシな攻撃判定、オブジェクトプーリングとイベント駆動設計によるランタイム負荷の軽減を検証しています。コアロジックをC++に集約してBlueprint VMの実行オーバーヘッドを抑えながら、疎結合なアーキテクチャと、プランナーフレンドリーなデータ駆動設計の両立を目指しています。

<table width="100%">
  <tr>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ParryCharge_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>ジャストガード → カウンター攻撃 → タメ攻撃</b>
    </td>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ChangeWeaponCombo_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>武器Combo Table動的切り替え ＆ Motion Warping</b>
    </td>
  </tr>
</table>

* [Fast Array Serializerインベントリ＆装備システムのシーケンス図へ ↓](#-インベントリ装備システム)
* [データ駆動コンボシステムのシーケンス図へ ↓](#️-カスタムコンボシステム)

---

## 🔑 Tech Stack & Implementation Overview

* **Engine Version**: Unreal Engine 5.7 (C++)  

* **疎結合アーキテクチャ設計**
  * `MVVM` | `Interface` | `GAS` | `Delegates` | `SRP` | `Subsystem`
  * **OOPによるUI表現のポリモーフィズム**
    * 敵基底クラス: `ViewModel` の一元管理
    * 一般エネミー: `Widget Component` による頭上表示
    * ボス: インターフェース経由で `ViewModel` を取得し、プレイヤー HUD に表示

* **プランナーフレンドリー**・**データ駆動設計**
  * データ駆動型カスタムコンボシステム: `UComboDataAsset`の編集のみでコンボルート構築可能
  * C++による基盤実装、BPはデータ・アセット設定に特化

* **イベント駆動**
  * `StateTreeのイベント駆動型状態遷移`: 高負荷なTickの排除

* **ネットワーク同期の最適化**
  * `FastArraySerializer` によるインベントリ・装備レプリケーション
  * `送信データ量（ネットワーク帯域）の最適化`: アセットそのものではなく、アセットIDを同期

* **メモリ最適化**
  * `Flyweight パターン`: `UItemDataAsset` 等による不変データの共有
  * `ソフト参照（Soft Pointer）` | `アセットID`: 非同期ロードによるメモリ使用量削減
  * `弱参照（Weak Pointer）`: 生存期間の異なるオブジェクト間の循環参照防止

* **StateTreeによるAI意思決定**
  * `StateTree` | `Native Evaluators (C++)` | `AI Perception`

* **パフォーマンス・チューニング**
  * `オブジェクトプーリング`: `Widget Component` の頻繁な生成・破棄によるオーバーヘッド排除
  * BPノードの最小化による、VMオーバーヘッドの最適化

* **手触り・操作レスポンスの最適化**
  * `クライアント主導の攻撃判定` | `FGameplayAbilityTargetData`: 通信ラグによる「命中したのに不発扱いになる」現象を防止
  * `先行入力（インプットバッファ）のウィンドウ制御` | `コンボ受付ウィンドウ制御`
  * `ヒットストップ` | `Motion Warping`

---

## **🛠️ System Implementation Details**

### **1. ⚔️ 戦闘 ・ コンボシステム**
（詳細な**シーケンス図**は [こちら](#️-カスタムコンボシステム) をご確認ください。）
* **データ駆動型コンボシステム**: 
  C++ でカスタムコンボテーブル検索システムを実装。装備中の武器種に応じて、`UTagToComboTable` から対応する `UComboDataAsset` を取得し、動的に切り替えます。
* **プランナーフレンドリー**:
  プランナーはデータアセット上で `CurrentStateTag + InputTag` → `NextAbilityTag` の対応関係を編集するだけで、コンボルートを容易に追加・変更できます。  

<table width="100%">
  <tr>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\AddingCombo_1_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>コンボは2段のみ</b>
    </td>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\AddingCombo_2_hq72_w952.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>Data Assetを編集</b>
    </td>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\AddingCombo_3_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>3段目コンボ追加</b>
    </td>
  </tr>
</table>

* **先行入力システム (Input Buffering)**:  
  先行入力受付ウィンドウ（`Window_PreInput`）中に検知した入力タグを `PreInputTagBuffer` に一時保持。コンボ入力許可ウィンドウ（`Window_Combo`）への移行時に、バッファ内の入力タグに対応するアビリティを自動実行し、アクションゲームの操作レスポンスを向上させます。

* **ソケットベースの攻撃判定 (Socket-based Hit Trace)**:  
  C++ でカスタム `UAbilityTask_HitTrace` を実装。毎フレーム、武器に配置した複数の `Socket` の位置変化を追跡し、前フレームから現在フレームまでの軌跡を `Line Trace`（または `Sphere Trace`）で検出することで、高速な武器モーションでも安定した攻撃判定を実現しました。

* **低レイテンシなクライアント主導の攻撃判定**:  
  前述の `UAbilityTask_HitTrace` では、クライアント側で攻撃判定を実行します。これにより、ネットワーク遅延やサーバーとの同期ズレによって、画面上では命中している攻撃がサーバー側で却下される問題を軽減します。クライアントで検出したヒット結果を `FGameplayAbilityTargetData_SingleTargetHit` に格納し、`ServerSetReplicatedTargetData` を介してサーバーに送信することで、サーバー側でダメージ計算を行います。

* **段階的タメ攻撃 (Multi-Stage Charged Attack)**:
  `UMyChargeComboAbility` で 4 段階のタメ状態を管理。タイマー（`Stage2TimerHandle` ～ `Stage4TimerHandle`）でタメ段階を進行させ、各段階に対応するビジュアル・サウンド Cue を再生。基礎威力（`MotionValue`）に段階別の倍率（`MotionValueMultiplier`）を乗算し、`SetByCaller` 経由でダメージ計算処理（`ExecCalc`）に渡します。

* **パリィ・ガード・カウンター (Parry, Block & Counter)**:  
  * **パリィからガードへの動的遷移**: `UMyParryBlockAbility` で入力のホールド状態を監視。アニメーションが `Window_Combo` に達した際、入力を押し続けている場合は自動的にガードアビリティに移行します。入力を離している場合はパリィアニメーションを終了します。
  * **カウンターへの連携**: パリィ成功時に `Event_CounterSucceed` イベントを受け取り、カウンターアビリティを起動します。

<table width="100%">
  <tr>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ParryCharge_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>ジャストガード(パリィ) → カウンター攻撃 → タメ攻撃</b>
    </td>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ChangeWeaponCombo_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>武器Combo Table動的切り替え ＆ Motion Warping</b>
    </td>
  </tr>
</table>

### **2. 🎒 Fast Array Serializer によるインベントリ同期**
（詳細な **シーケンス図** は [こちら](#-インベントリ装備システム) をご覧ください。）

* **ネットワーク帯域の最適化**:  
  インベントリ・装備システムには、**Fast Array Serializer**（`FInventoryFastArray` / `FInventoryEntry`）を採用。アイテム情報全体の同期を避け、**アセット ID（`FPrimaryAssetId`）** と **GUID（`FGuid`）** のみをシリアライズすることで、送信データ量を削減し、ネットワーク帯域の使用を効率化します。

* **非同期アセットロードとライフサイクル管理**:  
  `UAssetManager`、`TSoftClassPtr`、`FPrimaryAssetId` を活用し、必要なアセットを非同期ロードすることで、不要なアセットの読み込みを抑制します。

<table width="100%">
  <tr>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\InventoryChange_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>ポーション使用＆武器装備</b>
    </td>
    <td align="center" width="50%" valign="top">
      <img src="Docs\Media\ClientWatchClientChangeWeapon_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>クライアント1の武器変更（クライアント2視点）</b>
    </td>
  </tr>
</table>

### **3. 🎯 パフォーマンス最適化**

* **C++ 主導のアビリティ設計とキャッシュ最適化 (C++-Based Gameplay Ability)**:  
  すべての Gameplay Ability (GA) は、C++ クラス `UMyAbility` を継承して実装しています。Blueprint でノードを組まずに GA を実装できる設計とし、**Blueprint Virtual Machine による実行オーバーヘッドを削減**しています。
  * **プランナーフレンドリー**:プランナーは Detail パネルで再生する Montage や攻撃力パラメータなどを指定するだけで調整可能です。
  * **キャスト結果のキャッシュ**: アビリティ実行時の処理負荷を軽減するため、`UMyAbility::OnAvatarSet` で `AbilitySystemComponent` を事前に Cast し、メンバー変数 `MyAbilitySystemComponent` にキャッシュしています。高頻度で呼び出される `ActivateAbility` 内での `Cast<T>` を不要にしています。

  * **GC 安全性とスマートポインタ**:  
  ViewModel (`UVM_MyViewModelBase`) や非同期アセットローダーの Lambda Capture では、`Model` への参照を `TWeakObjectPtr` で保持。これにより、参照先の生存期間に依存しない安全な参照管理を実現し、不要な参照によるオブジェクトの寿命延長を防いでいます。

* **コンポーネントプール・サブシステム (Widget Component Pooling Subsystem)**:  
  C++で実装したオブジェクトプール。ゲーム開始時、`AMyHUD::BeginPlay` にダメージテキスト表示用の `Widget Component` を事前生成してプールに格納し（`UDamageNumberPoolSubsystem::InitializePool`）、`AvailablePool` と `InUsePool` 間で再利用します。これにより、Spawn / Destroy の頻発による動的メモリ確保を抑制し、**CPUスパイクとメモリ断片化の発生を抑えます**。

* **イベント駆動型設計による Tick 処理の削減と疎結合化**:  
  AI コントローラー（`AMyAIController`）を含む主要なゲームオブジェクトの `Tick` を無効化。アビリティ終了時（`UMyAbility::EndAbility`）に C++ 側からライフサイクルイベント（`Event_Ability_Lifecycle_End`）を送信することで、イベント駆動型のアーキテクチャを実現しています。  
  * **敵 AI の意思決定（Gameplay Event → StateTree Event）**: 敵キャラクター側のパッシブ GA が Gameplay Event を監視・受信し、**StateTree イベント**へ変換・送信します。これをトリガーとして AI の状態遷移を実行することで、Tick によるポーリングを不要とした効率的な意思決定を実現しています。  
  * **プレイヤーキャラクターの設計**: プレイヤー側も同じライフサイクルイベントを受信します（現状、受信後の処理は未実装）。イベントの送信元（Ability）と受信先（Character）を疎結合にすることで、既存の AI 側の実装に影響を与えず、プレイヤー固有の機能を容易に拡張できる設計としています。

### **4. 📐 計算ロジックとクラス設計**

* **ExecCalcによるダメージ計算 (`UExecCalc_Damage`)**:  
  ダメージ計算ロジックをキャラクターやアビリティから分離し、独自の `UGameplayEffectExecutionCalculation` 派生クラス (`UExecCalc_Damage`) に集約しています。  
  * **多様な戦闘要素の統合**: 攻撃側のステータスやGA固有の威力（Motion Value）、ターゲット側の物理・属性防御力、Physical Material に基づく部位別判定（頭・胴・足）、さらにクリティカル・パリィ成功・ガードなどの戦闘状態を総合的に評価し、最終ダメージを算出します。  
  * **拡張性**: 属性相性、状態異常、一時的な攻撃力バフなどの要素を、ダメージ計算ロジックに容易に追加できる設計です。

* **Custom Gameplay Effect Context (`FMyGameplayEffectContext`)**:  
  クリティカル（`bIsCriticalHit`）、パリィ（`bIsCountered`）、ガード（`bIsBlocked`）の各フラグをネットワーク経由で同期するため、`FGameplayEffectContext` を継承した `FMyGameplayEffectContext` を実装。`NetSerialize` をオーバーライドし、各フラグのシリアライズ処理を実装しています。

* **ポリモーフィックな敵キャラクターUIと動的なMVVMバインディング**:  
  OOPとポリモーフィズムを活用し、敵の種類や状況に応じてUI表示を切り替えられる、疎結合な戦闘UIシステムを構築しました。  
  * **ViewModelの共通管理**: 敵の基底クラス（`AMyEnemyBase`）で、HPなどのステータスを監視・通知する `ViewModel`（`UVM_Enemy`）を初期化・保持します。  
  * **通常エネミーの頭上UI**: 各敵にアタッチされた `WidgetComponent`（HPバー）が、基底クラスの `ViewModel` とのバインディングを設定し、ステータスの変化に応じて表示を自動更新します。
  * **ボス専用HUDへの動的バインディング**: ボスに `IBossInterface` を実装し、プレイヤーが接近した際にインターフェース経由で `ViewModel` を取得することで、具体的なボスクラスへの依存を排除します。プレイヤーのメインHUD下部に配置されたボス専用の大型HPゲージが、取得した `ViewModel` に動的にバインドすることで、共通のデータソースを再利用しながら、敵の種類に応じたUI表示を実現しています。

<table width="100%">
  <tr>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\BossHealthBar_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>Boss&一般エネミーのHPバー</b>
    </td>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\UpgradeAttribute_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>ステータス割り振りで攻撃力上昇</b>
    </td>
    <td align="center" width="33%" valign="top">
      <img src="Docs\Media\WeaponAbility_hq72_w600.gif" style="width: 100%; max-width: 100%; height: auto;"/><br/>
      <b>武器アビリティ：ファイアボール</b>
    </td>
  
  </tr>
</table>

### **5. ⚙️ その他のコアシステム**

* **キャラクター成長システム**
  * **レベルアップとステータスポイントの割り振り**: 経験値（XP）に応じたレベルアップシステムを実装。レベルアップ時にプレイヤーは「Attribute Points」を獲得。
  * **主要ステータスと二次ステータスの連動**: GAS の `AttributeSet` を用いてキャラクターのステータスを管理。プレイヤーが**主要ステータス**（`Strength`、`Vitality`、`Dexterity` など）にポイントを割り振ると、その値に応じて**二次ステータス**（最大 HP、基礎攻撃力など）が自動的に更新される仕組みを実装。これにより、拡張性の高いキャラクター成長システムを実現。

* **動的武器アビリティ**
  * **アビリティの動的な付与・削除**: 武器アセットにアビリティを設定し、武器の装備時に Ability System Component（ASC）へ付与、装備解除時に削除します。
  * **イベント駆動型のアビリティ発動**: 攻撃モーション（剣の斬撃など）中に `AnimNotify` から `Weapon Ability Event` を送信し、武器固有のアビリティを発動します（例：斬撃の途中で剣先からファイアボールを発射）。

* **セーブ/ロードシステム**
  * **`USaveGame` を利用したセーブ/ロード**: `USaveGame` を継承したクラスを実装し、セーブ/ロード機能を構築。
  * **キャラクターの進行状況とインベントリの保存**: キャラクターのレベル、経験値、未使用のステータスポイント、主要ステータスに加え、インベントリ内の全アイテム（`PrimaryAssetId`、スタック数、装備状態など）を一括保存。

* **Motion Warping**
    * アクションの手触りを向上させるため、`UAbilityTask_StartWarp` をC++で実装し、プレイヤーの入力方向に応じてターゲット方向へ向きを補正する。
    
* **ヒットストップ**
    * 攻撃ヒット時にアビリティから `HitStopCue` (GameplayCue) を発火。各モーションの `CustomTimeDilation` を制御し、打撃の手ごたえを演出します。

---

## **🏗️ Architecture Overview**

### **⚔️ カスタムコンボシステム**
* #### **⏳ シーケンス図**
[⬆ 本文へ戻る](#1-️-戦闘--コンボシステム) ・ [⬆ トップへ戻る](#ue5--cマルチプレイアクションゲーム-技術デモ-gas--mvvm--statetree--fastarrayserializer)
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

### **🎒 インベントリ＆装備システム**
* #### **⏳ シーケンス図（Client Side）**
[⬆ 本文へ戻る](#2--fast-array-serializer-を用いたインベントリ同期) ・ [⬆ トップへ戻る](#ue5--cマルチプレイアクションゲーム-技術デモ-gas--mvvm--statetree--fastarrayserializer)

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
│   ├── AbilitySystem/       # GAS のコアコンポーネント（カスタムコンボシステムを含む）、カスタムAttributeSet、およびグローバル設定
│   │   ├── Abilities/       # 具体的なアビリティ（GA）。コンボ基底、タメ攻撃、回避、パリィ/ガード、プロジェクタイル発射スキルなど
│   │   ├── Data/            # コンボテーブル、武器種コンボ対応テーブル、レベルアップ経験値などのデータアセット
│   │   ├── ExecCalc/        # ダメージ計算ロジック
│   │   └── Tasks/           # カスタムアビリティタスク。クライアント主導の攻撃判定や向きの動的補正など
│   ├── Actor/               # ワールド上のベースActor（スキルから生成されるプロジェクタイルなど）
│   ├── AI/                  # AIコントローラー、StateTreeコンポーネント、およびカスタム角度エバリュエーター（TargetAngleEvaluator）
│   ├── Character/           # キャラクターロジックの基底および実装（プレイヤー/エネミー）。基本状態の管理やインターフェースの実装
│   ├── Cue/                 # バトルの視覚・聴覚フィードバックを制御するGameplay Cueロジック（ヒットストップ（HitStop）、溜めエフェクトなど）
│   ├── DamageNumber/        # 被弾時のダメージテキストを表示するコンポーネントまたはロジック
│   ├── Game/                # ゲームモード（GameMode）、グローバル定義（Gameplay Tagsの定義など）
│   ├── Input/               # カスタム Enhanced Input Component、Input Action を Gameplay Tag にマッピングするデータアセット
│   ├── Interaction/         # インターフェース。
│   ├── Inventory/           # FastArraySerializer によるインベントリ
│   │   └── Data/            # アイテムや装備などのデータアセット
│   ├── Player/              # プレイヤーコントローラー（PlayerController）、プレイヤー状態（PlayerState）などのコアロジック
│   ├── SaveGame/            # ゲームの進行度セーブ/ロードに関するクラスおよびサブシステム
│   ├── UI/                  # HUD、View Model、Widget など
│   └── MyAbilityTypes.h     # カスタムGameplay Effect Context構造体
└── Private/                 # ディレクトリ構造はpublicと同じ
```

---

## **🚀 Future Roadmap**
 
* **StateTreeの強化**: 複数AIによる連携行動（包囲網、ヘイトシステム）の実裝。  
* **ターゲットロック**: ターゲットロック機能を実装する。  
