# PROTAGONIST — MASTER MATHEMATICAL & SYSTEM SPECIFICATION

**Technical Review Release**  

> 本文件是 PROTAGONIST 的數學與系統規格母文件。RCS-01 是原始基準模型；RCS-02 是獨立的辛映射變體，不得取代或混寫 RCS-01。RCS-03–05 分別定義歷史事件、可逆模組組合及聲音控制映射。C++17 研究核心已提供對應的 event store、module contract／composition 與 reference sonification 實作；這些不是產品級資料庫、動態載入器或 DAW 音訊引擎。

---

## 0. 專案定義與規格原則

PROTAGONIST 的核心不是某一種音色、效果器或合成器架構，而是一套可逆、可組合、可追蹤的數學演化系統。聲音是這套系統的一種應用方式，不是算法本體的定義。

**核心原則：Reversibility First. Complexity Follows.**


### 0.1 驗證標記

本文件使用以下狀態，不可混用：

- **Analytically established**：由公式或數學性質推導成立。
- **Numerically tested**：已用數值方法測試，結果及容差有記錄。
- **Reference implementation tested**：參考程式已實際執行測試。
- **Product integration tested**：已在實際 DAW、插件格式或 Reaktor 環境測試。
- **Proposed / not yet implemented**：設計提案，尚未完成程式實作或測試。

「公式可逆」不等於「浮點程式 bitwise 完全可逆」；「參考程式通過」也不等於「產品整合通過」。

---

# EPISODE 01 — RCS-01: REVERSIBLE CORE SYSTEM

## 1.1 狀態空間

RCS-01 的狀態向量定義為：

\[
S_n = (x_n,y_n,z_n,w_n)^T \in \mathbb{R}^4
\]

四個變數共同構成系統狀態。它們不是音訊左右聲道，也不預先代表頻率、振幅或其他音樂參數。

參數向量：

\[
\Theta_n=(K_n,L_n,\alpha_n,\beta_n)
\]

其中：

- \(K\)：第一個非線性剪切變換的強度。
- \(L\)：第二個非線性剪切變換的強度。
- \(\alpha\)：第一組狀態耦合係數。
- \(\beta\)：第二組狀態耦合係數。

單次演化中，參數可視為固定；若參數隨步數改變，必須記錄每一步實際使用的完整參數快照。

## 1.2 四個基本變換

RCS-01 由四個可逆 shear（剪切映射）組成。

### A — Nonlinear Y-Shear

正向：

\[
y'=y+K\sin(x+\alpha z)
\]

其他座標保持不變。逆向：

\[
y=y'-K\sin(x+\alpha z)
\]

### B — Linear X-Shear

正向：

\[
x'=x+y
\]

其他座標保持不變。逆向：

\[
x=x'-y
\]

### C — Nonlinear W-Shear

正向：

\[
w'=w+L\sin(z+\beta x)
\]

其他座標保持不變。逆向：

\[
w=w'-L\sin(z+\beta x)
\]

### D — Linear Z-Shear

正向：

\[
z'=z+w
\]

其他座標保持不變。逆向：

\[
z=z'-w
\]

## 1.3 正向映射

定義：

\[
F_{\Theta}=D\circ C\circ B\circ A
\]

因此實際執行順序是 **A → B → C → D**。以中間狀態明確表示：

\[
\begin{aligned}
y_A &= y_n+K\sin(x_n+\alpha z_n)\\
x_B &= x_n+y_A\\
w_C &= w_n+L\sin(z_n+\beta x_B)\\
z_D &= z_n+w_C
\end{aligned}
\]

最終狀態：

\[
S_{n+1}=(x_B,y_A,z_D,w_C)^T
\]

## 1.4 逆向映射

\[
F_{\Theta}^{-1}=A^{-1}\circ B^{-1}\circ C^{-1}\circ D^{-1}
\]

實際執行順序必須是 **D⁻¹ → C⁻¹ → B⁻¹ → A⁻¹**：

\[
\begin{aligned}
z_n &= z_{n+1}-w_{n+1}\\
w_n &= w_{n+1}-L\sin(z_n+\beta x_{n+1})\\
x_n &= x_{n+1}-y_{n+1}\\
y_n &= y_{n+1}-K\sin(x_n+\alpha z_n)
\end{aligned}
\]

