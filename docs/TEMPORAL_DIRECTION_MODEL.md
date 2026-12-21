# PROTAGONIST — 雙向時間、參數時間線與分支圖規格

**狀態：** RCS-01 C++ 時間層及本階段進階基礎設施已實作；跨語言固定向量已建立。
**核心原則：** 正向與逆向是同一數學映射的兩種時間運算方向，不是執行與 Undo 兩種不同功能。

## 1. 時間方向不是 Undo

令離散時間位置為整數 t，狀態為 S_t。往未來使用 F，往過去使用 F⁻¹。Undo/Redo 是 History 游標操作；Replay 是由已知起點重算；Checkpoint 是載入已驗證的保存資料。只有前兩項是數學時間方向運算。

## 2. 時間邊界參數

完整參數快照 Θ_t 屬於 t 與 t+1 之間的轉移邊界：

S_(t+1) = F_(Θ_t)(S_t)
S_t = F_(Θ_t)^(-1)(S_(t+1))

往過去跨越邊界的順序是 T-1、T-2、……。每一步必須使用原本屬於該邊界的參數。缺少快照時必須明確失敗，不能沿用鄰近參數，也不得改變狀態或時間位置。

## 3. ParameterTimeline 持久化

檔案：cpp/include/protagonist/temporal_engine.hpp 與 cpp/include/protagonist/temporal_advanced.hpp。

ParameterTimeline 以有序整數邊界索引保存 Params(K,L,alpha,beta)。時間線允許稀疏索引，但引擎只接受精確邊界。

serialize_parameter_timeline / deserialize_parameter_timeline 使用 PROTAGONIST_PARAMETER_TIMELINE v1：
- magic、schema version、time-origin metadata、entry count；
- 每筆資料為 boundary K L alpha beta；
- 以 max_digits10 保存 double；
- 拒絕未知版本、格式錯誤、截斷、重複邊界、非有限參數、超量紀錄及尾隨資料。

這是可重現的文字序列化格式，不提供加密、認證、原子寫檔或 crash-safe replacement。time_origin 是中繼資料；v1 的 boundary 仍是有號絕對索引。

## 4. 確定性參數排程器

DeterministicScheduler(seed).at(boundary) 是純函數：輸出只取決於 seed 與 signed boundary，不依賴呼叫順序、隱藏游標或 random_device。測試會以不同時間索引重複取樣，確認同一索引輸出一致。

目前排程器以固定 64-bit 整數混合，再產生有界的三角函數參數曲線。這是示範排程，不是 RCS-01 方程的一部分。不同平台的 sin/cos 實作可能產生少量 ULP 差異；若要求跨平台精確重現，應保存已產生的參數快照，而不是重新生成。

## 5. TemporalBranchGraph 分支圖

每個 branch 包含：
- 唯一 branch ID；
- parent branch ID（root 為空）；
- anchor state 與 anchor time；
- 自己獨立的 ParameterTimeline。

fork 會以值複製父分支時間線。修改子分支不會修改父分支或兄弟分支。分支圖以 PROTAGONIST_TEMPORAL_BRANCH_GRAPH v1 序列化；輸出依 parent-first 排列。載入時驗證 schema、父節點關係、唯一 ID、唯一邊界、有限數值、完整資料及尾隨資料。

這是具備文字持久化的分支圖資料模型；目前沒有併發編輯、分支合併、內容定址儲存、檔案鎖、加密或 crash-safe 寫入。

## 6. 任意時間導航與區間重算

- state_at(branch_id, target_time)：從該分支 anchor 重算至任意目標時間。
- recompute_interval(branch_id, from_time, to_time)：先從 anchor 算出 from_time，再回傳 from_time 至 to_time（含端點）的每個狀態；支援正向與逆向區間。
- set_parameter_and_recompute：修改指定分支的邊界參數，並回傳目標時間重新計算後的狀態。

目前單次請求從 branch anchor 到區間終點的總重算路徑最多允許一百萬個轉移步驟。建立子分支時會檢查 anchor state 是否符合父分支在 anchor time 的狀態；修改早於 branch anchor 的參數會被拒絕，必須從更早的已知狀態建立新分支。若參數修改後重算失敗，時間線不會提交部分變更。任何必要邊界缺少參數時，重算會明確失敗。改動過去參數會改變其後的重算軌跡；應在新分支進行，不得將舊的下游狀態視為仍然有效。

## 7. 跨語言一致性向量

visual-lab/rcs01_conformance_v1.tsv 是固定版本的共用資料，包含初始狀態、參數、預期正向輸出與逆向還原結果。以下三個測試端讀取同一份 TSV：
- C++：cpp/tests/test_shared_conformance.cpp
- Python：reference/test_shared_conformance.py
- Browser Visual Lab：visual-lab/conformance.html

v1 向量的最大座標絕對誤差門檻為 2e-14。這只適用於目前列出的固定向量，不是所有長軌跡或所有平台的通用誤差上限。新增向量時應發布新版本，不要悄悄改寫 v1。

## 8. 驗證與限制

C++ 自動測試涵蓋時間線序列化、格式錯誤拒絕、排程器純函數性、分支獨立、分支圖 round-trip、任意時間導航及區間重算。GitHub Actions 執行 Python 參考測試、共用向量 Python runner 與 C++ CTest。

本階段不證明物理時間旅行、因果逆轉、辛性、混沌、遍歷性、全域有界性或普遍數值穩定；也不代表音訊、插件或 Reaktor 產品整合完成。

**架構決策：**時間方向由數學映射負責；參數快照由邊界時間線管理；分支圖保存不同實驗的 anchor 與參數；任意時間導航必須依照對應邊界重算。History 游標不得被當成逆向運算。
