# C++ 3D Software Renderer (From Scratch)

OpenGL や DirectX などの外部グラフィックスライブラリを一切使用せず、C++ 標準ライブラリと Win32 API のみでゼロから構築したリアルタイム3Dソフトウェアレンダラ（ラスタライザ）です。

現代のGPUレンダリングパイプラインの内部構造、低レイヤーのメモリ管理、および**プロファイリングに基づくボトルネック特定とアルゴリズム最適化**を実践・検証するために開発しています。

---

## 実行画面・ベンチマーク計測デモ (Demo & Benchmark)

> ※ スクリーンショットや計測動画（MP4 / GIF）を撮影後、以下のパス／URLを差し替えて掲載します。

### レンダリング結果（接空間法線マッピング ＋ Phongシェーディング）
![Render Preview](assets/screenshot.png)

### 自動ベンチマーク計測の様子（Static 200F → Orbit 200F）
<!-- GitHubのREADME編集画面に .mp4 をドラッグ＆ドロップすると自動で埋め込みURLが発行されます -->
https://github.com/user-attachments/assets/your-benchmark-video-id

---

## 参考元・ベース教材 (Credits & Sources)

本プロジェクトのレンダリングパイプライン設計および理論学習は、以下のオープンソース教材・ドキュメントをベースとしています：

