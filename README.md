# PROTAGONIST

**Reversible Hybrid Mathematics — Master Specification & Reference Test Suite**

本 repository 保存 PROTAGONIST 的數學規格母文件、RCS-01 至 RCS-05 Python 參考實作，以及可重現的自動測試。

## 文件
- [PROTAGONIST 專案簡介（股東與團隊閱讀版）](docs/PROTAGONIST_OVERVIEW_FOR_TEAM.md)
- [完整數學與系統規格（EPISODE 01–05）](docs/PROTAGONIST_MASTER_SPEC.md)
- [核心邏輯審查與架構路線圖](docs/CORE_LOGIC_AUDIT_AND_ROADMAP.md)
- [時間方向模型：正向與逆向運算](docs/TEMPORAL_DIRECTION_MODEL.md)
- [測試報告](reference/TEST_REPORT.txt)

## Reference implementation
進入 reference 資料夾後執行：python -m unittest -v

目前記錄：9 項自動測試通過。此結果只代表 Python 參考實作測試；不代表 JUCE、AU、VST3、Logic Pro 或 Reaktor 已完成整合驗證。

## 原則
**Reversibility First. Complexity Follows.**

RCS-01 是原始可逆核心；RCS-02 是獨立的 canonical symplectic 變體，不得與 RCS-01 混為同一公式。


## C++17 Mathematical Core (Phase 1–3)

The first dependency-free C++17 implementation of the original RCS-01 core and its independent test suite is available in [`cpp/`](cpp/README.md).

- [C++ core and build instructions](cpp/README.md)
- [Source audit](cpp/docs/SOURCE_AUDIT_2026-12-21.md)
- [C++ test report](cpp/TEST_REPORT.txt)

This increment covers RCS-01 only. RCS-02 through RCS-05 remain separate reference-spec layers; JUCE, DAW, AU/VST3, and Reaktor integration are intentionally postponed.


## C++17 engine

- [C++ core and build instructions](cpp/README.md)
- [RCS-01 checkpoint format and validation](cpp/docs/CHECKPOINT_FORMAT.md)
- [Standalone Visual Lab](https://yagyuranzou.github.io/PROTAGONIST/)

The Visual Lab is deployed from `visual-lab/` through GitHub Actions. Its checkpoint JSON is a browser-session format and is intentionally distinct from the C++ History Engine checkpoint.
