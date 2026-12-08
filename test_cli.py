import itertools, pathlib, random, subprocess, sys, tempfile, unittest

BIN = pathlib.Path(sys.argv.pop(1)).resolve()
DEMO = pathlib.Path(__file__).resolve().parent / "examples" / "school.plan"

class CLI(unittest.TestCase):
    def run_plan(self, plan):
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d) / "plan"
            p.write_text(plan)
            r = subprocess.run([BIN, p], text=True, capture_output=True)
        return r.returncode, r.stdout, r.stderr

    def check(self, plan, code, status):
        rc, out, err = self.run_plan(plan)
        self.assertEqual(rc, code, err)
        self.assertIn("status\t" + status, out)
        return out

    def test_demo(self):
        self.assertIn("assign\tlabel_holders\topen_black\t100",
                      self.check(DEMO.read_text(), 1, "WEIGH_TO_CONFIRM"))

    def test_sufficient_sum_but_split(self):
        self.check("spool a PLA red 60 60 0 0\nspool b PLA red 60 60 0 0\njob j PLA red 70 0 0\n",
                   1, "NO_FIT_EVEN_OPTIMISTIC")

    def test_backtracking(self):
        data = "spool a PLA red 10 10 0 0\nspool b PLA red 7 7 0 0\n"
        data += "job x PLA red 7 0 0\njob y PLA red 5 0 0\njob z PLA red 5 0 0\n"
        out = self.check(data, 0, "FITS_CONSERVATIVELY")
        self.assertIn("assign\tx\tb\t7", out)
        self.assertIn("left\ta\t0", out)

    def test_material_and_color(self):
        self.check("spool a PETG red 100 100 0 0\nspool b PLA blue 100 100 0 0\njob j PLA red 5 0 0\n",
                   1, "NO_FIT_EVEN_OPTIMISTIC")

    def test_reserve_and_purge(self):
        self.check("spool a PLA red 99 99 0 0\njob j PLA red 90 5 5\n", 1, "NO_FIT_EVEN_OPTIMISTIC")

    def test_exact_fit(self):
        self.assertIn("spool\ta\t10\t16",self.check("spool a PLA red 110 115 99 100\njob j PLA red 10 0 0\n",0,"FITS_CONSERVATIVELY"))

    def test_bad_bounds(self):
        rc,out,err=self.run_plan("spool a PLA red 5 10 11 12\njob j PLA red 1 0 0")
        self.assertEqual((rc,out),(2,""))
        self.assertIn("line 1",err)

    def test_against_exhaustive_assignments(self):
        rng = random.Random(41)
        for _ in range(50):
            capacities = [rng.randint(4, 15) for _ in range(3)]
            needs = [rng.randint(2, 10) for _ in range(5)]
            feasible = any(
                all(sum(n for n, target in zip(needs, placement) if target == i) <= cap
                    for i, cap in enumerate(capacities))
                for placement in itertools.product(range(3), repeat=5))
            plan = "\n".join([f"spool s{i} PLA red {c} {c} 0 0" for i,c in enumerate(capacities)] +
                             [f"job j{i} PLA red {n} 0 0" for i,n in enumerate(needs)])
            self.check(plan, 0 if feasible else 1,
                       "FITS_CONSERVATIVELY" if feasible else "NO_FIT_EVEN_OPTIMISTIC")

    def test_order(self):
        data=DEMO.read_text().splitlines()
        self.assertEqual(self.run_plan("\n".join(data)),self.run_plan("\n".join(reversed(data))))

if __name__ == "__main__":
    unittest.main()
