"""
Test creation of cleaning area geofence coordinates.
"""

import unittest
from random import random

from peewee import SqliteDatabase

from remora.coords import CleaningAreaCoordinates, Coordinates

db = SqliteDatabase(":memory:")

MODELS = [Coordinates]
numCoords = 10


def _generate_coordinates(numCoords):
    """
    Helper function that generates random coordinates for testing.
    """
    rand = lambda: -180 + 360 * random()
    coords = CleaningAreaCoordinates()
    for i in range(numCoords):
        coords.add_coordinate(rand(), rand())
    return coords


class TestCleaningAreaCoordinates(unittest.TestCase):
    def setUp(self):
        db.bind(MODELS)
        db.connect()
        db.create_tables(MODELS)

    def tearDown(self):
        db.drop_tables(MODELS)
        db.close()
        return super().tearDown()

    def test_create_coordinate(self):
        """
        Coordinates can be created and internal array is sorted
        """
        coords = _generate_coordinates(numCoords)
        self.assertEqual(len(coords), numCoords)

        # now make sure ids are sorted and correct
        for i in range(numCoords):
            self.assertEqual(coords[i].id, i + 1)

    def test_remove_coordinate(self):
        """
        Coordinates can be removed and the id's are reset, and array is sorted
        """
        coords = _generate_coordinates(numCoords)
        self.assertEqual(len(coords), numCoords)
        coords.remove_coordinate(3)
        self.assertEqual(len(coords), numCoords - 1)

        # now make sure ids are sorted and correct
        for i in range(numCoords - 1):
            self.assertEqual(coords[i].id, i + 1)

    def test_load_coordinates(self):
        """
        Coordinates can be retrieved from the database
        """
        coords = _generate_coordinates(numCoords)
        dbCoords = coords._load_coordinates()
        self.assertEqual(len(coords), len(dbCoords))


if __name__ == "__main__":
    unittest.main()
