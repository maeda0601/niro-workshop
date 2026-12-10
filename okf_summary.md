---
type: Reference
title: Open Knowledge Format（OKF）まとめ
description: AI エージェント向けの知識表現の仕様 OKF の要点を、現行の v0.3 を中心にまとめたもの。v0.2 からの変更点と移行方法も含む
tags: [okf, spec, documentation]
sources:
  - resource: https://github.com/open-knowledge-format/open-knowledge-format/blob/main/SPEC.md
    title: OKF SPEC.md（v0.3）
  - resource: https://github.com/GoogleCloudPlatform/knowledge-catalog/blob/main/okf/SPEC.md
    title: OKF SPEC.md（v0.2。凍結）
  - resource: https://cloud.google.com/blog/products/data-analytics/how-the-open-knowledge-format-can-improve-data-sharing
    title: How the Open Knowledge Format can improve data sharing（Google Cloud Blog）
generated:
  by: agent:claude-code
  at: 2026-12-10T00:00:00Z
status: draft
stale_after: 2027-06-10
---

# Open Knowledge Format(OKF)まとめ

参照元:
- [How the Open Knowledge Format can improve data sharing](https://cloud.google.com/blog/products/data-analytics/how-the-open-knowledge-format-can-improve-data-sharing?hl=en)（Google Cloud Blog、OKF v0.1発表時点）
- [open-knowledge-format/open-knowledge-format (SPEC.md)](https://github.com/open-knowledge-format/open-knowledge-format/blob/main/SPEC.md)（現行仕様、**v0.3**。2026-12-10 確認）
- [GoogleCloudPlatform/knowledge-catalog (okf/SPEC.md)](https://github.com/GoogleCloudPlatform/knowledge-catalog/blob/main/okf/SPEC.md)（最初の置き場。**v0.2 のまま凍結**され、保守されていない）
- [GoogleCloudPlatform/open-knowledge-format](https://github.com/GoogleCloudPlatform/open-knowledge-format)（v0.2 の途中で使われた置き場。**廃止済み**。旧置き場の README はここを案内しているが、現行は上の open-knowledge-format/open-knowledge-format）

> 上記ブログ記事はv0.1発表時のもので、v0.2以降の内容は含まれていません。本まとめでは現行リポジトリのSPEC.mdを基に**v0.3**の内容に更新しています。

## 概要

**Open Knowledge Format（OKF）** は、Google Cloudが発表した、AIエージェントやLLMが利用する「メタデータ・コンテキスト・キュレーションされた知識」を表現するための**ベンダーニュートラルなオープン仕様**。現行バージョンは **OKF v0.3**（v0.1は2026年6月発表、v0.2（2026年7月）で信頼性・鮮度関連のフィールドを追加、v0.3（2026年10月）でパスの解決規則・タイムスタンプ記法などを整理）。

> 各版の時期は SPEC には書かれておらず、リポジトリのコミット履歴からの**推定**（v0.2 への移行：[knowledge-catalog のコミット履歴](https://github.com/GoogleCloudPlatform/knowledge-catalog/commits/main/okf) の 2026-07-24、v0.3 の導入：[open-knowledge-format のコミット履歴](https://github.com/open-knowledge-format/open-knowledge-format/commits/main) の 2026-10-23。2026-12-10 確認）。

- 知識を **Markdownファイルのディレクトリ** として表現
- 各ファイルに **YAMLフロントマター** を付与
- 少数の合意された規約により、異なる作成者が書いたwikiを異なるエージェントが翻訳なしで利用可能

著者: Sam McVeety（Data Analytics Tech Lead）、Amir Hormati（BigQuery Tech Lead）（いずれもGoogle Cloud Data Cloud部門）

## 開発の背景・目的

### 課題：断片化したコンテキスト

組織内でAIが必要とする情報（テーブルスキーマ、メトリクス定義、インシデント対応手順、システム間の結合パス、API廃止通知など）は、以下のように分散している。

- 独自APIを持つメタデータカタログ
- Wiki、サードパーティシステム、共有ドライブ
- コードコメント、docstring、ノートブックのセル
- ベテランエンジニアの頭の中

結果として、シンプルな質問に答えるだけでもエージェントは互換性のない複数ソースを組み立てる必要があり、**各ベンダーが同じ問題を独自に解決し直す**非効率が生じていた。

### インスピレーション

Andrej Karpathy氏の [LLM-wiki gist](https://gist.github.com/karpathy/442a6bf555914893e9891c11519de94f) のパターンを正式な仕様に落とし込んだもの。

> "LLMs don't get bored, don't forget to update a cross-reference, and can touch 15 files in one pass." — Andrej Karpathy

Obsidianボルト、AGENTS.md/CLAUDE.md系ファイル、index.md/log.mdを使うリポジトリなど類似パターンは既に存在していたが、**バラバラで相互運用性がなかった**。

## 技術的な特徴

### 設計原則

1. **最小限の規定** — 各concept documentに必須なのは `type` フィールドのみ
2. **プロデューサー/コンシューマーの独立性** — 書き手と使い手を分離（人間が書いてAIが読む、パイプラインが生成して可視化ツールで見る、等）
3. **フォーマットであり、プラットフォームではない** — 特定クラウド・DB・モデルプロバイダー・エージェントフレームワークに非依存

### 構造

- **バンドル（bundle）**：markdownファイルのディレクトリ
- **コンセプト（concept）**：1ファイル=1コンセプト（テーブル、データセット、メトリクス、プレイブック、ランブック、APIなど）
- ファイルパス自体がコンセプトのID

```
sales/
├── index.md
├── datasets/
│   ├── index.md
│   └── orders_db.md
├── tables/
│   ├── index.md
│   ├── orders.md
│   └── customers.md
└── metrics/
    ├── index.md
    └── weekly_active_users.md
```

**ドキュメント例（v0.3）：**

```yaml
---
type: BigQuery Table
title: Orders
description: One row per completed customer order.
resource: https://console.cloud.google.com/bigquery?p=acme&d=sales&t=orders
tags: [sales, revenue]
sources:
  - resource: https://docs.acme.internal/sales/orders-schema
    author: human:jane
generated:
  by: agent:enrichment-pipeline
  at: 2026-05-28T14:30:00Z
verified:
  - by: human:jane
    at: 2026-06-01T09:00:00Z
status: stable
stale_after: 2026-12-31
---
# Schema
| Column        | Type      | Description                               |
|---------------|-----------|--------------------------------------------|
| `order_id`    | STRING    | Globally unique order identifier.          |
| `customer_id` | STRING    | FK to [customers](/tables/customers.md).   |

# Joins
Joined with [customers](/tables/customers.md) on `customer_id`.
```

### フィールド一覧（v0.3）

必須は `type` のみ。それ以外はすべて任意（v0.3 の SPEC では「推奨」ではなく「任意（Optional）」と表記）。

| フィールド | 内容 |
|---|---|
| `type` | **必須**。内容の種別。未知の値でも受け入れられる |
| `title` | タイトル。なければファイル名で代用 |
| `description` | 1行の概要 |
| `resource` | 対象そのものの URI（抽象的な概念の場合は省略する） |
| `tags` | 文字列のリスト |
| `sources` | 出典のリスト。各要素は `resource` 必須、`id` / `title` / `author` / `usage_count` / `last_modified` は任意。本文で出典を引用するなら `id` を付ける（SHOULD） |
| `usage_window` | `{from, to}`。`sources` の利用実績の対象期間 |
| `generated` | `{by, at}`。`by` は必須。`at` は**内容に意味のある変更をした最終日時** |
| `verified` | 検証イベントのリスト。各イベントは `by` と `at` が**両方必須**（欠けたものは無視される）。1件だけならマッピングでも可 |
| `status` | `draft`（未レビュー）／`stable`（省略時の既定）／`deprecated`（廃止。リンク維持のため残す）。未知の値は `stable` 扱いされない |
| `superseded_by` | **v0.3 で追加**。置き換え先のパス。`status: deprecated` のときだけ意味を持つ |
| `stale_after` | 陳腐化の時点（絶対時刻または日付） |
| `runtime` ほか | `Attested Computation` 用（`runtime` は必須、`parameters` / `computation` / `executor` / `attester` は任意） |

- **拡張キー**：独自のキーはどの階層にも書ける。コンシューマーは拒否してはならず、プロデューサーはファイル編集時に未知のキーを残さなければならない。名前は `x-<作成元>-<名前>`（例：`x-acme-owner`）にする（`x-` は将来の仕様で使わない予約）
- **アクター表記**：一般形は `<scheme>:<id>`。定義済みは `human:<id>`・`team:<id>`（v0.3 で追加）・`process:<id>` で、エージェント・ツールは `<producer>/<version>`（例：`reference_agent/gemini-2.5-pro`）と書く。それ以外のスキーム（例：`agent:claude-code`）も受け入れられ、人間以外として扱われる。**human-reviewed になるのは `human:` だけ**（`team:` は人間扱いされない）
- **フロントマターの構文**：YAML 1.2 core。キーの重複は禁止。空・null は「キーなし」と同じ扱い
- **本文**：CommonMark ＋ GFM の表・脚注

### タイムスタンプ（v0.3）

対象：`generated.at`・`verified[].at`・`stale_after`・`sources[].last_modified`・`usage_window.from/to`

- オフセット付きの日時（`2026-06-30T14:00:00Z`）か、日付のみ（`2026-06-30` ＝ UTC のその日の0時）のどちらか
- ただし `generated.at` と `verified[].at` は**日時で書くべき**（SHOULD）。両者を比べて検証が有効かを判定するため
- **オフセットなしの日時（`2026-06-30T14:00:00`）は無効**
- `stale_after` は「現在時刻 >= stale_after」で陳腐化と判定する。陳腐化は「誤り」ではなく「再確認が必要」の意味。読めない値は「新しい」とみなさない

### パスの解決規則（v0.3）

リンクとパス値のフィールド（`superseded_by`・`computation` など）は同じ規則で解決する。

1. `https:` などのスキームで始まる → 外部 URL
2. `/` で始まる → バンドルルート基準（例：`/tables/customers.md`）
3. それ以外 → **そのファイルのあるディレクトリ基準**（例：`../tables/customers.md`）

- バンドルの外に出るパスは外部扱いで、ローカルのファイルとして読んではならない
- 大文字・小文字を区別する。空白はパーセントエンコードする

### バンドルの構成と予約ファイル

- ディレクトリの親子関係だけが「階層」を表す。リンクは向き付きの関係（種類なし）で、リンク先がコンセプトのファイルなら**グラフの辺**になる
- 拡張子が `.md` で、予約名でなく、フロントマターに空でない `type` を持つファイルだけがコンセプト。`type` のない `.md`（README.md など）は対象外、`.md` 以外はアセット。`.` で始まるパスはバンドルから除外
- **`index.md`**（予約）：ディレクトリの一覧（段階的開示用）。どの階層にも置ける。サブディレクトリの `index.md` はフロントマターなし。**ルートの `index.md` だけ**、バンドルの情報を書ける
  - `okf_version`（引用符付きの文字列。例：`"0.3"`）・`title`・`description`・`license`（SPDX 表記かライセンスファイルへのパス）
  - `index.md` を作り直すツールは、ルートのフロントマターを**残さなければならない**
- **`log.md`**（予約）：変更履歴。フロントマターなし。`YYYY-MM-DD` の見出しで新しい順に書く

```yaml
# ルートの index.md の例
---
okf_version: "0.3"
title: Sales knowledge
description: 販売データのテーブル・指標の定義をまとめたバンドル
license: CC-BY-4.0
---
```

- 仕様自体（適合基準、クロスリンク規則、予約ファイル名）はコンパクトに保たれている
- **適合性の原則**：コンシューマーは未知の`type`値・未知のキー、欠落したオプションフィールド、`index.md` がないこと、壊れたリンクがあってもバンドル全体を拒否してはならない（MUST NOT reject）
- **未知のバージョン**：`okf_version` が知らない版でも、拒否しないことが推奨（SHOULD NOT refuse）され、できる範囲で読む

## v0.3での変更点（v0.2から）

### 破壊的変更（2点）

1. **`/` で始まらないパスの基準が明確になった**：v0.2 では規則が曖昧で、仕様書の例ではバンドルルート基準のつもりの素のパスが使われていた。v0.3 では**そのファイルのあるディレクトリ基準**と定めた。v0.2 以前・バージョン未宣言のバンドルでは、コンシューマーがバンドルルート基準で再試行してよい
2. **信頼度ティアは「現在有効な」検証だけで決まる**：`verified` の `at` が `generated.at` 以降（または `generated` がない）のイベントだけが数えられる。内容を変更した後に検証し直していない概念はティアが下がる

v0.3 の信頼度ティア：

| Trust Tier | 条件 |
|---|---|
| `unverified` | 現在有効な検証イベントがない |
| `machine-confirmed` | 現在有効な検証が `human:` 以外のアクターだけ |
| `human-reviewed` | 現在有効な検証に `human:` アクターが含まれる |

### 追加（3点）

- `superseded_by`（置き換え先）と、概念を廃止・移動するときの指針（移動・改名するときは、元のパスに `status: deprecated` と `superseded_by` を付けた短いファイルを残してリンクを保つ）
- ルートの `index.md` に書くバンドル情報（`title` / `description` / `license`。`okf_version` は v0.2 からある）
- 拡張キーの規則（`x-` の予約）

### 明確化・訂正（主なもの）

- 用語の定義（バンドルルート・プロデューサー・コンシューマー・アセット・パスフィールド・拡張キー）
- `.` で始まるファイル・フォルダ（例：`.claude/`）はバンドルに含まれないことを明記
- タイムスタンプ：日付のみの値を再び許容（UTC の0時と定義）。オフセットなしの日時は引き続き無効
- `generated.at` は「意味のある内容変更の最終日時」と明確化
- 未知の `status` は `stable` ではない／陳腐化は「再確認が必要」の意味
- `team:` アクターの追加、`parameters` の各要素は `name` と `type` が必須
- 1.0 より前は、マイナーバージョンの更新でも互換性を壊すことがある（壊した点は SPEC に列挙する方針）

### v0.2 準拠の文書からの移行

- `type`・`generated.by/at`・`status`・`sources`・`tags`・`stale_after: YYYY-MM-DD` はそのまま使える（確認した範囲では、フィールドの削除・改名はない。`stale_after` の日付のみの書き方は、v0.2 の改訂で一度使えなくなったが、v0.3 で再び認められた）
- `/` で始まらないパスを、バンドルルート基準のつもりで書いている箇所は、`/` を付けるかファイル基準に書き直す
- 日時にオフセット（`Z` など）が付いているか確認する
- バンドルとして配布するなら、ルートの `index.md` に `okf_version: "0.3"` を書く（任意）

## v0.2での変更点（v0.1から）

> この節は v0.2 時点の記録。信頼度ティアの判定条件とタイムスタンプの記法は、v0.3 で上記のとおり変更されている。

v0.2のキャッチフレーズ：**「v0.2 puts queryable signals in frontmatter」**

### 破壊的変更

1. `timestamp` フィールド → `generated.at` に置き換え（旧`timestamp`へのフォールバックは許容）
2. 本文中の `# Citations` 見出しのリスト → `sources` フロントマターに置き換え

### 追加されたフィールド・概念

- **`sources`**（出典）：概念の派生元資料。`resource`（必須）、`id`、`title`に加え、信頼性を推測するための客観的信号として`author`、`usage_count`、`last_modified`を保持可能。**OKFはスコアを保存せず信号のみを記録**し、信頼度自体の判断はコンシューマー側に委ねる設計
- **`generated`**（生成情報）：コンテンツの作成者・生成日時。`by`（アクター、必須）、`at`（最終更新日時）
- **`verified`**（検証情報）：誰が/何が内容を出典や対象と照合して確認したかの履歴。複数の検証イベントを記録可能（例：人間の承認＋夜間バッチ処理による確認を同時記録）。単一検証者の場合は配列でなくマッピング1つでも可
- **`status`**（ライフサイクル）：`draft`（未レビュー）／`stable`（デフォルト、利用可能）／`deprecated`（廃止済みだがリンク保持のため残存）の3値
- **`stale_after`**（鮮度）：絶対日時で陳腐化のタイミングを指定（v0.2 公開当初は `YYYY-MM-DD` 形式の日付。2026-08 の改訂（knowledge-catalog のコミット `62432a0`、2026-08-21。コミット履歴からの推定）で、すべてのタイムスタンプがオフセット付きの日時にそろえられた）。相対TTLではなく絶対日付とすることで、読み取り時点に依存しない単純な日付比較が可能
- **新しい概念タイプ `Attested Computation`**（計算の証明）：関連フィールドとして`runtime`, `parameters`, `computation`, `executor`, `attester`
- 新しい規約的見出し `# Computation`
- アクター表記の規約（`generated.by`、`verified[].by`で使う記法。v0.2 では `human:<id>`・`process:<id>`・`<producer>/<version>` の3形式）

### 信頼性（Trust）の仕組み

`verified`フィールドの内容から3段階の **Trust Tier** が導出される。

| Trust Tier | 条件 |
|---|---|
| `unverified` | `verified`キーが存在しない |
| `machine-confirmed` | 非human（`agent:`等）のアクターのみによる検証 |
| `human-reviewed` | human:アクターによる検証が含まれる |

これらは**"advisory signals, not access control"**（助言的な信号であり、アクセス制御ではない）とされ、Tierが低い概念でも拒否されることはない。

### 鮮度（Freshness）の仕組み

`stale_after`（陳腐化の閾値日付）と `generated.at`（コンテンツの最終変更日時）の組み合わせで判断する。両者は独立した概念であり、**「コンテンツは再確認なしに変更されることもあり、事実は再生成なしに再確認されることもある」**という関係。

### Attested Computationについて

「provenance（出典）はその主張がどこから来たかに答え、attestation（証明）はその数値が言った通りの方法で生成されたかに答える」という区別が明示されている。計算そのものを独立した概念として扱い、`executor`（実行方法）と`attester`（決定論的な検証コード、LLMは使用しない）によって、実行された計算が正しいかを機械的に検証できる。

## メリット

- **markdownのみ** — 任意のエディタで読める、GitHubでレンダリング可能、既存の検索ツールでインデックス可能
- **ファイルのみ** — tarball配布、gitリポジトリでホスト、ファイルシステムへのマウントが可能
- **YAMLフロントマターのみ** — 構造化フィールドをクエリ可能
- 複雑な圧縮方式・新規ランタイム・必須SDKが**不要**
- コードと一緒にバージョン管理できる
- 人間にも読みやすく、エージェントにも解析可能（翻訳レイヤー不要）

## リリース内容（参考実装）

1. **エンリッチメントエージェント**：BigQueryデータセットを走査し各テーブル/ビューのOKFコンセプトドラフトを作成。第2段階のLLMパスで公式ドキュメントをクロールし引用・スキーマ・結合パスを追加
2. **静的HTML可視化ツール**：OKFバンドルをインタラクティブなグラフビューに変換する自己完結型ファイル（バックエンド不要、データ非送信）
3. **3つのサンプルバンドル**：GA4 eコマース、Stack Overflow、Bitcoin公開データセット

## 関連組織・パートナー

- 公開元：Google Cloud Data Cloudチーム
- 統合先：Google Cloudの [Knowledge Catalog](https://cloud.google.com/blog/products/data-analytics/introducing-the-google-cloud-knowledge-catalog) がOKFを取り込み、エージェント向けに提供
- GitHub：v0.3 から [open-knowledge-format/open-knowledge-format](https://github.com/open-knowledge-format/open-knowledge-format) に仕様書・サンプルバンドル・ツールを公開。最初の置き場だった [GoogleCloudPlatform/knowledge-catalog](https://github.com/GoogleCloudPlatform/knowledge-catalog/tree/main/okf) の `okf/` は凍結、途中で使われた [GoogleCloudPlatform/open-knowledge-format](https://github.com/GoogleCloudPlatform/open-knowledge-format) は廃止されている
- Google製品を超えた**採用・コントリビューション・代替実装**を明示的に歓迎

## ユースケース

- テーブルスキーマの説明
- ビジネスメトリクスの定義（例：週間アクティブユーザーの計算方法）
- インシデント対応ランブック
- システム間の結合パス文書化
- 古いAPIの非推奨通知

## 今後の展望

- **OKFは出発点であり、完成した標準ではない**（v0.1→v0.2、v0.2→v0.3 と、いずれも破壊的変更を含む改訂が行われている）
- より多くのプロデューサー・コンシューマーが登場し、エージェントが実際に必要とする知識表現を集団的に学ぶ中で仕様は進化予定
- 推奨アクション：
  - 仕様書を読む
  - 自分のソースシステム用のプロデューサーを書く
  - コンシューマー（ビューア、検索インデックス、推論エージェント）を書く
  - 自分のデータで参考実装を試す
  - Issue登録・PR送信・拡張提案（バージョン管理され後方互換性のある成長を前提に設計）
