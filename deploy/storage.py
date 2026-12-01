"""Private profile service. One SQLite transaction per profile revision."""
import json
import os
import sqlite3
from contextlib import closing
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

DATABASE = os.environ.get("PROFILE_DB", "/data/profile.sqlite3")
FIELDS = ("id", "chain", "protocol", "destinationPort", "action")


class ProfileHandler(BaseHTTPRequestHandler):
    def respond(self, status, data=b"", revision=None):
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        if revision is not None:
            self.send_header("ETag", f'"{revision}"')
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path != "/profile":
            return self.respond(404)
        with closing(sqlite3.connect(DATABASE)) as db:
            db.execute("BEGIN")
            revision, = db.execute("SELECT value FROM revision").fetchone()
            rows = db.execute("SELECT id,chain,protocol,port,action FROM rules ORDER BY position")
            self.respond(200, json.dumps([dict(zip(FIELDS, row)) for row in rows]).encode(), revision)

    def do_PUT(self):
        if self.path != "/profile":
            return self.respond(404)
        try:
            size = int(self.headers.get("Content-Length", "-1"))
            if not 0 <= size <= 4 * 1024 * 1024:
                return self.respond(413)
            rules = json.loads(self.rfile.read(size))
            if not isinstance(rules, list):
                return self.respond(400)
            rows = []
            for index, rule in enumerate(rules):
                ident, chain, protocol, port, action = (rule[k] for k in FIELDS)
                if (type(ident) is not int or not 1 <= ident < 2147483647
                        or chain not in ("INPUT", "OUTPUT", "FORWARD")
                        or protocol not in ("TCP", "UDP") or type(port) is not int
                        or not 1 <= port <= 65535 or action not in ("ACCEPT", "DROP")):
                    return self.respond(400)
                rows.append((index, ident, chain, protocol, port, action))
            with closing(sqlite3.connect(DATABASE)) as db, db:
                db.execute("BEGIN IMMEDIATE")
                revision, = db.execute("SELECT value FROM revision").fetchone()
                if self.headers.get("If-Match") != f'"{revision}"':
                    return self.respond(412)
                db.execute("DELETE FROM rules")
                db.executemany("INSERT INTO rules VALUES (?,?,?,?,?,?)", rows)
                db.execute("UPDATE revision SET value=value+1")
            self.respond(200, revision=revision + 1)
        except (ValueError, KeyError, TypeError, sqlite3.IntegrityError):
            self.respond(400)


if __name__ == "__main__":
    with closing(sqlite3.connect(DATABASE)) as db, db:
        db.execute("CREATE TABLE IF NOT EXISTS rules(position INTEGER PRIMARY KEY,id INTEGER UNIQUE,chain TEXT,protocol TEXT,port INTEGER,action TEXT)")
        db.execute("CREATE TABLE IF NOT EXISTS revision(value INTEGER)")
        db.execute("INSERT INTO revision SELECT 0 WHERE NOT EXISTS (SELECT 1 FROM revision)")
    ThreadingHTTPServer(("0.0.0.0", int(os.environ.get("PORT", "8080"))), ProfileHandler).serve_forever()
