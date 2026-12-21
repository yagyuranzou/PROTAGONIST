# PROTAGONIST

**Reversible Hybrid Mathematics — Master Specification & Reference Test Suite**

![PROTAGONIST compact interface preview](assets/protagonist-interface.png)

The concept interface is intentionally compact: approximately 100 × 100 mm (square), with only one rotary control and one direction toggle. [Open the standalone interface prototype](visual-lab/protagonist-ui.html).

本 repository 保存 PROTAGONIST 的數學規格、Python 參考程式、Visual Lab，以及 C++17 研究核心：RCS-01／RCS-02、雙向時間與歷史系統、RCS-03 EventStore、RCS-04 通用可逆模組組合、RCS-05 控制映射與多聲部聲音研究引擎。產品化之前的數值驗證、後製資料模型及離線調變路由已有第一版實作與測試。

## 文件
- [PROTAGONIST 專案簡介（股東與團隊閱讀版）](docs/PROTAGONIST_OVERVIEW_FOR_TEAM.md)
- [完整數學與系統規格（EPISODE 01–05）](docs/PROTAGONIST_MASTER_SPEC.md)
- [核心邏輯審查與架構路線圖](docs/CORE_LOGIC_AUDIT_AND_ROADMAP.md)
- [時間方向與參數時間線模型](docs/TEMPORAL_DIRECTION_MODEL.md)
- [數學解析推導（RCS-01／RCS-02）](docs/MATHEMATICAL_DERIVATIONS.md)
- [測試報告](cpp/TEST_REPORT.txt)
- [RCS-02 辛映射解析證明](cpp/docs/RCS02_CANONICAL_PROOF.md)
- [RCS-03 Event Store](cpp/docs/RCS03_EVENT_STORE.md)
- [RCS-04 Module Contract](cpp/docs/RCS04_MODULE_CONTRACT.md)
- [RCS-05 Sonification](cpp/docs/RCS05_SONIFICATION.md)
- [RCS-05 Polyphonic Audio Engine](cpp/docs/RCS05_AUDIO_ENGINE.md)
- [Phase 03 Numerical Validation](cpp/docs/PHASE03_NUMERICAL_VALIDATION.md)
- [Phase 05 Post-Production Architecture](cpp/docs/PHASE05_POST_PRODUCTION_ARCHITECTURE.md)
- [Phase 06 Offline Modulation Routing](cpp/docs/PHASE06_OFFLINE_MODULATION_ROUTING.md)
- [Phase 07 Dual / Multi-Domain Time Model](docs/PHASE07_MULTI_DOMAIN_TIME_MODEL.md)
- [Phase 07 Time Model Implementation](cpp/docs/PHASE07_TIME_IMPLEMENTATION.md)
- [MIDI SMF PPQ reader / writer](cpp/include/protagonist/midi_smf.hpp)
- [Generic native Automation time adapter](cpp/include/protagonist/multi_domain_adapters.hpp)

## Reference implementation
進入 reference 資料夾後執行：python -m unittest -v

目前記錄：9 項自動測試通過。此結果只代表 Python 參考實作測試；不代表 JUCE、AU、VST3、Logic Pro 或 Reaktor 已完成整合驗證。

## 原則
**Reversibility First. Complexity Follows.**

RCS-01 是原始可逆核心；RCS-02 是獨立的 canonical symplectic 變體，不得與 RCS-01 混為同一公式。


## C++17 Mathematical Research Core

The first dependency-free C++17 implementation of the original RCS-01 core and its independent test suite is available in [`cpp/`](cpp/README.md).

- [C++ core and build instructions](cpp/README.md)
- [Source audit](cpp/docs/SOURCE_AUDIT_2026-12-21.md)
- [C++ test report](cpp/TEST_REPORT.txt)

The C++17 research core now includes independent RCS-01 and RCS-02 maps, temporal/history infrastructure, an immutable event store, generic reversible module contracts and composition, concrete RCS adapters, and a reversible state-to-control mapping with a deterministic event-driven polyphonic FM research engine. This is not product integration. The declared Phase 03 numerical acceptance profiles are implemented and cross-platform CI-tested. Broader parameter-domain, ULP, long-horizon tangent-growth and performance research remains open. JUCE, DAW, AU/VST3, and Reaktor integration are intentionally postponed.


## C++17 engine

- [C++ core and build instructions](cpp/README.md)
- [RCS-01 checkpoint format and validation](cpp/docs/CHECKPOINT_FORMAT.md)
- [Advanced temporal persistence and conformance formats](cpp/docs/TEMPORAL_ADVANCED_FORMAT.md)
- [Bidirectional temporal and parameter timeline specification](docs/TEMPORAL_DIRECTION_MODEL.md)
- [Standalone Visual Lab — RCS-01](https://yagyuranzou.github.io/PROTAGONIST/)\n- [Research Lab — RCS-02 / RCS-05](https://yagyuranzou.github.io/PROTAGONIST/research.html)
- [Shared RCS-01 conformance runner](https://yagyuranzou.github.io/PROTAGONIST/conformance.html)

The Visual Lab and canonical shared conformance vectors are deployed from `visual-lab/` through GitHub Actions. Its checkpoint JSON is a browser-session format and is intentionally distinct from the C++ History Engine checkpoint.


## Pre-product phases 03 and 05

Phase 03 adds deterministic numerical research profiles for RCS-01/RCS-02. Phase 05 defines and tests the offline post-production timeline contract (audio asset/region metadata, automation, MIDI events and non-destructive generated automation). These additions do not implement DAW adapters, audio codecs, real-time modulation or plugin products; see the two phase documents for exact acceptance boundaries.


## Pre-product Phases 03 / 05 / 06

- Phase 03: deterministic numerical validation profiles for RCS-01/RCS-02, including finite-difference structure diagnostics, parameter sensitivity comparisons, 2,048-step changing-parameter reverse traversals and scale profiles.
- Phase 05: offline post-production timeline contract for assets, regions, automation, MIDI events and non-destructive generated artifacts.
- Phase 06: in-memory offline serial / parallel / hybrid automation routing graph with explicit merge semantics and deterministic validation. It is not a live modulation bus and does not yet provide DAW file adapters.
