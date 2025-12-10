"""
Define one global sqlite3 database instance for the remora package to use. This
way there will always be a consistent database connection.
"""

from os import getenv

from peewee import Model, SqliteDatabase

DB_NAME = "remora.db"
DB_PATH = f"{getenv('HOME')}/{DB_NAME}"

db = SqliteDatabase(DB_PATH)


class BaseModel(Model):
    class Meta:
        database = db
