#!/usr/bin/env python3
"""将 MyDict-Cache 的 AI 释义复制到当前用户的 Qt 1.9 词库。"""
import argparse
import json
import re
import sqlite3
import sys
from contextlib import closing
from pathlib import Path


def open_db(path, mode):
    # 目标必须是 MyDict 已初始化的词库，源分片始终只读。
    return sqlite3.connect(path.resolve().as_uri() + "?mode=" + mode, uri=True)


def metadata(db, username):
    values = dict(db.execute("SELECT key, value FROM metadata"))
    if (values.get("schema"), values.get("payload_format"), values.get("username")) != (
        "1", "mydict-json-v1", username
    ):
        raise ValueError("词库格式或用户名不匹配。")
    return values


def entries(folder):
    shards = sorted(p for p in folder.glob("words-*.sqlite")
                    if re.fullmatch(r"words-[0-9]{6,}\.sqlite", p.name))
    if not shards:
        raise ValueError(f"未在 {folder} 找到词条分片，请检查克隆结果和来源目录。")
    for path in shards:
        with closing(open_db(path, "ro")) as source:
            source.execute("PRAGMA trusted_schema=OFF")
            metadata(source, folder.name)
            yield from source.execute("""
                SELECT w.normalized, w.pair, w.word, s.source_key, s.provider,
                       s.summary, s.ticks, s.payload
                FROM words w JOIN sources s ON s.word_id=w.id
                WHERE s.is_ai=1 AND s.source_key GLOB 'DeepSeek|*'
                ORDER BY w.id, s.ticks DESC, s.source_key
            """)


def copy_cache(folder, data_dir):
    settings = json.loads((data_dir / "settings.json").read_text(encoding="utf-8-sig"))
    user = settings.get("01_基本设置", {}).get("username", settings.get("username", ""))
    if not re.fullmatch(r"[a-z0-9_-]{1,64}", user):
        raise ValueError("请先启动 MyDict 生成用户名和本地词库，再退出程序。")
    profile = data_dir / "profiles" / user
    if (data_dir / "mydict-window.lock").exists() or (profile / "app.lock").exists():
        raise ValueError("请先关闭 MyDict 和批量查询工具。")

    added = skipped = 0
    with closing(open_db(profile / "words-shared.sqlite", "rw")) as db, db:
        db.execute("BEGIN IMMEDIATE")
        meta = metadata(db, user)
        sequence = max(int(meta["word_sequence"]), db.execute(
            "SELECT COALESCE(MAX(id),0) FROM words").fetchone()[0])
        for norm, pair, word, key, provider, summary, ticks, payload in entries(folder):
            local = db.execute("""
                SELECT w.id, EXISTS(SELECT 1 FROM sources s WHERE s.word_id=w.id
                                    AND s.is_ai=1 AND s.source_key GLOB 'DeepSeek|*')
                FROM words w WHERE w.normalized=? AND w.pair=?
            """, (norm, pair)).fetchone()
            if local and local[1]:
                skipped += 1
                continue

            prefix = b"MYDICT-JSON1\n"
            if not payload.startswith(prefix) or len(payload) > 32 * 1024 * 1024:
                raise ValueError(f"词条数据格式无效：{word}")
            entry = json.loads(payload[len(prefix):])
            if entry.get("Pair") != pair or not key.endswith(f"|{pair}|{norm}"):
                raise ValueError(f"词条索引不匹配：{word}")

            # 每个分片的 id 从 1 开始，必须重新关联本地词条。
            if local:
                word_id = local[0]
                db.execute("UPDATE words SET summary=?,last_ticks=MAX(last_ticks,?) WHERE id=?",
                           (summary, ticks, word_id))
            else:
                sequence += 1
                word_id = sequence
                favorite = db.execute("""
                    SELECT favorite,updated_at FROM favorite_events WHERE normalized=? AND pair=?
                """, (norm, pair)).fetchone() or (0, "")
                db.execute("""
                    INSERT INTO words(id,normalized,pair,word,summary,last_ticks,favorite,favorite_at)
                    VALUES(?,?,?,?,?,?,?,?)
                """, (word_id, norm, pair, word, summary, ticks, *favorite))
            db.execute("""
                INSERT INTO sources(source_key,word_id,provider,is_ai,summary,ticks,payload)
                VALUES(?,?,?,1,?,?,?)
            """, (key, word_id, provider, summary, ticks, payload))
            added += 1
        if added:
            db.execute("UPDATE metadata SET value=? WHERE key='word_sequence'", (str(sequence),))
            db.execute("UPDATE metadata SET value=CAST(value AS INTEGER)+1 WHERE key='revision'")
    print(f"已复制 {added} 条 AI 释义，跳过已有释义 {skipped} 条。")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, help="克隆后的词条目录，例如 MyDict-Cache/yance")
    parser.add_argument("--data-dir", type=Path, default=Path.cwd(), help="settings.json 所在目录")
    args = parser.parse_args()
    try:
        copy_cache(args.folder.resolve(), args.data_dir)
    except (OSError, sqlite3.Error, ValueError, KeyError) as error:
        sys.exit(f"复制失败，未提交更改。{error}")
