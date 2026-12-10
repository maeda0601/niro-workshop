# CLAUDE.md

> このファイルは新規プロジェクト用のテンプレートです。
> プロジェクト直下に `CLAUDE.md` としてコピーし、`<< >>` の箇所を書き換え、
> 不要なセクションは丸ごと削除してください。

# プロジェクト指示

## ファイル整理の仕様（Open Knowledge Format / OKF v0.3準拠）

このプロジェクトでは、ファイル・ドキュメントを **[okf_summary.md](okf_summary.md)** にまとめた **Open Knowledge Format（OKF）v0.3** の仕様に従って整理すること。新規にドキュメントを作成・保存する際は、必ず以下のルールを適用する。

### 基本構造

- 知識は **Markdownファイルのディレクトリ（バンドル）** として表現する
- 1ファイル＝1コンセプト（例：調査結果、テーブル定義、メトリクス、手順書など）とし、**ファイルパス自体をコンセプトのIDとする**
- ディレクトリ構成例：

  ```
  project-root/
  ├── index.md
  └── docs/
      ├── index.md
      ├── research/
      │   ├── index.md
      │   └── repository-research.md
      └── design/
          └── ...
  ```

### YAMLフロントマター

コンセプトとなる各Markdownファイルの先頭に、以下のYAMLフロントマターを付与する。

- **例外**: `CLAUDE.md`・`AGENTS.md`・`SKILL.md` などの各ツールの指示ファイルには、OKF のフロントマターは付けない（`SKILL.md` などはそれぞれのツール用のフロントマターを使い、`CLAUDE.md`・`AGENTS.md` にはフロントマターを付けない）。また、予約ファイルの `log.md` と、ルート以外の `index.md` にもフロントマターは付けない（ルートの `index.md` には、運用ルールにあるバンドルの情報だけを書ける）。`README.md` のように `type` のない Markdown は、コンセプトとしては扱われない

- **必須フィールド**: `type`（例：`Research Note`, `Table`, `Metric`, `Playbook` など、内容を表す種別）
- **推奨フィールド**（仕様上はすべて任意だが、このプロジェクトでは書くことを推奨する）:
  - `title` — コンセプトのタイトル
  - `description` — 概要（1〜2文）
  - `resource` — 説明している対象そのものの URI（テーブル・API など。調査メモのような抽象的な内容では省略する。出典は `resource` ではなく `sources` に書く）
  - `tags` — 分類タグ
  - `sources` — 派生元資料（`resource`必須、`author`, `usage_count`, `last_modified`等を任意で付与）
  - `generated` — 作成情報（`by`: 作成者/エージェント名は必須、`at`: 内容に意味のある変更をした最終日時）
  - `verified` — 検証情報（`by`, `at` は両方必須。人間によるレビューかエージェントによる確認かを区別する）。`generated.at` 以降（同時刻を含む）の検証だけが有効なため、内容を変えたら検証し直す
  - `status` — ライフサイクル（`draft` / `stable` / `deprecated`）
  - `stale_after` — 陳腐化タイミング（日付 `YYYY-MM-DD`、またはタイムゾーン付きの日時）
- **必要なときに使う項目**: `superseded_by` — 置き換え先のパス（`status: deprecated` のときだけ使う）
- **日時の書き方**: `2026-08-31T10:00:00Z` のようにタイムゾーン（`Z` や `+09:00`）を必ず付ける。`stale_after` は日付だけ（`YYYY-MM-DD`）でもよいが、`generated.at` と `verified[].at` は前後を比べるため日時で書く
- **作成者の書き方**: 人は `human:<名前>`、チームは `team:<チーム名>`、エージェントは `agent:<名前>`（例：`agent:claude-code`。仕様で定義された形式ではないが、独自の書き方として受け付けられ、人以外として扱われる）。`human-reviewed`（人によるレビュー済み）と判定されるのは `human:` の検証だけで、`team:` や `agent:` は含まれない
- **独自の項目**: 仕様にない項目を足すときは `x-<作成元>-<名前>` の形にする

フロントマター記述例：

```yaml
---
type: Research Note
title: Python ログ出力ライブラリの比較調査
description: 標準の logging と主要な外部ライブラリの機能・導入しやすさを比較した結果
tags: [python, logging, research]
sources:
  - resource: https://docs.python.org/ja/3/library/logging.html
generated:
  by: agent:claude-code
  at: 2026-08-31T10:00:00Z
status: draft
---
```

