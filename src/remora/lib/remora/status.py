from datetime import datetime
from enum import Enum
from os import getenv

from peewee import CharField, DateTimeField, Model, SmallIntegerField

from .db import db


class Level(Enum):
    """
    Severity of the system's current status
    """

    NOMINAL = 1
    SERIOUS = 2
    SEVERE = 3

    def __str__(self):
        # For logging
        if self == Level.NOMINAL:
            return "NOMINAL"
        elif self == Level.SERIOUS:
            return "SERIOUS"
        elif self == Level.SEVERE:
            return "SEVERE"
        else:
            return "N/A"


class Status(Model):
    """
    Create a status that contains the message, the level of severity, and the
    time it was created. It is saved in a MongoDB database called 'remora', and
    a collection called 'status'.
    """

    value = CharField()
    level = SmallIntegerField(default=Level.NOMINAL)
    time = DateTimeField(default=datetime.now)

    class Meta:
        database = db

    def __str__(self):
        # This is for logging to ROS, nothing to do with MongoDB
        return f"[ {self.time} ][ {Level(self.level)} ] {self.value}"
