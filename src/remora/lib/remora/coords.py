from typing import List

from peewee import FloatField, Model, SmallIntegerField

from remora.db import BaseModel


class Coordinates(BaseModel):
    id = SmallIntegerField(primary_key=True)
    latitude = FloatField()
    longitude = FloatField()


class CleaningAreaCoordinates:
    def __init__(self):
        Coordinates.create_table()  # create the Coordinates table if it doesn't exist
        self.coordinates: List[Coordinates] = self._load_coordinates()

    def _load_coordinates(self) -> List[Coordinates]:
        """
        Get the coordinates from the database and sort it
        """
        coords = list(Coordinates.select())
        coords.sort(key=lambda coord: coord.id)
        return coords

    def _sort(self):
        """
        Internally sort the array of coordinates to make sure that the array is
        sorted according to the primary keys in the database
        """
        self.coordinates.sort(key=lambda coord: coord.id)

    def add_coordinate(self, lat: float, long: float):
        new_coord = Coordinates(latitude=lat, longitude=long)
        new_coord.save()
        self.coordinates.append(new_coord)
        self._sort()  # make sure the coordinates array is nice and sorted

    def remove_coordinate(self, id: int):
        """
        Remove coordinates from the database and internal array, and reset all
        the ids.
        """
        old_coord = self.coordinates.pop(id - 1)
        old_coord.delete()

        # now reset the ids for each coordinate and save them
        for i, coord in enumerate(self.coordinates):
            coord.id = i + 1
            coord.save()

    def __len__(self):
        """
        How many coordinates?
        """
        return len(self.coordinates)

    def __getitem__(self, key):
        """
        Access the internal coordinates array from outside the class via []
        """
        return self.coordinates[key]

    def __repr__(self):
        returnStr = f"\n{'ID':>3}{'Lat':>10}{'Long':>10}\n"
        for coord in self.coordinates:
            returnStr += f"{coord.id:3}{coord.latitude:10.3f}{coord.longitude:10.3f}\n"
        return returnStr