重要：C⁻¹ 必須使用還原後的 \(z_n\)；A⁻¹ 必須使用還原後的 \(x_n,z_n\)。不可任意更改逆向次序。

## 1.5 可逆性

每一個 shear 都只改變一個座標，且該座標可以由其他未改變座標及輸出值唯一還原。因此每一個基本映射都是雙射，其複合映射亦為雙射：

\[
F_{\Theta}^{-1}(F_{\Theta}(S))=S
\]

\[
F_{\Theta}(F_{\Theta}^{-1}(S'))=S'
\]

這是數學上的可逆性，不代表浮點運算能在所有情況下逐 bit 還原。

## 1.6 Jacobian 與體積守恆

A 的 Jacobian（座標順序 \((x,y,z,w)\)）：

\[
J_A=\begin{bmatrix}
1&0&0&0\\
K\cos(x+\alpha z)&1&\alpha K\cos(x+\alpha z)&0\\
0&0&1&0\\
0&0&0&1
\end{bmatrix}
\]

B：

\[
J_B=\begin{bmatrix}1&1&0&0\\0&1&0&0\\0&0&1&0\\0&0&0&1\end{bmatrix}
\]

C：

\[
J_C=\begin{bmatrix}
1&0&0&0\\
0&1&0&0\\
0&0&1&0\\
\beta L\cos(z+\beta x)&0&L\cos(z+\beta x)&1
\end{bmatrix}
\]

D：

\[
J_D=\begin{bmatrix}1&0&0&0\\0&1&0&0\\0&0&1&1\\0&0&0&1\end{bmatrix}
\]

四者皆為三角型矩陣且：

\[
\det(J_A)=\det(J_B)=\det(J_C)=\det(J_D)=1
\]

故：

\[
\det(J_F)=1
\]

RCS-01 是體積守恆映射（volume-preserving）。**不能只因為 determinant 為 1，就宣稱 RCS-01 是 symplectic。** 體積守恆與辛結構守恆是不同條件。

## 1.7 RED / BLUE

- **RED**：正向演化，\(S_{n+1}=F_{\Theta_n}(S_n)\)。
- **BLUE**：往過去運算，從目前狀態計算前一時間位置：\(S_n=F_{\Theta_n}^{-1}(S_{n+1})\)。

RED 與 BLUE 是同一系統的兩個時間運算方向。BLUE 不是 Undo、讀取舊快照或單純把正向結果倒放；它必須從目前狀態呼叫逆向映射，計算前一個時間位置。方向切換不應重置狀態。History Undo/Redo 仍是另一種資料管理操作。

## 1.8 參數歷史與浮點精度

若參數隨步數變動，定義 \(\Theta_n\) 為跨越時間邊界 \(n\leftrightarrow n+1\) 時使用的完整參數快照：

\[
S_{n+1}=F_{\Theta_n}(S_n),\qquad
S_n=F_{\Theta_n}^{-1}(S_{n+1})
\]

一段長度為 N 的參數序列為：

\[
H_N=(\Theta_0,\Theta_1,\ldots,\Theta_{N-1})
\]

逆向時必須按時間反向取用參數：從時間位置 N 往過去，先使用邊界 \(N-1\) 的 \(\Theta_{N-1}\)，最後使用 \(\Theta_0\)。不可把最新參數套用於所有過去邊界。若缺少所需邊界的參數快照，時間運算必須明確失敗，不可自行猜測或沿用其他邊界的參數。若修改已經走過的邊界參數，後續狀態需從一致的較早狀態重新計算，並將新軌跡視為另一個 branch。

工程要求：

- 核心運算初期採 double precision。
- 固定每個映射的運算順序。
- 偵測 NaN、Inf 與非法參數。
- 不可在核心狀態中任意 clamp 或截斷數值，因為這可能破壞可逆性。
- 設定數值誤差容差、長序列測試及 checkpoint。
- 區分逆算重建與直接從歷史 checkpoint 還原。後者是 history-based restoration，不是浮點逆算精確性的證明。

**狀態：**公式、可逆性與體積守恆解析成立。Python 參考測試及 C++17 RCS-01 測試均涵蓋數值往返；Python Visual Lab 另有數值 Jacobian 檢查。這些不是產品整合測試。

---

# EPISODE 02 — RCS-02: CANONICAL REVERSIBLE DYNAMICS

## 2.1 定位

RCS-02 是獨立的辛映射變體（symplectic variant），不是 RCS-01 的更名版，也不應取代 RCS-01。它修改非線性 kick 的作用座標，使其符合指定 canonical structure。

採用 canonical 座標排列：

\[
q=(x,z)^T,\qquad p=(y,w)^T
\]

\[
X=(x,z,y,w)^T
\]

標準辛矩陣：

\[
J=\begin{bmatrix}0&I\\-I&0\end{bmatrix}
=\begin{bmatrix}
0&0&1&0\\0&0&0&1\\-1&0&0&0\\0&-1&0&0
\end{bmatrix}
\]

辛映射必須滿足：

\[
M^TJM=J
\]

其中 \(M\) 是映射對 canonical 座標的 Jacobian。

## 2.2 A* — Canonical Nonlinear Kick

定義：

\[
u=x+\alpha z
\]

選擇勢能函數：

\[
V_A(q)=K\cos(u)
\]

因為：

\[
\nabla V_A=(-K\sin u,-\alpha K\sin u)^T
\]

採用 \(p'=p-\nabla V_A\)，得到：

\[
\begin{aligned}
y_A&=y+K\sin(u)\\
w_A&=w+\alpha K\sin(u)
\end{aligned}
\]

逆向：

\[
\begin{aligned}
y&=y_A-K\sin(u)\\
w&=w_A-\alpha K\sin(u)
\end{aligned}
\]

## 2.3 B — X Drift

\[
x_B=x+y_A,\qquad z_B=z
\]

動量不變。逆向：

\[
x=x_B-y_A,\qquad z=z_B
\]

## 2.4 C* — Canonical Nonlinear Kick

定義：

\[
v=z+\beta x_B
\]

勢能函數：

\[
V_C(q)=L\cos(v)
\]

其梯度：

\[
\nabla V_C=(-\beta L\sin v,-L\sin v)^T
\]

正向：

\[
\begin{aligned}
y_C&=y_A+\beta L\sin(v)\\
w_C&=w_A+L\sin(v)
\end{aligned}
\]

逆向：

\[
\begin{aligned}
y_A&=y_C-\beta L\sin(v)\\
w_A&=w_C-L\sin(v)
\end{aligned}
\]

## 2.5 D — Z Drift

\[
z_D=z+w_C,\qquad x_D=x_B
\]

逆向：

\[
z=z_D-w_C
\]

## 2.6 RCS-02 完整正向映射

依序執行 A* → B → C* → D：

\[
\begin{aligned}
u&=x+\alpha z\\
y_A&=y+K\sin(u)\\
w_A&=w+\alpha K\sin(u)\\
x_B&=x+y_A\\
v&=z+\beta x_B\\
y_C&=y_A+\beta L\sin(v)\\
w_C&=w_A+L\sin(v)\\
z_D&=z+w_C
\end{aligned}
\]

\[
S'=(x_B,y_C,z_D,w_C)^T
\]

## 2.7 RCS-02 完整逆向映射

依序執行 D⁻¹ → C*⁻¹ → B⁻¹ → A*⁻¹：

\[
\begin{aligned}
z&=z_D-w_C\\
v&=z+\beta x_B\\
y_A&=y_C-\beta L\sin(v)\\
w_A&=w_C-L\sin(v)\\
x&=x_B-y_A\\
u&=x+\alpha z\\
y&=y_A-K\sin(u)\\
w&=w_A-\alpha K\sin(u)
\end{aligned}
\]

逆向中的 \(v\) 必須使用 D⁻¹ 還原的 \(z\)；\(u\) 必須使用 B⁻¹ 還原的 \(x\) 及 D⁻¹ 還原的 \(z\)。

## 2.8 辛性質

A* 與 C* 是由 scalar potential 產生的 momentum kick；B 與 D 是 canonical drift。每一個子映射對上述同一個 \(J\) 都是 symplectic，因此其複合亦為 symplectic：

\[
M^TJM=J
\]

**狀態：**公式由勢能梯度推導，kick 與 coordinate-selective drift 的 Jacobian block form 可解析證明辛性。Python 參考測試涵蓋往返與有限差分檢查；C++17 已有獨立 RCS-02 forward／inverse 實作與基本測試。RCS-02 仍是獨立版本，不會取代 RCS-01。大規模數值壓力與跨平台測試另列為延後研究包。

---

# EPISODE 03 — RCS-03: HISTORY, REPLAY & BRANCHING

## 3.1 目的

RCS-03 定義如何記錄系統演化，使每一步能夠重播、回溯、分支及檢查。它是系統架構，不是另一個新的四維映射公式。

## 3.2 Event 記錄

每一個演化事件至少應包含：

- `event_id`：唯一事件識別。
- `parent_event_id`：前一事件或父節點。
- `module_id`、`module_version`：使用的數學模組及版本。
- `parameter_snapshot`：該步完整參數值，不可只記錄旋鈕變動量。
- `direction`：RED 或 BLUE。
- `input_state`、`output_state`：可選的診斷快照；正式系統可採 checkpoint 降低儲存量。
- `numeric_profile`：精度、核心版本及必要的運算設定。

事件記錄應視為 immutable（不可變）。修正歷史應建立新事件或新 branch，不應悄悄改寫舊事件。

## 3.3 Branch 與 Cursor

- **Root**：一個 branch 的初始狀態。
- **Event log**：從 root 開始的不可變事件序列。
- **Cursor**：目前選取的歷史位置。
- **Fork**：從既有 cursor 建立新 branch。
- **Checkpoint**：某個事件位置的狀態快照。
- **Replay**：從 root 或最近 checkpoint 重新執行事件。

若從較早 cursor 修改參數，應 fork 出新 branch。原 branch 的未來事件必須保留。

## 3.4 確定性重播

在相同核心版本、模組版本、參數快照、初始狀態及數值設定下，重播應產生相同的參考結果。跨 CPU、編譯器、數學函式庫或硬體平台時，不應未經測試便承諾 bitwise identity；可改以明確的數值容差及版本相容規則定義一致性。

## 3.5 BLUE 與歷史

若每一步的參數不同，逆向必須依事件的反向順序使用對應參數。不能只拿目前旋鈕值反向整段歷史。

對事件序列：

\[
S_N=F_{\Theta_{N-1}}\circ\cdots\circ F_{\Theta_1}\circ F_{\Theta_0}(S_0)
\]

逆向為：

\[
S_0=F_{\Theta_0}^{-1}\circ F_{\Theta_1}^{-1}\circ\cdots\circ F_{\Theta_{N-1}}^{-1}(S_N)
\]

實際執行逆向運算時，先套用 \(F_{\Theta_{N-1}}^{-1}\)，最後套用 \(F_{\Theta_0}^{-1}\)。

**狀態：**C++ EventStore v2 已提供 event ID、parent event ID、root ID、module ID/version、完整參數快照、RED/BLUE、時間邊界、輸入／輸出狀態與 numeric profile。支援 immutable append、共享祖先 fork、branch cursor、replay 驗證及版本化序列化；MODULE-CHAIN 事件會保存模組順序、各模組版本與獨立參數快照，RED 正序執行、BLUE 逆序執行，並保留 v1 單模組格式匯入相容性。History cursor Undo/Redo 仍是另一套操作。尚未涵蓋加密認證、crash-safe filesystem writer、schema migration 與大型資料庫索引。

---

# EPISODE 04 — RCS-04: HYBRID MODULE COMPOSITION

## 4.1 目的

RCS-04 定義多個數學模組如何組合。每個模組應提供明確的正向映射、逆向映射、狀態維度、座標定義、參數結構及版本識別。

## 4.2 可逆模組的組合

假設兩個模組 \(F_1,F_2\) 都是同一狀態空間上的雙射：

\[
F_1:X\to X,\qquad F_2:X\to X
\]

則：

\[
F=F_2\circ F_1
\]

亦為雙射，而且：

\[
F^{-1}=F_1^{-1}\circ F_2^{-1}
\]

實際逆向執行順序是先 \(F_2^{-1}\)，再 \(F_1^{-1}\)。

## 4.3 不同守恆性質

- 若每個模組均為雙射，複合仍為雙射。
- 若每個模組都對同一個 canonical \(J\) 為 symplectic，複合仍為 symplectic。
- 若每個模組的 Jacobian determinant 絕對值為 1，複合保留體積。
- 若模組使用不同的辛矩陣、座標排序或狀態空間，不能直接宣稱整體仍對同一 \(J\) 為 symplectic；必須先定義相容轉換並重新證明。

## 4.4 維度規則

有限維實向量空間 \(\mathbb R^m\) 與 \(\mathbb R^n\) 在 \(m\ne n\) 時不存在雙射。因此不能把一個任意的可逆 \(\mathbb R^6\to\mathbb R^4\) 壓縮映射當作無損可逆轉換。

若模組需要不同維度，必須採取以下其中一種架構：

1. 將完整狀態擴展到共同的高維狀態空間，保留額外自由度。
2. 將模組定義為不同型別的系統，並明確說明轉換是否可逆及其資訊保留條件。
3. 對被消去的資訊另外保存足夠的 side information；此時完整系統狀態必須包含該資訊。

## 4.5 Module Contract

每個正式模組應提供：

- 唯一 `module_id` 與 `module_version`。
- 輸入／輸出狀態維度及座標順序。
- 正向與逆向函式。
- 參數 schema 與參數有效範圍。
- 是否為 bijective、volume-preserving、symplectic；每一項需分別證明或測試。
- 測試向量、容差與相容性聲明。

混合模組的事件記錄必須保存模組順序、版本、參數快照及座標慣例。

**狀態：**C++ ModuleContract／FunctionModule／ModuleChain 已支援動態維度向量、獨立參數向量、forward／inverse、逆序組合、維度與座標 schema 檢查，以及辛結構識別。RCS-01 與 RCS-02 已有具體 adapter。尚未提供動態 library loading、自動數學證明、schema migration 或跨維度資訊轉換；不同維度不得以截斷／補零冒充可逆。

---

# EPISODE 05 — RCS-05: SONIFICATION & CONTROL MAPPING

## 5.1 核心狀態與音樂參數分離

RCS-05 定義如何把數學狀態轉換成可供聲音引擎使用的控制參數。必須分開：

1. **Core State**：RCS-01／RCS-02 的數學狀態。
2. **Control Mapping**：將狀態轉換成音樂參數的函式。
3. **Sound Engine**：根據音樂參數產生音訊的模組。

例如頻率、振幅、pan、modulation index 都只是可替換的 prototype mapping，不是 PROTAGONIST 數學核心的定義。

## 5.2 Sigmoid 映射

將任意實數 \(z\) 映射至有界開區間：

\[
\sigma(z)=\frac{1}{1+e^{-z}}
\]

\[
p(z)=p_{\min}+(p_{\max}-p_{\min})\sigma(z)
\]

其值域是：

\[
p_{\min}<p<p_{\max}
\]

不包含端點。反函數：

\[
z=\ln\left(\frac{q}{1-q}\right),\qquad q=\frac{p-p_{\min}}{p_{\max}-p_{\min}}
\]

反函數只對 \(p_{\min}<p<p_{\max}\) 有限。端點不能直接交給 logit 反函數。

另一種常見映射：

\[
p=\tanh(z)
\]

其值域為 \((-1,1)\)，反函數 \(\operatorname{atanh}(p)\) 也只對內點有效。

**不可為了達到音樂參數端點而任意 clamp 核心狀態。** 若產品需要端點，應在控制映射層另外定義端點模式、飽和行為或非可逆輸出規則，並清楚標示其不屬於核心可逆映射。

## 5.3 範例 FM-like 振盪器

以下只是測試聲音引擎的最小範例，不是最終合成器規格。使用兩個獨立相位累加器：

\[
\phi_c[n+1]=\left(\phi_c[n]+2\pi\frac{f_c}{f_s}\right)\bmod 2\pi
\]

\[
\phi_m[n+1]=\left(\phi_m[n]+2\pi\frac{f_m}{f_s}\right)\bmod 2\pi
\]

\[
s[n]=A\sin\left(\phi_c[n]+I\sin(\phi_m[n])\right)
\]

其中：

- \(f_c\)：載波頻率。
- \(f_m\)：調變頻率。
- \(f_s\)：取樣率。
- \(I\)：調變指數。
- \(A\)：振幅。

這個公式提供明確的載波及調變相位，不應使用缺少獨立調變頻率的簡化相位項來冒充完整 FM 模型。

## 5.4 音訊輸出不是自動可逆

即使狀態到控制參數的映射可逆，也不代表整個聲音生成鏈可逆。下列操作可能遺失資訊：

- 多聲部混音與訊號相加。
- clipping／limiting。
- 量化與有損編碼。
- 非一對一的參數映射。
- 隨機調變而未保存 random seed／狀態。
- 未記錄的自動化、外部 MIDI 或即時輸入。

因此，PROTAGONIST 的核心可逆性應以數學狀態演化為準。若未來要讓聲音輸出也能重建，必須另行定義音訊層的可逆條件及完整輸入紀錄。

**狀態：**C++17 已提供 sigmoid/logit、tanh/atanh、四維 core-state 至音訊控制的雙向映射，以及具獨立相位累加器的確定性 FM reference oscillator。另有 sample-indexed AudioEventLog、ADSR、polyphonic voice allocation、PolyBLEP saw/square 與 4x oversampling + FIR decimation。映射端點及浮點飽和會明確拒絕逆算。這是產品化前的研究級聲音引擎；有限倍數 oversampling 不能保證所有 FM sideband 完全無 aliasing。完整 MIDI／automation protocol、lock-free real-time callback、preset UI 與 DAW 整合仍未實作。

---

# 6. 軟體架構與產品實作原則

## 6.1 分層架構

1. **Mathematical Core**：RCS-01、RCS-02 等純數學映射及逆映射。
2. **History Engine**：事件、參數快照、branch、cursor、checkpoint、replay。
3. **Module Layer**：模組介面、維度與座標契約、組合及版本管理。
4. **Control Mapping**：數學狀態轉換為音樂控制參數。
5. **Sound Engine**：振盪器、濾波器、調變、聲部管理等。
6. **Product Interface**：JUCE 插件 GUI／MIDI／DAW host，或 Reaktor Ensemble 介面。

數學核心不得依賴 GUI、DAW host 或 Reaktor 的執行狀態。

## 6.2 C++ 核心與時間參數引擎

正式 C++ 核心應採純函式或明確的 state object，避免隱藏的全域狀態。每個映射都應提供 forward、inverse、參數驗證及測試。數學核心與音訊 callback 之間應有清楚的執行緒與資料同步規則。

C++17 研究核心現已包含 RCS-01 與獨立 RCS-02、History／Checkpoint、TemporalEngine／ParameterTimeline、DeterministicScheduler、TemporalBranchGraph、RCS-03 EventStore v1、RCS-04 ModuleContract／ModuleChain 與 RCS-01／RCS-02 adapters，以及 RCS-05 雙向控制映射、sample-indexed AudioEventLog、ADSR、多聲部 voice allocation、PolyBLEP waveform 與 4x oversampling/FIR reference sound engine。跨語言共用向量目前只涵蓋 RCS-01 固定案例；其他研究層各有獨立 C++ 測試。

本 repository 提供 Python 參考程式、C++17 數學與架構研究核心，以及獨立的 JavaScript Visual Lab：RCS-01 Mathematical Lab 與 RCS-02／RCS-05 Research Lab。兩者不直接呼叫 C++；目前共用固定測試向量僅覆蓋 RCS-01。C++ 的 RCS-01 至 RCS-05 實作仍屬研究級 reference engine，不代表 JUCE、AU/VST3、DAW 或 Reaktor 產品整合。

---

# 7. 本次測試紀錄

測試環境：Python 3、標準 `unittest`、double-precision `float`。固定隨機種子以便重現。執行命令：

```bash
python -m unittest -v
```

Python 參考測試維持 **9 tests passed**；C++ 研究核心另由 GitHub Actions 執行獨立 CTest suite。最新整合結果與實際 commit 請以 `cpp/TEST_REPORT.txt` 及該文件所連結的 CI run 為準。數值研究包 2 仍延後，不因基本單元測試通過而視為完成。

| 測試項目 | 方法 | 通過標準 |
|---|---|---|
| RCS-01 round trip | 5,000 組隨機狀態，forward → inverse | 最大座標誤差小於 \(2\times10^{-12}\) |
| RCS-01 Jacobian | 有限差分計算 Jacobian determinant | 與 1 的差小於 \(2\times10^{-5}\) |
| RCS-02 round trip | 5,000 組隨機狀態，forward → inverse | 最大座標誤差小於 \(2\times10^{-12}\) |
| RCS-02 symplectic | canonical ordering 下有限差分檢查 \(M^TJM=J\) | 最大元素誤差小於 \(2\times10^{-5}\) |
| RCS-03 event store | C++ EventStore v1：append、RED/BLUE、branch fork／checkout、replay 與序列化 | 事件鏈、時間邊界與輸入／輸出狀態一致性通過；不代表加密資料庫或 crash-safe filesystem |
| RCS-04 composition | C++ ModuleContract／ModuleChain、RCS adapters、逆序組合及 canonical structure 相容性 | 維度／參數 schema 驗證及組合逆運算通過；不代表動態載入或任意跨維度轉換 |
| RCS-05 mapping | Sigmoid → Logit | 測試範圍內往返誤差符合測試精度 |
| RCS-05 endpoints | 對映端點交給 Logit | 正確拒絕，避免無限值 |
| RCS-05 oscillator | 兩個相同設定的振盪器各輸出 4,096 samples | 序列一致、數值有限、振幅不超出設定上限 |
| RCS-05 audio engine | AudioEventLog round-trip；polyphonic note／automation event render twice | 相同事件記錄產生相同 sample sequence；輸出有限；voice release 完成 |

### 7.1 測試結果的限制

- RCS-01 的數值 Jacobian 測試是有限差分近似；解析 determinant 推導仍是主要數學依據。
- RCS-02 的 Python 有限差分辛條件測試是數值檢查；辛性質另有由 canonical kick／symmetric drift 組成的解析依據。C++ 基礎測試目前檢查雙向往返及有限輸入。
- RCS-03 C++ EventStore 已完成 immutable event graph 的研究核心版本及文字序列化；不代表已完成加密認證、crash-safe filesystem writer、資料庫索引或 schema migration。
- RCS-04 C++ ModuleChain 目前只接受同維度可逆模組，並檢查已聲明的座標與辛結構相容性；不提供自動證明、動態載入或資訊遺失的跨維度轉換。
- RCS-05 測試包含映射內點往返、端點／有限精度飽和拒絕、確定性 FM reference oscillator、事件記錄重播與 polyphonic render；不代表產品級音質或所有參數下完全無混疊。
- 尚未執行 C++／JUCE、AU、VST3、Logic Pro、Reaktor 的產品整合測試。

---

# 8. 開發 Roadmap 與 Freeze 條件

## Phase 1 — Mathematical Core Freeze

- 凍結 RCS-01 公式及測試向量。
- RCS-02 已保持獨立定義與 C++ 實作，不取代 RCS-01。
- 建立跨語言測試向量，供 Python、C++、Visual Lab 及未來 Reaktor 實作共同使用。

## Phase 2 — C++ Reference Core

- 已建立 C++17 RCS-01／RCS-02 核心與 RCS-03／04／05 研究層。
- 基礎單元測試與錯誤輸入測試納入 CI。
- 大規模隨機、長序列、跨平台容差及效能研究歸入延後的數值研究包 2。

## Phase 3 — History, Temporal, Event & Module Engine

- 已完成 C++ History、cursor Undo/Redo、Replay、fork、checkpoint v1。
- 已完成雙向 TemporalEngine、ParameterTimeline v1、DeterministicScheduler、TemporalBranchGraph v1、任意時間導航及區間重算。
- 已完成 RCS-03 EventStore v1：event identity、parent ancestry、immutable append、RED/BLUE、branch checkout/fork、replay 驗證與序列化。
- 已完成 RCS-04 ModuleContract／ModuleChain 與 RCS-01／RCS-02 adapters。
- C++、Python、Visual Lab 共用版本化 RCS-01 固定向量。
- 跨平台長軌跡、效能與大規模儲存壓力測試歸入延後的數值研究包 2。

## Phase 4 — Sound Mapping Research Core

- 已完成 RCS-05 sigmoid/logit、tanh/atanh 雙向映射。
- 已完成確定性 FM reference oscillator 與相位狀態保存。
- Band-limited synthesis、FM sideband anti-aliasing、多聲部、MIDI、automation 與 real-time scheduling 不屬於目前 reference core；不宣稱已完成。

## Phase 5 — Dual Product Integration

- JUCE Synthesizer Plugin：AU／VST3、DAW host、MIDI、preset/state recall。
- Reaktor Ensemble：以相同測試向量驗證數學行為。
- 對照兩個產品的輸出狀態，確保核心行為一致。

## Freeze 條件

產品化前研究 freeze 需完成數學解析審查、RCS-03／04／05 架構契約、C++ 核心測試、固定案例跨語言一致性及文件一致性。數值研究包 2 另行慢速完成；產品整合測試則只在產品化階段進行。單純通過單元測試不足以宣稱數學性質或產品品質已全面成立。

---

# 9. 最終定義

**PROTAGONIST 是一套以可逆性為首要條件、可擴展為混合數學模組系統的演化引擎。**

RCS-01 定義原始可逆核心；RCS-02 提供獨立的 canonical symplectic 變體；RCS-03 規範演化歷史與分支，已有 C++ EventStore v1；RCS-04 規範可逆模組的組合條件，已有 C++ ModuleChain 與 RCS adapters；RCS-05 規範數學狀態通往聲音控制與聲音生成的邊界，已有可逆映射、FM reference oscillator 與 polyphonic audio research engine。它們仍是研究核心，不是產品級資料庫、動態模組平台或音訊引擎。

兩個最終產品——PROTAGONIST Synthesizer Plugin 與 PROTAGONIST Reaktor Ensemble——都必須遵守同一份數學核心規格，但不應把聲音引擎或介面誤認為數學核心本身。

**Reversibility First. Complexity Follows.**

---

## 附件清單

- `protagonist_reference.py`：RCS-01 至 RCS-05 的 Python 參考程式／示範；各 episode 的成熟度與測試範圍不同。
- `test_protagonist.py`：9 項自動測試。
- `cpp/TEST_REPORT.txt`：C++ 研究核心整合測試紀錄。
- `docs/MATHEMATICAL_DERIVATIONS.md`：RCS-01／RCS-02 解析推導。


# EPISODE 06 — OFFLINE EXTERNAL MODULATION ROUTING

Phase 06 defines how PROTAGONIST processes existing automation/control lanes from external sound systems during post-production. It does not define a real-time modulation source or change any RCS equation.

The C++ implementation is `cpp/include/protagonist/modulation_routing.hpp`. Its routing graph is a directed acyclic graph of source automation lanes and version-labelled processing nodes. It supports:
- **Serial:** a processed lane feeds the next node.
- **Parallel:** multiple nodes consume the same immutable source and create independent branch outputs.
- **Hybrid:** parallel branches feed a later node through an explicit merge operation.

Supported merge operators are Add, Multiply and Average. A merge is valid only when input lanes have the same target, interpolation mode, point count and exact tick positions. No implicit time resampling, alignment, normalization or branch collapse is permitted. Invalid dependencies, cycles, missing source lanes and non-finite results fail explicitly. Every render creates new output lanes and leaves source automation unchanged.

The current runtime is in-memory and offline. Processor callbacks are not serialized as executable code; persistent graph formats, trusted processor registries, MIDI SMF, audio codecs, DAW session adapters and JUCE/AU/VST3/Reaktor integration remain subsequent work. See `cpp/docs/PHASE06_OFFLINE_MODULATION_ROUTING.md` for the implementation contract.
