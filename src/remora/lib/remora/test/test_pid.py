import unittest

import remora.pid as pid


class MiMoController(unittest.TestCase):
    """
    Test MiMoController error checking
    """

    def test_invalid_gains(self):
        """
        Creating a MiMo controller with non-matching gains raises InvalidPidGains
        """
        with self.assertRaises(pid.InvalidPidGains):
            pid.MiMoController(kp=(1, 1), ki=(1, 1, 1), kd=(1, 1), setpoint=(1, 1))

    def test_invalid_setpoint(self):
        """
        Creating a MiMo controller with invalid setpoint raises InvalidSetpoint
        """
        with self.assertRaises(pid.InvalidSetpoint):
            pid.MiMoController(kp=(1, 1), ki=(1, 1), kd=(1, 1), setpoint=(1, 1, 1))

    def test_invalid_limits(self):
        """
        Creating a MiMo controller with invalid limits raises InvalidLimits
        """
        with self.assertRaises(pid.InvalidLimits):
            pid.MiMoController(
                kp=(1, 1),
                ki=(1, 1),
                kd=(1, 1),
                setpoint=(1, 1),
                limits=((1, 1), (1, 1, 1)),
            )

    def test_invalid_input(self):
        """
        Supplying a MiMoController with invalid input raises InvalidInput
        """

        controller = pid.MiMoController(
            kp=(1, 1), ki=(1, 1), kd=(1, 1), setpoint=(1, 1)
        )
        with self.assertRaises(pid.InvalidInput):
            controller((1, 1, 1))

        with self.assertRaises(pid.InvalidInput):
            controller("lol im a string")


if __name__ == "__main__":
    unittest.main()
