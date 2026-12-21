# Phase 07 — Dual / Multi-Domain Time Model

**狀態：** 架構規格草案 v1；作為 Phase 07 的時間模型基準，進入實作前仍須通過時間語義與轉換測試。
**設計決策：** Dual / Multi-Domain Time。原始素材保留原生時間座標；PROTAGONIST 建立精確、可追溯的共同時間表示。
**既有約束：** Hybrid Ontology + Layered Hybrid Mapping。原始資料不被取代；Temporal State 按需建立；Reversible Data Flow 僅在演算啟動時建立。

## 1. 問題定義

PROTAGONIST 會同時處理不同時間域：

- Audio：source sample frame 與 sample rate。
- MIDI：sequence tick、PPQ，以及隨時間變化的 tempo map。
- Automation：來源應用程式的原生時間單位、控制點與 interpolation。
- DAW arrangement：秒、節拍、小節、區段位置及文件時間原點。

這些座標不能被假定為同一種整數刻度。尤其 MIDI tick 不是固定秒數；tempo 改變後，同一 PPQ tick 的時間長度會隨區段而改變。音訊 frame 則屬於素材自己的 sample-rate domain。

因此，單一固定 ticks-per-second 數值不能作為所有來源時間的無損共同本體。

## 2. 核心決策：兩層時間表示

### 2.1 Native Time — 原生時間

每個來源保留其原生座標與定義：

- Audio：asset ID、frame index、sample rate。
- MIDI：sequence ID、tick index、PPQ、tempo-map version。
- Automation：source ID、原生時間單位、原始控制點與 interpolation metadata。
- Arrangement：來源文件提供的原始位置及其單位。

原生資料是來源事實，不因匯入而覆寫。來源檔案的原始 bytes 或等價無損表示由 Media/Source layer 管理。

### 2.2 Canonical Time — 統一時間

跨素材對齊使用文件級共同時間座標，定義為以秒為單位的**精確有理數**：

\[
T = \frac{n}{d}\;\text{seconds},\quad n\in\mathbb{Z},\;d\in\mathbb{Z}_{>0}
\]

要求：

1. 分母永遠為正數。
2. 儲存前以 gcd 約分，形成唯一正規表示。
3. 支援負時間，以容納 pre-roll、pickup 與文件原點之前的素材。
4. 不使用 binary floating-point seconds 作為權威時間值。
5. 加減、比較及換算使用 checked integer arithmetic；任何溢位都必須明確失敗，不得 wrap、截斷或默默改成浮點近似。
6. 若有理數運算在目前整數表示範圍內無法安全完成，操作明確失敗；不得自行降低精度。

Canonical Time 是對齊座標，不取代 Native Time，也不代表所有素材都必須被重採樣或重新量化。

## 3. 各時間域的映射

### 3.1 Audio frame → Canonical Time

對 sample rate 為 \(f_s\) 的音訊素材，來源 frame \(i\) 對應：

\[
T_{source}(i)=\frac{i}{f_s}
\]

若該素材在文件時間線的放置起點為 \(T_0\)，則：

\[
T_{document}(i)=T_0+\frac{i-i_0}{f_s}
\]

其中 \(i_0\) 是 region 的 source start frame。來源 frame index、sample rate 與 region placement 必須分開保存。

### 3.2 MIDI PPQ tick → Canonical Time

MIDI tick 不能直接視為秒。對 PPQ 為 \(P\) 的 sequence，在 tempo 固定的區段內，若每四分音符長度為 \(\mu\) microseconds，tick 差 \(\Delta k\) 對應：

\[
\Delta T=\frac{\Delta k\cdot\mu}{P\cdot 10^6}\;\text{seconds}
\]

Tempo change 形成分段映射。每個 tempo event 從其所屬 tick 起生效；相同 tick 的事件必須依來源順序保留。跨越多個 tempo segment 時，總時間是各段精確有理數時間的總和。

Tempo map 必須有版本與來源身份。若來源沒有 tempo map，或 PPQ/tempo 資料不完整，不得猜測 BPM；該 MIDI sequence 可保留在 Native Time，但不能宣稱已完成精確的秒時間映射。

### 3.3 Automation → Canonical Time

匯入時必須識別來源時間單位及其定義。若來源提供精確的秒、sample、PPQ 或文件 tick，可依相應映射建立 Canonical Time。

若來源只提供無法確定精度的浮點時間或未公開單位，必須保留原始值、單位描述及來源 metadata，並將轉換標記為 approximate/unsupported；不得偽裝成 exact mapping。

Interpolation、parameter identity、同一時間點的來源排序及原始值都必須保留。

### 3.4 Bars / Beats / Musical Position

小節、拍與音樂位置是依賴 tempo map、meter map、PPQ 與文件起點推導的音樂座標，不是獨立的絕對時間真值。

Tempo map 與 meter map 必須分開版本化。Tempo 改變會影響 tick-to-seconds 映射；meter 改變會影響 bar/beat 標記，但不應改寫已保存的 Canonical Time。