- 作ったばかりで誰も確認していない文書は `status: draft` にする。人が内容を確認したら、`verified`（例：`- by: human:<名前>` と `at: <確認日時>`）を書いて `status: stable` にする

### 運用ルール

- コンセプト間の関連付けは通常のMarkdownリンク（`[表示名](パス)`）で行い、ディレクトリの親子関係より豊かなグラフ構造を作る
- リンクやパスは、`/` で始めるとバンドルのルート基準、それ以外は**そのファイルのあるフォルダ基準**で解釈される（例：`/docs/research/repository-research.md`。`docs/design/` のファイルからなら `../research/repository-research.md`）
- 段階的開示が必要なディレクトリには `index.md` を、変更履歴が必要なものには `log.md` を任意で置く（どちらも予約名で、コンセプトとしては使わない。`log.md` と、ルート以外の `index.md` にはフロントマターを付けない）
- ルートの `index.md` には、任意でバンドルの情報（`okf_version: "0.3"`・`title`・`description`・`license`）をフロントマターに書ける
- **適合性の原則**: 未知の`type`・未知のキー、欠落したオプションフィールド、`index.md` がないこと、壊れたリンクがあっても、ファイル・バンドル全体を拒否せず読み進めること（MUST NOT reject）
- `.` で始まるフォルダ（`.claude/` など）は、仕様上バンドルに含まれない。バンドルの外を指すリンクは外部への参照として扱われる
- 文書を移動・改名するときは、元のパスに `status: deprecated` と `superseded_by`（新しいパス）を付けた短いファイルを残し、リンクが切れないようにする
- 既存ファイル（例：<< 既存ドキュメントへのリンク >>）を更新する際も、上記フロントマターを追記・維持すること
- 仕様の詳細・背景・過去の版からの変更点は [okf_summary.md](okf_summary.md) を参照すること

## コード構造マップ（探索コスト削減）

> `docs/CODEMAP.md` を作らない場合は、このセクションの「詳細マップ」に関する記述を削除する。作る場合は、最初に生成スクリプトで作成しておく。

コードを探索する前に、まずこのセクションと、生成済みであれば [docs/CODEMAP.md](docs/CODEMAP.md) を参照し、対象ファイルを絞り込むこと。grep / Glob による総当たり探索は、マップで見つからない場合にのみ行う。

### 概要（ここは数十行以内に保つ）

<< ディレクトリごとの役割と入口ファイルを1行ずつ記述する。例: >>

- `src/api/` … HTTPハンドラ。ルーティングは `routes.py`
- `src/services/` … 業務ロジック。受注処理は `order_service.py`
- `src/db/` … SQLiteアクセス。スキーマは `schema.sql`

### 主要な処理フロー

<< 機能をまたぐ処理の流れを記述する。例: >>

- 受注登録: 画面 `templates/order.html` → API `src/api/order.py` → `src/services/order_service.py` → `src/db/order_repo.py`

### 規約・注意箇所

<< 命名規則、触ってはいけないファイル、生成物の場所などを記述する。例: >>

- `src/legacy/` は他システム連携のため変更禁止
- `*_generated.py` は自動生成物のため直接編集しない

### 詳細マップ（docs/CODEMAP.md）の運用ルール

- 関数・クラスの一覧は `CLAUDE.md` には書かず、`docs/CODEMAP.md` に分離する（毎回のトークン消費を抑えるため）
- `docs/CODEMAP.md` は手書きせず、スクリプト（例: `scripts/gen_codemap.py`。Pythonの `ast` や `ctags` を利用）で自動生成する
- 粒度はファイル単位を基本とし、「役割1行＋主要シンボル数個（docstringの1行目）」程度にとどめる
- 構造を変更する作業（ファイル追加・移動・削除、公開関数の追加など）の後は、生成スクリプトを再実行してマップを更新する（Claude Codeのhooksで自動化してもよい）
- マップの記述と実際のコードが食い違う場合は、コードを正としてマップを修正する
- `docs/CODEMAP.md` にも上記OKFのフロントマターを付与する（例: `type: Code Map`、`generated`、`stale_after`）

## 応答言語・作業スタイル

- すべての説明・回答は日本語で行う
- プランモードでプランを作成したら、plan.mdファイルとして保存する
- コードコメントも日本語で記述する
- エラーメッセージの説明も日本語で行う
- ユーザーの判断を求める場合はAskUserQuestionを利用
