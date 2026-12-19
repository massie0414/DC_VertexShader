# Dreamcast で試す頂点シェーダー

波打つメッシュを使って、頂点の位置・色・テクスチャ座標が画面にどう反映されるかを確認できるサンプルです。Dreamcast の PowerVR2 はプログラマブル頂点シェーダーを搭載していないため、SH-4 上の C 関数 [`vertex_shader()`](vertex_shader.c) が頂点処理を担当します。

![Flycast で vertex_shader.cdi を起動した画面](preview.jpg)

## ビルドと起動

`C:\DreamSDK` の KallistiOS 2.3.0 と SH-4 GCC 13.2.0 でビルドしました。画像ファイルや ROM ディスクは不要です。PowerShell で次のコマンドを実行します。

```powershell
Set-Location C:\apps\DC_VertexShader
.\build.bat
```

| 出力ファイル | 使い方 |
| --- | --- |
| `vertex_shader.elf` | Flycast で直接開くか、実機の dcload に dc-tool で転送します。 |
| `vertex_shader.cdi` | Flycast で開けるセルフブート用ディスクイメージです。実機では MIL-CD 対応本体と、CDI 形式に対応した書き込み環境で作成した CD-R が必要です。 |

DreamSDK Shell では、プロジェクトのフォルダーで `make` を実行すると ELF を生成します。`make cdi` で CDI まで生成し、dc-tool の接続設定が済んでいれば `make run` で ELF を実機に転送できます。

## 操作

コントローラーを接続しなくてもアニメーションが始まります。Y で一時停止してから A・B・X を順に押すと、同じ時刻のまま各属性の効果を比較できます。オフにした項目は画面下部で暗く表示されます。

| Dreamcast | Flycast の標準キー | 効果 |
| --- | --- | --- |
| A | X | 波による頂点の上下移動を切り替えます。オフにすると平面になります。 |
| B | C | 頂点色と明暗を切り替えます。オフにすると全頂点が白になります。 |
| X | S | UV の繰り返しとスクロールを切り替えます。オフにすると全頂点がテクスチャの白い 1 点を参照し、格子が消えます。 |
| Y | D | 時間を一時停止、または再開します。 |
| START | Enter | プログラムを終了します。 |

## コードを読む順番

1. [`main.c`](main.c) の `init_mesh()` が、平面を横 48 × 縦 32 に分割し、1,617 個の頂点にモデル座標・RGB・UV を設定します。入力と出力の型は [`vertex_shader.h`](vertex_shader.h) にあります。
2. [`vertex_shader.c`](vertex_shader.c) の `load_mvp()` が、射影・ビュー・モデル行列の積をフレームごとに SH-4 の行列レジスタに設定します。KOS の行列は `[列][行]` の順です。
3. `vertex_shader()` が、2 つの正弦波で頂点の高さを変え、`mat_trans_nodiv()` でクリップ座標 `(x, y, z, w)` を求めます。ここで SH-4 の `FTRV` 命令を使います。色と UV も計算して `VertexOut` に格納します。
4. [`main.c`](main.c) の `to_pvr_vertex()` が透視除算を行い、X・Y を 640 × 480 の画面座標に変換します。PowerVR2 に渡す深度は `1 / w` です。色は ARGB に詰め、UV はそのまま渡します。
5. `draw_mesh()` が隣り合う 2 行の頂点を三角形ストリップとして送ります。PowerVR2 が頂点色を補間し、RGB565 の格子テクスチャと乗算します。背景と操作表示は [`hud.c`](hud.c) に分けています。

波の高さを変えるには `vertex_shader()` の `0.8f * wave`、格子の密度を変えるには `in->u * 9.0f` と `in->v * 6.0f` を調整します。

このサンプルは全頂点が視錐台内に収まるようにモデルとカメラを配置し、汎用のクリッピング処理を省いています。カメラの近くを横切るモデルに応用する場合は、透視除算の前に三角形をクリップし、新しい頂点の色と UV も補間してください。

詳しい API は KallistiOS の[行列演算リファレンス](https://kos-docs.dreamcast.wiki/group__math__matrices.html)と [PowerVR の頂点構造体の定義](https://github.com/KallistiOS/KallistiOS/blob/master/kernel/arch/dreamcast/include/dc/pvr.h)を参照してください。

## 動作確認

Flycast で ELF と CDI の両方を起動し、メッシュの変形、頂点色、格子模様を確認しました。ボタンの切り替えは PC 上で入力を模擬して検証しました。Dreamcast 実機での動作は未確認です。
