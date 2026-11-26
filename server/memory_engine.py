import sqlite3
import threading


class MemoryEngine:
    def __init__(self, database_path, max_history=12, max_long_term=100):
        self.database_path = str(database_path)
        self.max_history = max_history
        self.max_long_term = max_long_term
        self.lock = threading.RLock()

        self.initialize_database()

    def connect(self):
        db = sqlite3.connect(
            self.database_path,
            timeout=20,
            check_same_thread=False
        )
        db.row_factory = sqlite3.Row
        return db

    def initialize_database(self):
        with self.lock:
            db = self.connect()

            try:
                db.execute("PRAGMA journal_mode=WAL")

                db.execute("""
                    CREATE TABLE IF NOT EXISTS conversations (
                        id INTEGER PRIMARY KEY AUTOINCREMENT,
                        session_id TEXT NOT NULL,
                        role TEXT NOT NULL,
                        content TEXT NOT NULL,
                        created_at TEXT DEFAULT CURRENT_TIMESTAMP
                    )
                """)

                db.execute("""
                    CREATE INDEX IF NOT EXISTS idx_conversation_session
                    ON conversations(session_id, id)
                """)

                db.execute("""
                    CREATE TABLE IF NOT EXISTS long_term_memory (
                        id INTEGER PRIMARY KEY AUTOINCREMENT,
                        session_id TEXT NOT NULL,
                        category TEXT NOT NULL,
                        fact TEXT NOT NULL,
                        created_at TEXT DEFAULT CURRENT_TIMESTAMP
                    )
                """)

                db.execute("""
                    CREATE INDEX IF NOT EXISTS idx_long_memory_session
                    ON long_term_memory(session_id, id)
                """)

                # Membersihkan duplikasi lama sebelum membuat indeks unik.
                db.execute("""
                    DELETE FROM long_term_memory
                    WHERE id NOT IN (
                        SELECT MIN(id)
                        FROM long_term_memory
                        GROUP BY session_id, LOWER(TRIM(fact))
                    )
                """)

                db.execute("""
                    CREATE UNIQUE INDEX IF NOT EXISTS
                    idx_unique_session_fact
                    ON long_term_memory(session_id, fact COLLATE NOCASE)
                """)

                db.commit()

            finally:
                db.close()

    # --------------------------------------------------
    # CONVERSATION MEMORY
    # --------------------------------------------------

    def save_conversation(self, session_id, user_message, assistant_reply):
        session_id = str(session_id or "default")

        with self.lock:
            db = self.connect()

            try:
                db.execute(
                    """
                    INSERT INTO conversations
                    (session_id, role, content)
                    VALUES (?, ?, ?)
                    """,
                    (session_id, "user", user_message)
                )

                db.execute(
                    """
                    INSERT INTO conversations
                    (session_id, role, content)
                    VALUES (?, ?, ?)
                    """,
                    (session_id, "assistant", assistant_reply)
                )

                # Simpan maksimal max_history percakapan,
                # yaitu maksimal max_history * 2 pesan.
                db.execute(
                    """
                    DELETE FROM conversations
                    WHERE session_id = ?
                    AND id NOT IN (
                        SELECT id
                        FROM conversations
                        WHERE session_id = ?
                        ORDER BY id DESC
                        LIMIT ?
                    )
                    """,
                    (
                        session_id,
                        session_id,
                        self.max_history * 2
                    )
                )

                db.commit()

            finally:
                db.close()

    def get_conversation(self, session_id):
        session_id = str(session_id or "default")

        with self.lock:
            db = self.connect()

            try:
                rows = db.execute(
                    """
                    SELECT role, content
                    FROM conversations
                    WHERE session_id = ?
                    ORDER BY id DESC
                    LIMIT ?
                    """,
                    (session_id, self.max_history * 2)
                ).fetchall()

                rows = list(reversed(rows))

                return [
                    {
                        "role": row["role"],
                        "content": row["content"]
                    }
                    for row in rows
                ]

            finally:
                db.close()

    def get_full_history(self, session_id):
        session_id = str(session_id or "default")

        with self.lock:
            db = self.connect()

            try:
                rows = db.execute(
                    """
                    SELECT id, role, content, created_at
                    FROM conversations
                    WHERE session_id = ?
                    ORDER BY id ASC
                    """,
                    (session_id,)
                ).fetchall()

                return [dict(row) for row in rows]

            finally:
                db.close()

    def clear_conversation(self, session_id):
        session_id = str(session_id or "default")

        with self.lock:
            db = self.connect()

            try:
                cursor = db.execute(
                    """
                    DELETE FROM conversations
                    WHERE session_id = ?
                    """,
                    (session_id,)
                )

                db.commit()
                return cursor.rowcount

            finally:
                db.close()

    # --------------------------------------------------
    # LONG-TERM MEMORY
    # --------------------------------------------------

    def save_long_term(self, session_id, category, fact):
        session_id = str(session_id or "default")
        category = str(category or "general").strip()
        fact = str(fact or "").strip()

        if not fact:
            return False

        with self.lock:
            db = self.connect()

            try:
                existing = db.execute(
                    """
                    SELECT id
                    FROM long_term_memory
                    WHERE session_id = ?
                    AND LOWER(TRIM(fact)) = LOWER(TRIM(?))
                    LIMIT 1
                    """,
                    (session_id, fact)
                ).fetchone()

                if existing:
                    return False

                db.execute(
                    """
                    INSERT INTO long_term_memory
                    (session_id, category, fact)
                    VALUES (?, ?, ?)
                    """,
                    (session_id, category, fact)
                )

                # Batasi jumlah memori jangka panjang.
                db.execute(
                    """
                    DELETE FROM long_term_memory
                    WHERE session_id = ?
                    AND id NOT IN (
                        SELECT id
                        FROM long_term_memory
                        WHERE session_id = ?
                        ORDER BY id DESC
                        LIMIT ?
                    )
                    """,
                    (
                        session_id,
                        session_id,
                        self.max_long_term
                    )
                )

                db.commit()
                return True

            finally:
                db.close()

    def get_long_term(self, session_id):
        session_id = str(session_id or "default")

        with self.lock:
            db = self.connect()

            try:
                rows = db.execute(
                    """
                    SELECT id, category, fact, created_at
                    FROM long_term_memory
                    WHERE session_id = ?
                    ORDER BY id DESC
                    LIMIT ?
                    """,
                    (session_id, self.max_long_term)
                ).fetchall()

                return [dict(row) for row in rows]

            finally:
                db.close()

    def delete_long_term(self, session_id, memory_id):
        session_id = str(session_id or "default")

        with self.lock:
            db = self.connect()

            try:
                cursor = db.execute(
                    """
                    DELETE FROM long_term_memory
                    WHERE session_id = ? AND id = ?
                    """,
                    (session_id, memory_id)
                )

                db.commit()
                return cursor.rowcount > 0

            finally:
                db.close()

    def clear_long_term(self, session_id):
        session_id = str(session_id or "default")

        with self.lock:
            db = self.connect()

            try:
                cursor = db.execute(
                    """
                    DELETE FROM long_term_memory
                    WHERE session_id = ?
                    """,
                    (session_id,)
                )

                db.commit()
                return cursor.rowcount

            finally:
                db.close()

    # --------------------------------------------------
    # MEMORY CONTEXT FOR AI
    # --------------------------------------------------

    def build_memory_context(self, session_id):
        memories = self.get_long_term(session_id)

        if not memories:
            return ""

        lines = [
            "INFORMASI JANGKA PANJANG YANG DIINGAT TENTANG PENGGUNA:"
        ]

        for item in reversed(memories):
            lines.append(
                f"- [{item['category']}] {item['fact']}"
            )

        lines.append(
            "Gunakan informasi ini jika relevan dengan percakapan."
        )

        return "\n".join(lines)