* **tinyrenderer** by Dmitry V. Sokolov (`ssloy/tinyrenderer`) — [GitHub](https://github.com/ssloy/tinyrenderer) / [Course Notes](https://haqr.eu/tinyrenderer/)
* **Scratchapixel** — [Website](https://www.scratchapixel.com/)

※ 補助ファイル（`tgaimage.h/.cpp`, `model.h/.cpp`, `geometry.h`）およびテスト用3Dモデル（`obj/african_head/*`）は `ssloy/tinyrenderer`（Zlib/PNG License）のものを利用し、リアルタイムウィンドウ転送・プロファイラ・ラスタライズ・座標変換・接空間法線マッピング・各種最適化は理論をもとに自力で実装しています。

---

## 現在実装済みの機能 (Current Features)

### 1. 3Dレンダリングパイプライン
* **座標変換・投影:** モデル／ビュー（`lookat`）変換、斉次座標による透視投影、および `1/w` 透視投影補正
* **カリング & ラスタライズ:**
  * 外積を用いたバックフェースカリング（裏面ポリゴンの早期棄却）
  * バウンディングボックス最適化と重心座標系（Barycentric Coordinates）による三角形塗りつぶし
  * 深度バッファ（Z-Buffer）による隠面消去
* **シェーディング & マッピング:**
  * Gouraud / Phong シェーディングモデル（拡散反射・鏡面反射ハイライト）
  * ディフューズテクスチャマッピング
  * **接空間法線マッピング（Tangent Space Normal Mapping）** による微細な凹凸表現
  * マルチモデル描画（頭部メッシュ ＋ 眼球インナーメッシュの統合描画）

### 2. リアルタイム表示 & インタラクティブ操作
* **Win32 API 直接転送:** `StretchDIBits` を用い、1次元バイト配列（BGRA 32bit）のフレームバッファをウィンドウへリアルタイム転送（`1000 × 1000 px`）
* **カメラコントロール:** マウスドラッグによる球面座標カメラ回転（Yaw / Pitch）およびマウスホイールによるズーム操作

### 3. 自作フレームプロファイラ & 自動ベンチマーク
* **ステージ別区間計測:** `std::chrono::high_resolution_clock` を用いて 1フレーム内の処理を **`Clear`（バッファ初期化）・`Render`（3D描画計算）・`Present`（ウィンドウ転送）** に分離計測し、タイトルバーへリアルタイム表示
* **200フレーム自動ベンチマーク（`B` キー起動）:** 測定条件を統一するため、`WarmUp`（15F）→ `Static`（静止視点 200F）→ `Orbit`（自動1周回転 200F）のステートマシンで計測し、**平均処理時間（Avg）** と **ワースト1%（P99）** を自動算出

---

## パフォーマンス改善ログ (Profiling & Optimization)

プロファイラによる定量計測とホットスポット分析をもとに、描画品質を一切劣化させずに段階的な高速化を実施しました。

### 計測環境・条件
* **ビルド構成:** Release (`x64-Release` / MSVC `/O2`)
* **解像度:** `1000 × 1000 px`
* **描画負荷:** `african_head.obj` + `african_head_eye_inner.obj`（接空間法線マッピング・Phongシェーディング有効）
* **計測方法:** 電源プラン「高パフォーマンス」固定下での 200フレーム自動計測（事前ウォームアップ 15フレーム除外）

### 改善結果サマリ（Before / After）

| 段階 / 実施した改善 | 条件 | Render Avg (ms) | Render P99 (ms) | FPS | ベースライン比改善率 |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Baseline**（Release 初期実装） | Static<br>Orbit | 99.14<br>97.24 | 114.22<br>112.63 | 10.02<br>10.21 | -<br>- |
| **Step 1: TBN基底の事前計算 ＆<br>グラム・シュミット直交化** | Static<br>Orbit | **75.90**<br>**74.36** | **80.26**<br>**82.09** | **13.00**<br>**13.27** | **23.4% 短縮**<br>**23.5% 短縮** |
| **Step 2: `1/w` 除算のループ外出し ＆<br>メモリアクセス走査順の最適化** | Static<br>Orbit | **71.8 〜 72.6**<br>**70.3 〜 70.5** | -<br>- | **13.8 〜 13.9**<br>**14.2** | **約 26.8 〜 27.6% 短縮**<br>**約 27.5 〜 27.7% 短縮** |

*(※ Debugビルド（最適化なし）の約 `694.15 ms / 1.44 FPS` からは、リリース最適化とアルゴリズム改善を通じて約 **9.6倍** 高速化)*

---

### 実施した最適化の技術詳細

#### 1. ボトルネックの特定
3区間プロファイラにより 1フレームの **約 99%（99.14 ms）が `Render` に集中** していることを特定。さらにサンプリングプロファイラで内部を解析した結果、ピクセルシェーダー（`ShadingPixel`）内で **1ピクセルごとに $3 \times 3$ 行列の逆行列 `A.invert()` を解いている処理（単体で約 16.9%）** と、透視投影補正・正規化演算が支配的なボトルネックであることを突き止めました。

#### 2. TBN基底計算のプリコンピュート化と直交基底の簡略化（約 23.4% 改善）
接空間法線マッピングの TBN基底（$\mathbf{T}, \mathbf{B}, \mathbf{N}$）の算出を、**「三角形ごとに1回の事前計算」** と **「ピクセルごとの直交化」** に分離し、$3 \times 3$ 逆行列演算を完全に撤廃しました。

* **三角形単位の事前計算（ピクセルループ外）:**
  カメラ空間の2辺 $\mathbf{e}_1, \mathbf{e}_2$ と UV差分 $(\Delta u_1, \Delta v_1), (\Delta u_2, \Delta v_2)$ から、法線に依存しない基準接線 $\mathbf{T}_{\text{flat}}$ を三角形につき1回だけ算出（UV縮退時のゼロ割りフォールバック付き）：
  $$D = \Delta u_1 \Delta v_2 - \Delta u_2 \Delta v_1, \qquad \mathbf{T}_{\text{flat}} = \text{normalized}\!\left(\frac{\Delta v_2 \mathbf{e}_1 - \Delta v_1 \mathbf{e}_2}{D}\right)$$
* **ピクセル単位のグラム・シュミット直交化 ＆ 外積:**
  補間法線 $\mathbf{np}$ と直交する接線 $\mathbf{T}$ をグラム・シュミットの直交化で求め、従接線 $\mathbf{B}$ は互いに直交する単位ベクトル同士の外積で算出（長さ $1 \times 1 \times \sin 90^\circ = 1$ のため `sqrt` / 正規化を削減）：
  $$\mathbf{T} = \text{normalized}\Big(\mathbf{T}_{\text{flat}} - (\mathbf{T}_{\text{flat}} \cdot \mathbf{np})\,\mathbf{np}\Big), \qquad \mathbf{B} = \mathbf{np} \times \mathbf{T}$$

これにより、**Static で 23.4%（99.14 ms → 75.90 ms）、Orbit で 23.5%（97.24 ms → 74.36 ms）** の描画時間短縮と、P99 スパイクの大幅低減（114.22 ms → 80.26 ms）を達成しました。

#### 3. 不変除算のループ外出し ＆ キャッシュ局所性の改善（累計 約 27% 改善）
* **透視投影補正用逆数 `1 / w` の事前計算:** ピクセルループ内で毎ピクセル実行していた 3頂点分の浮動小数点除算（`1.0 / v[i].w`）を三角形単位（ループ外）へ移動。
* **走査ループ順の整理:** フレームバッファのメモリレイアウト（行優先・横方向連続配置）に合わせ、ラスタライズ走査を外側 `y`・内側 `x` 順へ統一。

---

## モジュール構成 (Architecture)

機能拡張とプロファイリング検証を容易にするため、OS依存部・計測部・描画部を責務ごとに分離し、`std::unique_ptr` による安全なリソース管理とビルド警告ゼロ化（自作ファイル）を行っています。

```text
tinyrenderer/
 ├── CMakeLists.txt        # ビルド設定（C++17 / MSVC /utf-8）
 ├── README.md             # プロジェクトドキュメント・ベンチマーク記録
 ├── assets/               # README掲載用スクリーンショット等
 ├── obj/                  # 3Dモデル・テクスチャアセット（african_head）
 ├── main.cpp              # エントリーポイント・メインループ・カメラ制御
 ├── windowseries.h/.cpp   # Win32 API 隔離（ウィンドウ生成・入力取得・StretchDIBits転送）
 ├── profiler.h/.cpp       # フレーム時間計測・自動ベンチマークステートマシン・統計出力
 ├── renderer.h/.cpp       # 描画パイプライン（MVP変換・カリング・ラスタライズ・ShadingPixel）
 ├── model.h/.cpp          # OBJモデルおよびテクスチャ画像管理
 ├── tgaimage.h/.cpp       # TGAフォーマット入出力・ピクセルバッファ
 └── geometry.h            # ベクトル・行列演算ユーティリティ
```

---

## 今後の改善予定 (Roadmap)

60 FPS（`16.6 ms` 以下）の安定達成とデバッグ・プロファイリング機能の拡充に向けて、以下の改善を順次実装予定です。

* [ ] **シェーディング演算のさらなる軽量化:** `uv * invw` の三角形単位プリコンピュート、`normalized()` 呼び出しの削減、`std::pow(..., 32)` の乗算展開
* [ ] **データ型の `float` 統一:** 演算および `zbuffer` の `double` → `float` 統一によるメモリ帯域・`Clear` 時間の削減
* [ ] **デバッグビュー & オーバードロー可視化:** キー切り替えによるワイヤーフレーム・法線／深度可視化・重ね塗り回数ヒートマップ表示の実装、および Front-to-Back ソートによる Early-Z 最適化
* [ ] **タイル分割マルチスレッド並列化 & 独自アルゴリズム検証:** 画面のタイル分割と `std::thread` による並列ラスタライズ、および勾配に応じた適応的サンプリング／再投影の検証

---

## ビルドと実行環境 (Build & Environment)

* **OS:** Windows 10 / 11 (x64)
* **言語:** C++17
* **コンパイラ / IDE:** Visual Studio 2026 (MSVC)
* **ビルドシステム:** CMake 3.10+

### ビルド手順
```bash
git clone <this-repository-url>
cd <repository-name>
cmake -B build
cmake --build build --config Release
```

※ 実行時はカレントディレクトリから親階層を辿って `obj/` フォルダを自動解決するため、ビルド出力先からそのまま実行可能です。コマンドライン引数で別の `.obj` パスを指定することもできます。

---

## 操作方法 (Controls)

| 操作 | 機能 |
| :--- | :--- |
| **左ドラッグ** | カメラ回転（Yaw / Pitch・球面座標 Orbit） |
| **マウスホイール** | ズームイン / ズームアウト |
| **`B` キー** | 200フレーム自動ベンチマーク開始（WarmUp 15F → Static 200F → Orbit 200F、完了後にコンソールへ統計を出力） |

---

## ライセンス・著作権表記・生成AIの利用について (License & Disclosures)

### 1. サードパーティコード・アセットのライセンス（Zlib/PNG License）
本リポジトリに含まれる以下のファイルは、Dmitry V. Sokolov 氏による `ssloy/tinyrenderer` より引用・利用しており、**Zlib/PNG License** が適用されます。
* 対象ファイル: `tgaimage.h`, `tgaimage.cpp`, `model.h`, `model.cpp`, `geometry.h`, `obj/african_head/*`
* Repository: [https://github.com/ssloy/tinyrenderer](https://github.com/ssloy/tinyrenderer)

```text
Copyright (c) Dmitry V. Sokolov

This software is provided 'as-is', without any express or implied
warranty. In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

### 2. 自作実装部分のライセンス（MIT License）
上記以外の独自実装ファイル（`main.cpp`, `renderer.h/.cpp`, `profiler.h/.cpp`, `windowseries.h/.cpp`, `CMakeLists.txt`）は、学習・検証目的でゼロから記述したものであり、**MIT License** のもとで公開しています。

```text
MIT License

Copyright (c) 2026 [Your Name or GitHub ID]

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### 3. 参考文献（Theoretical References）
* **Scratchapixel** (`[https://www.scratchapixel.com/](https://www.scratchapixel.com/)`) — Rasterization, Perspective Projection Matrix, LookAt Function, Mathematics of Shading
* **tinyrenderer Course Notes** (`[https://haqr.eu/tinyrenderer/](https://haqr.eu/tinyrenderer/)`) — Barycentric Coordinates, Z-Buffer, Tangent Space Normal Mapping

### 4. 生成AIの利用について（AI Usage Disclosure）
* **使用ツール名:** Google Gemini
* **利用範囲・内容:**
  1. **設計・理論学習の補助:** 3Dグラフィックスの数理（透視投影補正・接空間TBN基底の直交化等）やプロファイリング設計の壁打ちに使用。
  2. **プログラミング・デバッグ補助:** C++17 / Win32 API 仕様の確認およびビルド警告・描画バグの原因特定時の参考として使用。
  ※ コアとなるレンダリングパイプライン、プロファイラ、および最適化アルゴリズムの設計・コーディングはすべて自力で実装しています。