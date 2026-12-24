# C++ 3D Software Renderer (From Scratch)

OpenGL や DirectX などの外部グラフィックスライブラリを一切使用せず、C++ 標準ライブラリと Win32 API のみでゼロから構築したリアルタイム3Dソフトウェアレンダラ（ラスタライザ）です。

現代のGPUレンダリングパイプラインの内部構造、低レイヤーのメモリ管理、および**プロファイリングに基づくボトルネック特定とアルゴリズム最適化**を実践・検証するために開発しています。

<p align="center">
  <img src="assets/image.png" width="460" alt="Render Preview (Tangent Space Normal Mapping + Phong Shading)">
</p>

> **目次:** [動作デモ](#動作デモ-demo) / [実装済みの機能](#実装済みの機能-features) / [パフォーマンス改善ログ](#パフォーマンス改善ログ-profiling--optimization) / [モジュール構成](#モジュール構成-architecture) / [今後の改善予定](#今後の改善予定-roadmap) / [ビルド・操作方法](#ビルドと操作方法-build--controls) / [ライセンス・クレジット](#ライセンスクレジットai利用について-license--credits)

---

## 動作デモ (Demo)

https://github.com/user-attachments/assets/b9339606-a52f-420e-829c-ebf7214cbeae

---

## 実装済みの機能 (Features)

### 1. 3Dレンダリングパイプライン
- **座標変換・投影:** モデル／ビュー（`lookat`）変換、斉次座標による透視投影、および `1/w` 透視投影補正
- **カリング & ラスタライズ:**
  - 外積を用いたバックフェースカリング（裏面ポリゴンの早期棄却）
  - バウンディングボックス最適化と重心座標系（Barycentric Coordinates）による三角形塗りつぶし
  - 深度バッファ（Z-Buffer）による隠面消去
- **シェーディング & マッピング:**
  - Gouraud / Phong シェーディングモデル（拡散反射・鏡面反射ハイライト）
  - ディフューズテクスチャマッピング
  - **接空間法線マッピング（Tangent Space Normal Mapping）** による微細な凹凸表現
  - マルチモデル描画（頭部メッシュ ＋ 眼球インナーメッシュの統合描画）

### 2. リアルタイム表示 & インタラクティブ操作
- **Win32 API 直接転送:** `StretchDIBits` を用い、1次元バイト配列（BGRA 32bit）のフレームバッファをウィンドウへリアルタイム転送（`1000 × 1000 px`）
- **カメラコントロール:** マウスドラッグによる球面座標カメラ回転（Yaw / Pitch）およびマウスホイールによるズーム操作

### 3. 自作フレームプロファイラ & 自動ベンチマーク
- **ステージ別区間計測:** `std::chrono::high_resolution_clock` を用いて 1フレーム内の処理を **`Clear`（バッファ初期化）・`Render`（3D描画計算）・`Present`（ウィンドウ転送）** に分離計測し、タイトルバーへリアルタイム表示
- **200フレーム自動ベンチマーク（`B` キー起動）:** 測定条件を統一するため、`WarmUp`（15F）→ `Static`（静止視点 200F）→ `Orbit`（自動1周回転 200F）のステートマシンで計測し、**平均処理時間（Avg）** と **ワースト1%（P99）** を自動算出

---

## パフォーマンス改善ログ (Profiling & Optimization)

プロファイラによる定量計測とホットスポット分析をもとに、描画品質を一切劣化させずに段階的な高速化を実施しました。

### 計測環境・条件
- **ビルド構成:** Release (`x64-Release` / MSVC `/O2`)
- **解像度:** `1000 × 1000 px`
- **描画負荷:** `african_head.obj` + `african_head_eye_inner.obj`（接空間法線マッピング・Phongシェーディング有効）
- **計測方法:** 電源プラン「高パフォーマンス」固定下での 200フレーム自動計測（事前ウォームアップ 15フレーム除外）

### 改善結果サマリ（累積最適化ログ）

※ 各最適化は前段階のコードに累積適用して計測しています。改善率は `Render Avg` 基準です。

| 日付 / 実施した改善 | 条件 | Render Avg (ms) | Render P99 (ms) | FPS | 前段階比 (Δms / %) | 累計 (Baseline比) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Baseline** (11/26)<br>Release 初期実装 | Static<br>Orbit | 99.14<br>97.24 | 114.22<br>112.63 | 10.02<br>10.21 | -<br>- | -<br>- |
| **Step 1** (11/29)<br>TBN基底の事前計算 ＆<br>グラム・シュミット直交化 | Static<br>Orbit | **75.90**<br>**74.36** | **80.26**<br>**82.09** | **13.00**<br>**13.27** | **-23.24 ms (-23.4%)**<br>**-22.88 ms (-23.5%)** | **-23.4%**<br>**-23.5%** |
| **Step 2** (12/01)<br>`1/w` 逆数計算のループ外出し | Static<br>Orbit | **71.82**<br>**70.33** | **80.33**<br>**89.54** | **13.73**<br>**14.02** | **-4.08 ms (-5.4%)**<br>**-4.03 ms (-5.4%)** | **-27.6%**<br>**-27.7%** |
| **Step 3** (12/01)<br>ラスタライズ走査順（`x`/`y`）の入替 | Static<br>Orbit | **72.59**<br>**70.53** | **82.98**<br>**78.30** | **13.58**<br>**13.97** | +0.77 ms (+1.1%)<br>+0.20 ms (+0.3%) | **-26.8%**<br>**-27.5%** |

*(※ Debugビルドの `694.15 ms / 1.44 FPS` からは、Release最適化とアルゴリズム改善を通じて約 **9.5倍** 高速化)*

<details>
<summary>各段階のコンソール実測ログ（200フレーム自動計測の生データ）</summary>

※ 各条件の1行目が200フレーム平均（Avg）、2行目がワースト1%（P99）の出力です。

```text
=== 11/26 Baseline (Release 初期実装) ===
[Static] Clear :0.329965ms | Render 99.144249ms | Present 0.369967ms | Total 99.844181ms / (10.015606)
[Static] Clear :0.325500ms | Render 114.223500ms | Present 0.380100ms
[Orbit]  Clear :0.330251ms | Render 97.238775ms | Present 0.377147ms | Total 97.946174ms / (10.209689)
[Orbit]  Clear :0.330100ms | Render 112.626900ms | Present 0.374600ms

=== 11/29 Step 1 (TBN基底の事前計算 ＆ グラム・シュミット直交化) ===
[Static] Clear :0.645476ms | Render 75.900791ms | Present 0.354512ms | Total 76.900780ms / (13.003769)
[Static] Clear :0.649500ms | Render 80.255900ms | Present 0.350300ms
[Orbit]  Clear :0.658506ms | Render 74.358810ms | Present 0.353195ms | Total 75.370512ms / (13.267788)
[Orbit]  Clear :0.752300ms | Render 82.091900ms | Present 0.343900ms

=== 12/01 Step 2 (1/w 逆数計算のループ外出し) ===
[Static] Clear :0.673561ms | Render 71.817797ms | Present 0.351819ms | Total 72.843177ms / (13.728122)
[Static] Clear :0.650000ms | Render 80.326900ms | Present 0.377000ms
[Orbit]  Clear :0.670590ms | Render 70.327277ms | Present 0.352309ms | Total 71.350176ms / (14.015382)
[Orbit]  Clear :0.652300ms | Render 89.542300ms | Present 0.342200ms

=== 12/01 Step 3 (ラスタライズ走査順 x/y の入れ替え) ===
[Static] Clear :0.674093ms | Render 72.585222ms | Present 0.352981ms | Total 73.612297ms / (13.584687)
[Static] Clear :0.637200ms | Render 82.975100ms | Present 0.345600ms
[Orbit]  Clear :0.681686ms | Render 70.527591ms | Present 0.355911ms | Total 71.565189ms / (13.973274)
[Orbit]  Clear :0.688500ms | Render 78.299700ms | Present 0.345900ms
```

</details>

### 実施した最適化の技術詳細と考察

#### 1. ボトルネックの特定
3区間プロファイラにより 1フレームの **約 99%（99.14 ms）が `Render` に集中** していることを特定。さらに Visual Studio CPUプロファイラで内部を解析した結果、ピクセルシェーダー（`ShadingPixel`）内で **1ピクセルごとに $3 \times 3$ 行列の逆行列 `A.invert()` を解いている処理** と、透視投影補正・正規化演算が支配的なボトルネックであることを突き止めました。

<br>

#### 2. Step 1: TBN基底計算のプリコンピュート化と直交基底の簡略化（単体 -23.4%）
接空間法線マッピングの TBN基底（ $`\mathbf{T}, \mathbf{B}, \mathbf{N}`$ ）の算出を、**「三角形ごとに1回の事前計算」** と **「ピクセルごとの直交化」** に分離し、 $`3 \times 3`$ 逆行列演算を完全に撤廃しました。これにより、**Static で -23.4%（99.14 ms → 75.90 ms）、Orbit で -23.5%（97.24 ms → 74.36 ms）** の短縮と、P99 スパイクの大幅低減（114.22 ms → 80.26 ms）を達成しました。

*(※ `Clear` 時間が 0.33 ms → 0.65 ms へ増加したのは、ビルド警告解消の過程で `zbuffer` の型を `float` から `double` に合わせたためであり、今後の `float` 統一フェーズで解消予定です。)*

<details>
<summary>TBN基底の事前計算・直交化の数式詳細</summary>

**三角形単位の事前計算（ピクセルループ外）**  
カメラ空間の2辺 $`\mathbf{e}_1, \mathbf{e}_2`$ と UV差分 $`(\Delta u_1, \Delta v_1), (\Delta u_2, \Delta v_2)`$ から、法線に依存しない基準接線 $`\mathbf{T}_{\text{flat}}`$ を三角形につき1回だけ算出（UV縮退時のゼロ割りフォールバック付き）：

$`\displaystyle D = \Delta u_1 \Delta v_2 - \Delta u_2 \Delta v_1, \qquad \mathbf{T}_{\text{flat}} = \text{normalized}\left(\frac{\Delta v_2 \mathbf{e}_1 - \Delta v_1 \mathbf{e}_2}{D}\right)`$

**ピクセル単位のグラム・シュミット直交化 & 外積**  
補間法線 $`\mathbf{np}`$ と直交する接線 $`\mathbf{T}`$ をグラム・シュミットの直交化で求め、従接線 $`\mathbf{B}`$ は互いに直交する単位ベクトル同士の外積で算出（長さ $`1 \times 1 \times \sin 90^\circ = 1`$ のため `sqrt` / 正規化を削減）：

$`\displaystyle \mathbf{T} = \text{normalized}\Big(\mathbf{T}_{\text{flat}} - (\mathbf{T}_{\text{flat}} \cdot \mathbf{np})\mathbf{np}\Big), \qquad \mathbf{B} = \mathbf{np} \times \mathbf{T}`$

</details>

<br>

#### 3. Step 2: 透視投影補正用逆数 `1 / w` のループ外出し（単体 -5.4% / 累計 -27.6%）
ピクセルループ内で毎ピクセル実行していた 3頂点分の浮動小数点除算（`1.0 / v[i].w`）を三角形単位（ループ外）の事前計算へ移動。**Static で -4.08 ms（-5.4%）、Orbit で -4.03 ms（-5.4%）** の追加短縮を確認し、累計で約 **27.6〜27.7%** の削減を達成しました。

<br>

#### 4. Step 3: ラスタライズ走査順（`x`/`y`）入れ替えの検証
フレームバッファの行優先メモリレイアウトに合わせて走査順を外側 `y`・内側 `x` へ変更しましたが、平均描画時間はほぼ誤差〜微増（Static +0.77 ms / Orbit +0.20 ms）にとどまりました（一方、Orbit の P99 は 89.54 ms → 78.30 ms に低下）。  
この結果から、**現時点ではメモリ帯域・キャッシュミスよりも `ShadingPixel` 内のCPU演算負荷（正規化や `std::pow` 等）が支配的（Compute-bound）である**ことが定量的に確認できたため、次段階では演算削減と `float` 統一を優先する方針としました。

---

## モジュール構成 (Architecture)

機能拡張とプロファイリング検証を容易にするため、OS依存部・計測部・描画部を責務ごとに分離し、`std::unique_ptr` による安全なリソース管理とビルド警告ゼロ化（自作ファイル）を行っています。

```text
cpp-software-renderer/
 ├── CMakeLists.txt            # ビルド設定（C++17 / MSVC /utf-8）
 ├── README.md                 # プロジェクトドキュメント・ベンチマーク記録
 ├── LICENSE                   # MIT License（自作実装部分）
 ├── THIRD_PARTY_LICENSES.md   # Zlib/PNG License（ssloy/tinyrenderer 引用部分）
 ├── assets/                   # README掲載用スクリーンショット等
 ├── obj/                      # 3Dモデル・テクスチャアセット（african_head）
 ├── main.cpp                  # エントリーポイント・メインループ・カメラ制御
 ├── windowseries.h/.cpp       # Win32 API 隔離（ウィンドウ生成・入力取得・StretchDIBits転送）
 ├── profiler.h/.cpp           # フレーム時間計測・自動ベンチマークステートマシン・統計出力
 ├── renderer.h/.cpp           # 描画パイプライン（MVP変換・カリング・ラスタライズ・ShadingPixel）
 ├── model.h/.cpp              # OBJモデルおよびテクスチャ画像管理（引用）
 ├── tgaimage.h/.cpp           # TGAフォーマット入出力・ピクセルバッファ（引用）
 └── geometry.h                # ベクトル・行列演算ユーティリティ（引用）
```

---

## 今後の改善予定 (Roadmap)

60 FPS（`16.6 ms` 以下）の安定達成とデバッグ・プロファイリング機能の拡充に向けて、以下の改善を順次実装予定です。

- [ ] **シェーディング演算のさらなる軽量化:** `uv * invw` の三角形単位プリコンピュート、`normalized()` 呼び出しの削減、`std::pow(..., 32)` の乗算展開
- [ ] **データ型の `float` 統一:** 演算および `zbuffer` の `double` → `float` 統一によるメモリ帯域・`Clear` 時間の削減
- [ ] **デバッグビュー & オーバードロー可視化:** キー切り替えによるワイヤーフレーム・法線／深度可視化・重ね塗り回数ヒートマップ表示、および Front-to-Back ソートによる Early-Z 最適化
- [ ] **タイル分割マルチスレッド並列化:** 画面のタイル分割と並列ラスタライズ

---

## ビルドと操作方法 (Build & Controls)

### 動作環境・ビルド手順
- **環境:** Windows 10 / 11 (x64) / C++17 / Visual Studio 2026 (MSVC) / CMake 3.10+

```bash
git clone [https://github.com/T1lolwin/cpp-software-renderer.git](https://github.com/T1lolwin/cpp-software-renderer.git)
cd cpp-software-renderer
cmake -B build
cmake --build build --config Release
```

※ 実行時はカレントディレクトリから親階層を辿って `obj/` フォルダを自動解決するため、ビルド出力先からそのまま実行可能です。コマンドライン引数で別の `.obj` パスを指定することもできます。

### 操作方法

| 操作 | 機能 |
| :--- | :--- |
| **左ドラッグ** | カメラ回転（Yaw / Pitch・球面座標 Orbit） |
| **マウスホイール** | ズームイン / ズームアウト |
| **`B` キー** | 200フレーム自動ベンチマーク開始（WarmUp 15F → Static 200F → Orbit 200F、完了後にコンソールへ統計を出力） |

---

## ライセンス・クレジット・AI利用について (License & Credits)

### ライセンス
- **自作実装部分（MIT License）:** `main.cpp`, `renderer.h/.cpp`, `profiler.h/.cpp`, `windowseries.h/.cpp`, `CMakeLists.txt` — 詳細は [`LICENSE`](./LICENSE) を参照。
- **サードパーティコード・アセット（Zlib/PNG License）:** `tgaimage.h/.cpp`, `model.h/.cpp`, `geometry.h`, `obj/african_head/*` は Dmitry V. Sokolov 氏の `ssloy/tinyrenderer` より利用しています — 詳細は [`THIRD_PARTY_LICENSES.md`](./THIRD_PARTY_LICENSES.md) を参照。

### ベース教材・参考文献
本プロジェクトの理論学習およびレンダリングパイプライン設計は以下をベースとし、リアルタイムウィンドウ転送・プロファイラ・ラスタライズ・座標変換・接空間法線マッピング・各種最適化を自力で実装しています。
- **tinyrenderer** by Dmitry V. Sokolov (`ssloy/tinyrenderer`) — [GitHub](https://github.com/ssloy/tinyrenderer) / [Course Notes](https://haqr.eu/tinyrenderer/)
- **Scratchapixel** — [Website](https://www.scratchapixel.com/)

### 生成AIの利用について (AI Usage Disclosure)
- **使用ツール:** Google Gemini
- **利用範囲:** 3Dグラフィックスの数理（透視投影補正・接空間TBN基底の直交化等）やプロファイリング設計の壁打ち、C++17 / Win32 API 仕様の確認およびデバッグ時の原因特定の参考として使用しています。コアとなるレンダリングパイプライン、プロファイラ、最適化アルゴリズムの設計・実装はすべて自力で行っています。
