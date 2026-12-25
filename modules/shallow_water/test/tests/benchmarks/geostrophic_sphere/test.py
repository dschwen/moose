import mooseutils
import numpy
import os
import pandas
import unittest


class TestGeostrophicSphere(unittest.TestCase):
    """L1 convergence to a steady geostrophic flow on a rotating sphere."""

    def check(self, limiter, rate_min, rate_max, l1_h_max):
        executable = os.environ.get("MOOSE_PYTHONUNITTEST_EXECUTABLE")
        if executable is None:
            executable = mooseutils.find_moose_executable_recursive(os.getcwd())

        # Uniform refinement would not move the new nodes onto the sphere, so the mesh is refined
        # through the number of bisections of the icosahedron.
        rows = []
        for depth in [2, 3, 4]:
            file_base = f"geostrophic_sphere_{limiter}_{depth}"
            mooseutils.run_executable(
                executable,
                "-i",
                "geostrophic_sphere.i",
                f"depth={depth}",
                f"limiter={limiter}",
                f"Outputs/file_base={file_base}",
                suppress_output=True,
            )
            rows.append(pandas.read_csv(f"{file_base}.csv").iloc[-1])
        df = pandas.DataFrame(rows)

        for pp in ["l1_h", "l1_hu", "l1_hw"]:
            rate = numpy.polyfit(numpy.log(df["dx"]), numpy.log(df[pp]), 1)[0]
            print(f"{limiter} {pp}: errors {list(df[pp])}, rate {rate:.3f}")
            self.assertGreater(rate, rate_min)
            self.assertLess(rate, rate_max)
        self.assertLess(df["l1_h"].iloc[-1], l1_h_max)

    def testUpwind(self):
        # The first-order scheme converges at a rate that approaches one from below; the measured
        # rates are 0.93 for the depth and both momentum errors, with a depth error of 0.142 on
        # the finest mesh of 5120 cells.
        self.check("upwind", 0.85, 1.05, 0.15)

    def testSOU(self):
        # The linear reconstruction converges at second order; the measured rates are 2.10 for
        # the depth, 2.05 for hu and 1.84 for hw, with a depth error of 2.7e-3 on the finest
        # mesh of 5120 cells.
        self.check("sou", 1.7, 2.3, 3e-3)


if __name__ == "__main__":
    unittest.main(__name__, verbosity=2)