## 4. 多素材同步與文件時間原點

每份 PROTAGONIST document 擁有明確的 time origin。所有已映射素材都以該 origin 建立文件級 Canonical Time。

- Source-relative position：素材內部位置。
- Document-absolute position：素材在文件時間線的位置。
- Region placement：將來源區段放置到文件時間線的映射。
- Offset：文件原點、來源原點與 region placement 之間的明確差值。

同步是位置對照，不是自動修改來源資料。兩個素材在文件時間線上重合，不代表它們的原生座標相同。

若兩個來源無法建立精確映射，系統仍可保留兩者原始資料，但不得把它們標記為已精確同步。

## 5. 與既有 Phase 05 TimelineClock 的關係

Phase 05 已有正整數 ticks-per-second 的 TimelineClock。Phase 07 不會直接刪除或暗中改寫該 contract。

新時間本體與既有 TimelineClock 的關係如下：

- Canonical rational seconds 是 Phase 07 跨域對齊的權威時間表示。
- Phase 05 integer tick 是既有 C++ timeline contract 的執行座標／適配目標。
- 兩者之間必須經過明確 adapter。
- 若 rational time 可被該 TimelineClock 精確表示，adapter 可輸出 exact tick。
- 若不能精確表示，adapter 必須依明確量化政策輸出，並記錄 rounding mode、量化誤差及原始精確時間；若呼叫端要求 exact，則拒絕轉換。
- 不得默認 round-to-nearest，不得靜默位移事件。

這個相容層讓既有 Phase 05 實作繼續有效，同時避免把固定 TPS 誤認為所有素材的共同原生時間。

## 6. Temporal State 的時間語義

Temporal State 是演算過程中的狀態快照，不是媒體檔案，也不是每個 sample 或每個 MIDI event 的同義詞。

每個 Temporal State 至少必須能關聯：

- document ID 與 time-origin ID；
- Canonical Time；
- 參與該狀態的 source/region/lane/event identity；
- model/module ID 與 version；
- branch ID；
- 對應 transition boundary 的完整 parameter snapshot；
- mapping status（exact / quantized / approximate / unsupported）及其來源；
- 若為衍生狀態，則保存 parent/provenance 關係。

Temporal State 的最小粒度不在本文件中硬性定為一個 sample、一個 MIDI tick 或固定毫秒。它將由下一個設計項目依操作類型定義：離散事件、automation control point、audio block/frame range，以及數學 transition boundary 必須各自有明確語義，不可混為單一粒度。

## 7. 映射品質與資訊損失標記

每次 Native ↔ Canonical 或 Canonical ↔ Phase 05 tick 的轉換，都必須記錄狀態：

- **Exact**：可逆的精確座標轉換，沒有量化。
- **Quantized**：依明確政策量化；保留原值、目標值、誤差與 rounding mode。
- **Approximate**：來源精度或定義不足，只能建立近似映射。
- **Unsupported**：缺少必要 metadata 或映射規則；保留 Native Time，不建立虛假的 Canonical Time。

資料轉換與數學映射的可逆性是兩回事。即使 RCS 模型可逆，若輸入時間先被量化，整個素材流程也不因此自動可逆。資訊損失必須由 mapping layer 明確記錄。

## 8. 失敗規則

以下情況必須明確失敗，且不得留下部分更新：

- 分母為零、非法或未正規化的時間值；
- 有理數運算溢位；
- sample rate、PPQ、tempo 或來源時間單位缺失/無效；
- tempo map 不完整或有無法解釋的同 tick 排序；
- 要求 exact mapping，但來源只能 approximate/quantized；
- 量化政策未明確指定；
- 同一來源時間點的排序資訊在轉換中遺失；
- 不同來源被錯誤當成相同原生時間域。

## 9. 版本與相容性原則

本規格先定義語義，不直接改動 RCS-01/RCS-02 公式、TemporalEngine transition boundary、ParameterTimeline 或既有 Phase 05 資料結構。

後續實作應採獨立的 time-domain types 與 adapters，並提供版本化序列化、精確換算測試、量化誤差測試、tempo-change 測試及多素材同步測試。既有整數時間資料應可透過其原始 TPS 與文件 time origin 解讀；不能推導的 metadata 必須標記未知，不得補造。

## 10. 下一階段工作

1. 定義 Temporal State 的最小單位與生命週期。
2. 定義 audio/MIDI/automation 多素材同步及 region offset contract。
3. 定義精度、量化、rounding 與資訊損失的 machine-readable schema。
4. 實作 MIDI SMF reader/writer 與 PPQ/tempo-map exact conversion。
5. 實作 Automation import/export adapter。
6. 實作 Audio Region adapter。
7. 執行 MIDI、Automation、Audio Region 的跨域 round-trip 與整合測試。

**原則：保留來源時間；統一對照時間；任何近似都要明示；任何損失都要可追溯。**
