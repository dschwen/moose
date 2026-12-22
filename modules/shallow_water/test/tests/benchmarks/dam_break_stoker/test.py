import mms
import numpy
import unittest


def run_spatial(*args, **kwargs):
    try:
        kwargs["executable"] = "../../../../"
        return mms.run_spatial(*args, **kwargs)
    except Exception:
        kwargs["executable"] = "../../../../../combined/"
        return mms.run_spatial(*args, **kwargs)


class TestStokerDamBreak(unittest.TestCase):
    """L1 convergence to the exact wet-bed dam break solution."""

    def check(self, flux):
        df = run_spatial(
            "stoker.i",
            4,
            f"flux={flux}",
            x_pp="dx",
            y_pp=["l1_h", "l1_hu"],
            file_base=f"stoker_{flux}_{{0}}",
            console=False,
        )
        for pp in ["l1_h", "l1_hu"]:
            rate = numpy.polyfit(numpy.log(df["dx"]), numpy.log(df[pp]), 1)[0]
            print(f"{flux} {pp}: errors {list(df[pp])}, rate {rate:.3f}")
            # A shock limits any scheme to first order in L1, and implicit Euler smears the
            # rarefaction corners further; the measured rates are 0.78 to 0.81.
            self.assertGreater(rate, 0.7)
            self.assertLess(rate, 1.0)
        # measured 2.2e-3 (HLLC) and 2.3e-3 (Rusanov) on the finest mesh of 400 cells
        self.assertLess(df["l1_h"].iloc[-1], 2.5e-3)

    def testHLL(self):
        self.check("SWENumericalFluxHLL")

    def testHLLC(self):
        self.check("SWENumericalFluxHLLC")


if __name__ == "__main__":
    unittest.main(__name__, verbosity=2)
