from catkin_pkg.python_setup import generate_distutils_setup
from setuptools import setup

d = generate_distutils_setup(
    packages=["remora"],
    scripts=["nodes/monitor", "nodes/move", "nodes/status"],
    package_dir={"": "lib"},
)

setup(**d)
