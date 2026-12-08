"""Test the browser-independent ROTA engine with existing C++ regression cases.
Run from the repository root:
    python test/web-test/test_engine.py cpp/rota.exe
Requires Python 3, Node.js and the compiled C++ reference executable.
No third-party dependencies. Browser interface tests are separate.
"""
import csv
import importlib.util
import io
import json
import pathlib
import subprocess
import sys
import unittest

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
EXE = pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / 'cpp' / 'rota.exe'

# Reuse the independent expected results and test cases, not the C++ engine.
# The original test module consumes command-line arguments on import.
original_argv = sys.argv[:]
try:
    sys.argv = [original_argv[0], str(EXE)]
    spec = importlib.util.spec_from_file_location('cpp_tests', ROOT / 'test/cpp-test/test_rota.py')
    cpp_tests = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(cpp_tests)
finally:
    sys.argv = original_argv[:1]


class EngineTests(cpp_tests.RotaTests):
    def run_config(self, data, valid=True):
        result = subprocess.run(['node', str(HERE / 'run_engine.js')],
                                input=data.encode('utf-8'), capture_output=True, timeout=15)
        reference, warning = None, ''
        if valid:
            reference, warning = super().run_config(data)
        else:
            super().run_config(data, False)
            self.assertEqual(result.returncode, 1, result.stderr.decode())
            self.assertIn('Error:', result.stderr.decode())
            return result

        self.assertEqual(result.returncode, 0, result.stderr.decode())
        actual = json.loads(result.stdout)
        # Compare complete files, including formatting, not just assignment cells.
        self.assertEqual(actual['text'].encode('utf-8'), self.text.read_bytes())
        self.assertEqual(actual['csv'].encode('utf-8'), self.csv.read_bytes())
        rows = list(csv.DictReader(io.StringIO(actual['csv'])))
        self.assertEqual(rows, reference)
        self.assertEqual(('Warning: ' + actual['warning'] + '\n') if actual['warning'] else '', warning)
        # The JavaScript-saved TSV must reload and generate the same outputs.
        repeated = subprocess.run(['node', str(HERE / 'run_engine.js')],
                                  input=actual['configuration'].encode('utf-8'),
                                  capture_output=True, timeout=15)
        self.assertEqual(repeated.returncode, 0, repeated.stderr.decode())
        self.assertEqual(json.loads(repeated.stdout), actual)
        super().run_config(actual['configuration'])
        self.assertEqual(actual['text'].encode('utf-8'), self.text.read_bytes())
        self.assertEqual(actual['csv'].encode('utf-8'), self.csv.read_bytes())
        return rows, warning

    def test_record_order_and_unicode(self):
        data = cpp_tests.config(staff=('Élodie 🐝', 'Bob'), sites=('Branch, "North"',),
                                holidays=('2027-01-04', '2027-01-04'))
        records = data.splitlines()
        self.run_config(records[0] + '\n' + '\n'.join(reversed(records[1:])) + '\n')
        self.run_config(data.replace('holiday\t2027-01-04\n', ''))


# Console keyboard handling, file destinations and site-maintenance UI are
# specific to the C++ application. Reuse only the engine-level test methods.
ENGINE_CASES = [
    'test_calendar_against_datetime', 'test_cross_year_midweek', 'test_date_limits',
    'test_invalid_dates', 'test_invalid_names_rotation_and_format', 'test_invalid_visits',
    'test_leap_dates', 'test_long_names_csv', 'test_mixed_sessions',
    'test_monday_holiday_rotation', 'test_repeatability_and_bom', 'test_rotation',
    'test_spring_1988', 'test_summer_1987', 'test_weekends', 'test_record_order_and_unicode',
]

if __name__ == '__main__':
    suite = unittest.TestSuite(EngineTests(name) for name in ENGINE_CASES)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    sys.exit(0 if result.wasSuccessful() else 1)
